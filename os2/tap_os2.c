/*
 * tap_os2.c - client for the OS/2 OpenVPN TAP driver (device OVPNET$)
 *
 * The device name and the two IOCTLs follow the published OS/2 patch for
 * OpenVPN 2.2.2; the driver itself is separate and is not part of this port.
 *
 * DosRead on the driver blocks and cannot be select()ed, so a thread reads
 * frames into a ring and sends one wake-up byte per frame down a local socket.
 * OpenVPN select()s on the other end.  Keeping the frames out of the socket
 * matters: it is a byte stream, and would run adjacent frames together.
 */
#define INCL_DOSPROCESS
#define INCL_DOSFILEMGR
#define INCL_DOSDEVICES
#define INCL_DOSDEVIOCTL
#define INCL_DOSMEMMGR
#define INCL_DOSSEMAPHORES
#define INCL_DOSERRORS
#include <os2.h>
#ifndef OVPN_OS2_IMPL
#error "compile with -dOVPN_OS2_IMPL, or the wrappers call themselves"
#endif
#include "ovpn_os2.h"
#include <process.h>

#define TAP_DEVICE      "OVPNET$"
#define TAP_CATEGORY    0x88
#define TAP_SET_BUFFER  0x14
#define TAP_CANCEL_READ 0x5c

#pragma pack(push, 1)
typedef struct
{
    ULONG head, tail, rx_offset, last_byte, drv_error, rx_present, active;
    UCHAR data[65536];
} NET_BUFFER;

typedef struct
{
    PVOID address;
    ULONG size;
    ULONG adapter_type;
} SET_NET_BUFFER;
#pragma pack(pop)

#define FRAME_MAX 4096
#define SLOTS     64

static HFILE tap = NULLHANDLE;
static NET_BUFFER *drvbuf;
static SET_NET_BUFFER setbuf_req;       /* static: the driver is handed its address */
static HMTX mtx = NULLHANDLE;
static TID reader = 0;
static volatile int running;
static int sd_main = -1, sd_reader = -1;
static struct
{
    ULONG len;
    UCHAR data[FRAME_MAX];
} ring[SLOTS];
static unsigned rd, wr;                 /* guarded by mtx; empty when equal */

static void
reader_thread(void *arg)
{
    static UCHAR frame[FRAME_MAX];
    (void)arg;
    DosSetPriority(PRTYS_THREAD, PRTYC_TIMECRITICAL, 0, 0);
    while (running)
    {
        ULONG got = 0;
        bool queued = false;
        APIRET rc = DosRead(tap, frame, sizeof(frame), &got);
        if (!running)
        {
            break;
        }
        if (rc || !got)
        {
            DosSleep(10);
            continue;
        }
        DosRequestMutexSem(mtx, SEM_INDEFINITE_WAIT);
        if (wr - rd < SLOTS)            /* else drop, like any full NIC queue */
        {
            memcpy(ring[wr % SLOTS].data, frame, got);
            ring[wr % SLOTS].len = got;
            ++wr;
            queued = true;
        }
        DosReleaseMutexSem(mtx);
        if (queued)
        {
            send(sd_reader, "", 1, 0);
        }
    }
}

/* A connected pair of local (AF_OS2) stream sockets. */
static bool
make_pair(void)
{
    struct sockaddr_un a;
    int l = socket(PF_OS2, SOCK_STREAM, 0);
    if (l < 0)
    {
        return false;
    }
    memset(&a, 0, sizeof(a));
    a.sun_len = sizeof(a);
    a.sun_family = AF_OS2;
    sprintf(a.sun_path, "\\socket\\ovpn%d", (int)getpid());
    if (bind(l, (struct sockaddr *)&a, sizeof(a)) == 0 && listen(l, 1) == 0
        && (sd_main = socket(PF_OS2, SOCK_STREAM, 0)) >= 0
        && connect(sd_main, (struct sockaddr *)&a, sizeof(a)) == 0)
    {
        sd_reader = accept(l, NULL, NULL);
    }
    soclose(l);
    return sd_reader >= 0;
}

int
ovpn_os2_tap_open(unsigned long *os2rc)
{
    ULONG action = 0, plen = 4, dlen = 4;
    USHORT parm = 0;
    APIRET rc;
    int tid;

    rc = DosOpen((PCSZ)TAP_DEVICE, &tap, &action, 0, 0, OPEN_ACTION_OPEN_IF_EXISTS,
                 OPEN_FLAGS_FAIL_ON_ERROR | OPEN_ACCESS_READWRITE | OPEN_SHARE_DENYREADWRITE, NULL);
    if (rc)
    {
        tap = NULLHANDLE;
        goto fail;
    }
    rc = DosAllocMem((PPVOID)&drvbuf, sizeof(NET_BUFFER) + 4096,
                     PAG_COMMIT | PAG_READ | PAG_WRITE | PAG_EXECUTE);
    if (rc)
    {
        drvbuf = NULL;
        goto fail;
    }
    setbuf_req.address = drvbuf;
    setbuf_req.size = sizeof(NET_BUFFER);
    /* lengths are what the driver's original client passes */
    rc = DosDevIOCtl(tap, TAP_CATEGORY, TAP_SET_BUFFER, &parm, 2, &plen, &setbuf_req, 4, &dlen);
    if (!rc)
    {
        rc = DosCreateMutexSem(NULL, &mtx, 0, FALSE);
    }
    if (rc)
    {
        goto fail;
    }
    if (!make_pair())
    {
        rc = sock_errno();
        goto fail;
    }
    rd = wr = 0;
    running = 1;
    tid = _beginthread(reader_thread, NULL, 65536, NULL);
    if (tid == -1)
    {
        running = 0;
        rc = ERROR_MAX_THRDS_REACHED;
        goto fail;
    }
    reader = (TID)tid;
    return sd_main;

fail:
    *os2rc = rc;
    ovpn_os2_tap_close();
    return -1;
}

void
ovpn_os2_tap_close(void)
{
    running = 0;
    if (tap != NULLHANDLE)
    {
        if (reader)
        {
            ULONG one = 1, plen = 4, dlen = 4;
            USHORT parm = 0;
            int i;
            DosDevIOCtl(tap, TAP_CATEGORY, TAP_CANCEL_READ, &parm, 2, &plen, &one, 4, &dlen);
            for (i = 0; i < 50; ++i)    /* up to 1 s for the reader to leave */
            {
                TID t = reader;
                if (DosWaitThread(&t, DCWW_NOWAIT) != ERROR_THREAD_NOT_TERMINATED)
                {
                    break;
                }
                DosSleep(20);
            }
        }
        DosClose(tap);
        tap = NULLHANDLE;
    }
    reader = 0;
    if (sd_main >= 0)
    {
        soclose(sd_main);
    }
    if (sd_reader >= 0)
    {
        soclose(sd_reader);
    }
    sd_main = sd_reader = -1;
    if (mtx != NULLHANDLE)
    {
        DosCloseMutexSem(mtx);
        mtx = NULLHANDLE;
    }
    if (drvbuf)
    {
        DosFreeMem(drvbuf);
        drvbuf = NULL;
    }
}

int
ovpn_os2_tap_read(uint8_t *buf, int len)
{
    char wake;
    int ret = -1;
    if (recv(sd_main, &wake, 1, 0) != 1)
    {
        errno = EAGAIN;
        return -1;
    }
    DosRequestMutexSem(mtx, SEM_INDEFINITE_WAIT);
    if (rd != wr)
    {
        ret = (int)ring[rd % SLOTS].len;
        if (ret > len)
        {
            ret = len;
        }
        memcpy(buf, ring[rd % SLOTS].data, ret);
        ++rd;
    }
    DosReleaseMutexSem(mtx);
    if (ret < 0)
    {
        errno = EAGAIN;
    }
    return ret;
}

int
ovpn_os2_tap_write(const uint8_t *buf, int len)
{
    ULONG put = 0;
    APIRET rc = DosWrite(tap, (PVOID)buf, len, &put);
    if (rc)
    {
        errno = EIO;
        return -1;
    }
    return (int)put;
}

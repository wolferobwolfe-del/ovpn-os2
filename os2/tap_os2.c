/*
 * tap_os2.c - client for the OS/2 OpenVPN TAP driver (device OVPNET$)
 *
 * The device name and the two IOCTLs follow the published OS/2 patch for
 * OpenVPN 2.2.2.  driver/ has a driver with the same interface.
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
#define INCL_DOSMISC
#include <os2.h>
#ifndef OVPN_OS2_IMPL
#error "compile with -dOVPN_OS2_IMPL, or the wrappers call themselves"
#endif
#include "ovpn_os2.h"
#include <process.h>
#include "tun_eth.h"

#define TAP_DEVICE      "OVPNET$"
#define TAP_CATEGORY    0x88
#define TAP_SET_BUFFER  0x14
#define TAP_CANCEL_READ 0x5c
#define TAP_GET_ADDRESS 0x60    /* our own driver only */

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
static HMTX mtx = NULLHANDLE;            /* the ring */
static HMTX wmtx = NULLHANDLE;           /* wbuf and DosWrite */
static uint8_t *rbuf, *wbuf;            /* a page each: the driver sees physical memory */
static bool layer3;                     /* dev tun */
static TID reader = 0;
static volatile int running;
static int sd_main = -1, sd_reader = -1;
static struct
{
    ULONG len;
    UCHAR data[FRAME_MAX];
} ring[SLOTS];
static unsigned rd, wr;                 /* guarded by mtx; empty when equal */

/* Copies to the page-aligned buffer; one writer at a time. */
static APIRET
write_frame(const uint8_t *f, int len)
{
    ULONG put;
    APIRET rc;
    DosRequestMutexSem(wmtx, SEM_INDEFINITE_WAIT);
    memcpy(wbuf, f, len);
    rc = DosWrite(tap, wbuf, len, &put);
    DosReleaseMutexSem(wmtx);
    return rc;
}

static void
reader_thread(void *arg)
{
    UCHAR *frame = rbuf;
    (void)arg;
    DosSetPriority(PRTYS_THREAD, PRTYC_TIMECRITICAL, 0, 0);
    while (running)
    {
        ULONG got = 0;
        bool queued = false;
        APIRET rc = DosRead(tap, frame, FRAME_MAX, &got);
        if (!running)
        {
            break;
        }
        if (rc || !got)
        {
            DosSleep(10);
            continue;
        }
        if (layer3)
        {
            int answer;
            got = tun_eth_from_ip(frame, (int)got, &answer);
            if (answer)
            {
                write_frame(frame, answer);
            }
            if (!got)
            {
                continue;
            }
            memmove(frame, frame + ETH_HDR, got);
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
bool
ovpn_os2_socketpair(int sd[2])
{
    static int serial;
    struct sockaddr_un a;
    int l = socket(PF_OS2, SOCK_STREAM, 0);
    sd[0] = sd[1] = -1;
    if (l < 0)
    {
        return false;
    }
    memset(&a, 0, sizeof(a));
    a.sun_len = sizeof(a);
    a.sun_family = AF_OS2;
    sprintf(a.sun_path, "\\socket\\ovpn%d.%d", (int)getpid(), ++serial);
    if (bind(l, (struct sockaddr *)&a, sizeof(a)) == 0 && listen(l, 1) == 0
        && (sd[0] = socket(PF_OS2, SOCK_STREAM, 0)) >= 0
        && connect(sd[0], (struct sockaddr *)&a, sizeof(a)) == 0)
    {
        sd[1] = accept(l, NULL, NULL);
    }
    soclose(l);
    if (sd[1] < 0 && sd[0] >= 0)
    {
        soclose(sd[0]);
        sd[0] = -1;
    }
    return sd[1] >= 0;
}

/* The name TCP/IP gave the adapter with this address, by the kernel interface table. */
static void
find_iface(const uint8_t *mac, char *iface)
{
    struct ifmib *t = calloc(1, 65536);
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    int i;
    if (t && s >= 0 && os2_ioctl(s, SIOSTATIF, (char *)t, sizeof(*t)) >= 0)
    {
        for (i = 0; i < t->ifNumber && i < IFMIB_ENTRIES; ++i)
        {
            if (!memcmp(t->iftable[i].iftPhysAddr, mac, 6) && t->iftable[i].iftIndex >= 0
                && t->iftable[i].iftIndex < 8)
            {
                sprintf(iface, "lan%d", t->iftable[i].iftIndex);
                break;
            }
        }
    }
    if (s >= 0)
    {
        soclose(s);
    }
    free(t);
}

/* TCP/IP does not report an adapter's address before the interface has been
 * configured once.  Until then, use the order in \IBMCOM\PROTOCOL.INI: the
 * first section in the Bindings of TCP/IP is lan0, the second one lan1... */
void
ovpn_os2_iface_from_ini(FILE *f, char *iface)
{
    char line[512], section[64] = "", ours[64] = "", bindings[512] = "";
    char *p, *v;
    bool tcpip = false;
    int n;

    while (fgets(line, sizeof(line), f) && !strchr(line, 0x1A))
    {
        line[strcspn(line, ";\r\n")] = 0;
        p = line + strspn(line, " \t");
        if (*p == '[')
        {
            p[strcspn(p, "]")] = 0;
            strncpy(section, p + 1, sizeof(section) - 1);
            tcpip = false;
            continue;
        }
        v = strchr(p, '=');
        if (!v)
        {
            continue;
        }
        *v++ = 0;
        p[strcspn(p, " \t")] = 0;
        v += strspn(v, " \t\"");
        if (!stricmp(p, "DriverName"))
        {
            v[strcspn(v, " \t\"")] = 0;
            tcpip = !stricmp(v, "TCPIP$");
            if (!stricmp(v, TAP_DEVICE))
            {
                strcpy(ours, section);
            }
        }
        else if (!stricmp(p, "Bindings") && (tcpip || !strnicmp(section, "TCPIP", 5)))
        {
            strcpy(bindings, v);
        }
    }
    /* an empty place in the list counts */
    for (n = 0, p = bindings; ours[0] && *p && n < 8; ++n)
    {
        size_t len;
        p += strspn(p, " \t\"");
        len = strcspn(p, ", \t\"");
        if (len == strlen(ours) && !strnicmp(p, ours, len))
        {
            sprintf(iface, "lan%d", n);
            return;
        }
        p += strcspn(p, ",");
        if (*p)
        {
            ++p;
        }
    }
}

static void
find_iface_ini(char *iface)
{
    char name[] = "?:\\IBMCOM\\PROTOCOL.INI";
    ULONG drive = 3;
    FILE *f;
    DosQuerySysInfo(QSV_BOOT_DRIVE, QSV_BOOT_DRIVE, &drive, sizeof(drive));
    name[0] = (char)('A' + drive - 1);
    f = fopen(name, "r");
    if (f)
    {
        ovpn_os2_iface_from_ini(f, iface);
        fclose(f);
    }
}

/* The number N of the adapter's interface lanN, or -1.  Opens the driver for a moment. */
int
ovpn_os2_tap_index(void)
{
    char iface[16] = "";
    uint8_t mac[8];
    HFILE h;
    ULONG action = 0, plen = 0, dlen = 6;

    if (DosOpen((PCSZ)TAP_DEVICE, &h, &action, 0, 0, OPEN_ACTION_OPEN_IF_EXISTS,
                OPEN_FLAGS_FAIL_ON_ERROR | OPEN_ACCESS_READWRITE | OPEN_SHARE_DENYREADWRITE, NULL))
    {
        return -1;
    }
    memset(mac, 0, sizeof(mac));
    if (DosDevIOCtl(h, TAP_CATEGORY, TAP_GET_ADDRESS, NULL, 0, &plen, mac, 6, &dlen) == 0
        && (mac[0] | mac[1] | mac[2]) && !(mac[0] & 1))
    {
        find_iface(mac, iface);
        if (!iface[0])
        {
            find_iface_ini(iface);
        }
    }
    DosClose(h);
    return iface[0] ? atoi(iface + 3) : -1;
}

int
ovpn_os2_tap_open(bool tun, char *iface, unsigned long *os2rc)
{
    ULONG action = 0, plen = 4, dlen = 4;
    USHORT parm = 0;
    APIRET rc;
    static uint8_t mac[8];
    int tid, pair[2];

    layer3 = tun;
    iface[0] = 0;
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
    if (!rc)
    {
        rc = DosCreateMutexSem(NULL, &wmtx, 0, FALSE);
    }
    if (!rc)
    {
        rc = DosAllocMem((PPVOID)&rbuf, 2 * FRAME_MAX, PAG_COMMIT | PAG_READ | PAG_WRITE);
    }
    if (rc)
    {
        goto fail;
    }
    wbuf = rbuf + FRAME_MAX;

    /* Other drivers do not know this call.  Then the user names the interface,
     * and tun_eth.c learns the address from the first frame. */
    plen = 0;
    dlen = 6;
    if (DosDevIOCtl(tap, TAP_CATEGORY, TAP_GET_ADDRESS, NULL, 0, &plen, mac, 6, &dlen) == 0
        && (mac[0] | mac[1] | mac[2]) && !(mac[0] & 1))
    {
        memcpy(tun_eth_mac, mac, 6);
        find_iface(mac, iface);
        if (!iface[0])
        {
            find_iface_ini(iface);
        }
    }
    if (!ovpn_os2_socketpair(pair))
    {
        rc = sock_errno();
        goto fail;
    }
    sd_main = pair[0];
    sd_reader = pair[1];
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
    if (wmtx != NULLHANDLE)
    {
        DosCloseMutexSem(wmtx);
        wmtx = NULLHANDLE;
    }
    if (rbuf)
    {
        DosFreeMem(rbuf);
        rbuf = wbuf = NULL;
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
    uint8_t frame[FRAME_MAX];
    int n = len;

    if (len > FRAME_MAX - ETH_HDR)
    {
        errno = EMSGSIZE;
        return -1;
    }
    if (layer3)
    {
        memcpy(frame + ETH_HDR, buf, len);
        n = tun_eth_to_ip(frame, len);
        if (!n)
        {
            return len;                 /* IPv6 or junk: OS/2 has no use for it */
        }
        buf = frame;
    }
    if (write_frame(buf, n))
    {
        errno = EIO;
        return -1;
    }
    return len;
}

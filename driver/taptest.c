/*
 * taptest.c - runs the driver's own source on Windows against a stand-in
 * kernel, Protocol Manager and protocol.  GPL v2 or later.
 *
 * "Blocking" runs the next scripted event, which stands for another thread or
 * an interrupt.  Reading or writing with nothing scripted is a hang, and fails.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define HOST_TEST 1
#include "ovpntap.c"

word DevProtCS, DevProtDS = 0x1234;
byte EndOfData;
void EndOfCode(void) {}

static int fails, checks, ints = 1, devruns, shown, completes, lastRc;
static void *map[4];
static int maps, mapFail, leaveOff, reply, answered;
static byte got[2000];
static word gotLen, xferOff, xferBlk1;
static void (*script[8])(void);
static int nscript, iscript;

#define OK(x) (++checks, (x) ? 0 : (++fails, printf("FAIL line %d: %s\n", __LINE__, #x)))

word DevAllocGDTSel(word *s, word n) { *s = (word)++maps; return 0; }
word DevPhysToGDT(dword p, word len, word s) { if (mapFail) { return 1; } map[s] = (void *)p; return 0; }
fptr MakePtr(word s) { return map[s]; }
word DevNoWrite(fptr p, word len) { return p == (fptr)0xBAD; }
word DevSetDS(word ds) { static word cur; word old = cur; cur = ds; return old; }
word IntOff(void) { word f = (word)ints; ints = 0; return f; }
void IntRestore(word f) { ints = f; }
void IntOn(void) { ints = 1; }
void Copy(fptr to, const void *from, word n) { memcpy(to, from, n); }
void DevRun(dword id) { ++devruns; }
word DevBlock(dword id, dword ms, byte ns)
{
    OK(ints == 0);                      /* else a wake-up could be missed */
    ints = 1;
    if (iscript == nscript) { return SIGNALED; }
    script[iscript++]();
    return WOKEN;
}

/* ---- Protocol Manager ---- */
#pragma pack(1)
static struct { ModCfg m; char pad[64]; } ini1, ini2;
static struct { Keyword k; char v[40]; } kwName, kwAddr, kwOther;
#pragma pack()
static CommChar *registered;
static char said[2000];
word DOSOPEN(char *n, word *h, dword *a, dword s, word b, word c, word d, dword e)
{ *h = 7; return strcmp(n, "PROTMAN$") != 0; }
word DOSCLOSE(word h) { return 0; }
word DOSWRITE(word h, void *p, word n, word *d) { strncat(said, p, n); *d = n; return 0; }
word DOSGETDATETIME(void *p) { static byte t[11] = {23, 59, 58, 99, 31, 12, 0xEA, 7, 0, 0, 4}; memcpy(p, t, 11); return 0; }
word DOSDEVIOCTL(void *data, void *parm, word fn, word cat, word h)
{
    PmReq *r = parm;
    OK(fn == 0x58 && cat == 0x81 && h == 7);
    if (r->opcode == opGetPMInfo) { r->p1 = &ini1; }
    else { registered = r->p1; registered->moduleId = 5; }
    return 0;
}
static void key(void *vk, char *name, char *val)
{
    Keyword *k = vk;
    strcpy(k->key, name); k->count = 1; k->param[0].type = 1; k->param[0].len = (word)strlen(val) + 1;
    strcpy((char *)&k->param[1], val);
}

/* ---- the protocol (TCP/IP) ---- */
static MacDisp *mac;
static word mds;
static word sendFrame(byte *p, word n)          /* 3 pieces: immediate, GDT, physical */
{
    TxDesc d;
    memset(&d, 0, sizeof(d));
    d.immLen = 14; d.imm = p; d.count = 3;
    d.blk[0].ptrType = 2; d.blk[0].len = 7; d.blk[0].ptr = p + 14;
    d.blk[1].ptrType = 2; d.blk[1].len = 0;
    d.blk[2].ptrType = 0; d.blk[2].len = n - 21; d.blk[2].ptr = p + 21;
    return mac->xmitChain(1, 0, (fpbyte)&d, mds);
}
static byte tx[1600];
static word look(word id, word size, word avail, byte *buf, byte *ind, word ds)
{
    TdDesc d; word n = 0;
    OK(id == 5 && ds == 0x77 && size == avail && *ind == 0xFF && indOff > 0);
    ++shown;
    d.count = 2; d.blk[0].ptrType = 2; d.blk[0].len = xferBlk1; d.blk[0].ptr = got;
    d.blk[1].ptrType = 0; d.blk[1].len = 1514; d.blk[1].ptr = got + xferBlk1;
    lastRc = mac->xferData(&n, xferOff, (fpbyte)&d, mds);
    gotLen = n;
    if (reply) { answered = sendFrame(tx, 60) == SUCCESS; }  /* like an ARP reply */
    if (leaveOff) { *ind = 0; }
    return SUCCESS;
}
static word complete(word id, word ds) { ++completes; return SUCCESS; }

/* ---- the program ---- */
static byte user[4096];
static RpRw rw;
static word doRead(word room)
{ memset(&rw, 0, sizeof(rw)); rw.h.command = CMD_READ; rw.buffer = (dword)user; rw.count = room; Strategy(&rw.h); return rw.h.status; }
static word doWrite(byte *p, word n)
{ memset(&rw, 0, sizeof(rw)); rw.h.command = CMD_WRITE; rw.buffer = (dword)p; rw.count = n; Strategy(&rw.h); return rw.h.status; }
static word cmd(byte c) { RpHead h; memset(&h, 0, sizeof(h)); h.command = c; Strategy(&h); return h.status; }
static word ioc(byte cat, byte fn)
{ RpIoctl r; memset(&r, 0, sizeof(r)); r.h.command = CMD_IOCTL; r.category = cat; r.function = fn; Strategy(&r.h); return r.h.status; }
static word req(word op, word parm, void *buf) { return mac->genReq(1, 0, parm, buf, op, mds); }

static void evSend(void) { OK(sendFrame(tx, 100) == SUCCESS); }
static void evCancel(void) { OK(ioc(0x88, 0x5C) == RP_DONE); }
static void evClose(void) { OK(cmd(CMD_CLOSE) == RP_DONE); }
static void evIndOn(void) { mac->indOn(mds); }
static void evNothing(void) {}
static void plan(void (*a)(void), void (*b)(void)) { iscript = 0; nscript = (a != 0) + (b != 0); script[0] = a; script[1] = b; }

int main(void)
{
    static CommChar pcc, *back; static ProtDisp pd; static RpInit in;
    static byte f[1600], me[6] = {0,0x40,0x30,0x12,0x34,0x56}, grp[6] = {1,0,0x5E,0,0,1};
    int i, j;

    OK(sizeof(RpHead) == 13); OK(sizeof(RpRw) == 26); OK(sizeof(MacChar) == 96); OK(sizeof(CommChar) == 64);
    OK(sizeof(MacStat) == 100); OK(sizeof(TxDesc) == 72);

    /* start-up: our section is the second one */
    key(&kwOther, "DRIVERNAME", "NVETH$"); memcpy(ini1.m.kw, &kwOther, 60);
    key(&kwName, "DriverName", "ovpnet$"); memcpy(ini2.m.kw, &kwName, 60);
    key(&kwAddr, "NETADDRESS", "00403012345G");
    ini2.m.kw[0].next = &kwAddr.k; strcpy(ini2.m.name, "OPENVPN_NIF");
    in.h.command = CMD_INIT;
    Strategy(&in.h);
    OK(in.h.status == RP_GENFAIL); OK(!registered);          /* no section */
    ini1.m.next = &ini2.m;
    Strategy(&in.h); OK(in.h.status == RP_GENFAIL); OK(!registered);  /* bad address */
    key(&kwAddr, "NETADDRESS", "014030123456");
    Strategy(&in.h); OK(!registered);                        /* group address */
    ini2.m.kw[0].next = 0; maps = 0;
    Strategy(&in.h); OK(registered == &cc); OK(sc.currAddr[0] == 2 && sc.currAddr[1] == 0x4F);
    ini2.m.kw[0].next = &kwAddr.k; key(&kwAddr, "NETADDRESS", "004030123456"); registered = 0; maps = 0;
    Strategy(&in.h); OK(in.h.status == RP_DONE); OK(registered == &cc);
    OK(!memcmp(sc.currAddr, me, 6) && !memcmp(sc.permAddr, me, 6)); OK(!strcmp(cc.name, "OPENVPN_NIF"));
    OK(strstr(said, "004030123456") != 0); OK(maps == 3);

    /* binding */
    OK(cmd(CMD_OPEN) == RP_NOTREADY);
    pd.rcvLookahead = look; pd.indComplete = complete; pcc.lower = &pd; pcc.dataSeg = 0x77;
    mds = cc.dataSeg; OK(mds == 0x1234);
    OK(cc.sysReq(&pcc, &back, 0, SYS_BIND, mds) == SUCCESS); OK(back == &cc);
    OK(cc.sysReq(&pcc, &back, 0, SYS_BIND, mds) == GENERAL_FAILURE);
    mac = back->upper;
    OK(req(OpenAdapter, 0, 0) == SUCCESS); OK(req(OpenAdapter, 0, 0) == INVALID_FUNCTION);
    OK(req(SetPacketFilter, 8, 0) == INVALID_PARAMETER); OK(req(SetPacketFilter, 3, 0) == SUCCESS);
    OK(req(SetLookAhead, 64, 0) == SUCCESS); OK(req(99, 0, 0) == NOT_SUPPORTED);

    for (i = 0; i < 1600; ++i) { tx[i] = (byte)(i * 7 + 1); f[i] = (byte)(i * 3); }

    /* TCP/IP sends before the program is there: dropped quietly */
    OK(sendFrame(tx, 100) == SUCCESS); OK(head == tail);
    OK(cmd(CMD_OPEN) == RP_DONE); OK(cmd(CMD_OPEN) == RP_INUSE);
    OK(ioc(0x88, 0x14) == RP_DONE); OK(ioc(0x88, 0x15) == RP_BADCMD); OK(ioc(1, 0x14) == RP_BADCMD);

    { RpIoctl r; byte a[6]; memset(&r, 0, sizeof(r)); r.h.command = CMD_IOCTL; r.category = 0x88; r.function = 0x60;
      r.data = a; r.dataLen = 5; Strategy(&r.h); OK(r.h.status == RP_BADPARM);
      r.dataLen = 8; Strategy(&r.h); OK(r.h.status == RP_DONE && r.dataLen == 6 && !memcmp(a, me, 6));
      r.data = (fpbyte)0xBAD; Strategy(&r.h); OK(r.h.status == RP_BADPARM); }

    /* TCP/IP to program */
    OK(sendFrame(tx, 1514) == SUCCESS); OK(sendFrame(tx, 60) == SUCCESS);
    OK(sendFrame(tx, 1515) == INVALID_PARAMETER);
    OK(doRead(4096) == RP_DONE); OK(rw.count == 1514 && !memcmp(user, tx, 1514));
    OK(doRead(4096) == RP_DONE); OK(rw.count == 60 && !memcmp(user, tx, 60));
    plan(evNothing, evSend);                                 /* a false wake-up, then a frame */
    OK(doRead(4096) == RP_DONE); OK(rw.count == 100 && iscript == 2);
    plan(0, 0); OK(doRead(4096) == RP_INTERRUPT && rw.count == 0);   /* Ctrl-C */
    plan(evCancel, 0); OK(doRead(4096) == RP_DONE && rw.count == 0);
    OK(sendFrame(tx, 200) == SUCCESS); OK(doRead(100) == RP_BADPARM && rw.count == 0); OK(head == tail);
    mapFail = 1; OK(sendFrame(tx, 200) == GENERAL_FAILURE); OK(head == tail); mapFail = 0;
    for (i = 0; i < SLOTS; ++i) { tx[0] = (byte)(i * 2); OK(sendFrame(tx, (word)(60 + i)) == SUCCESS); }
    OK(sendFrame(tx, 60) == OUT_OF_RESOURCE);
    for (i = 0; i < SLOTS; ++i) { OK(doRead(4096) == RP_DONE); OK(rw.count == 60 + i && user[0] == i * 2); }
    for (i = 0; i < 70000; ++i)                              /* the counters wrap */
    {
        tx[0] = (byte)(i & 0xFE); tx[30] = (byte)i;
        if (sendFrame(tx, 60) != SUCCESS || doRead(4096) != RP_DONE || rw.count != 60 || user[30] != (byte)i) { break; }
    }
    OK(i == 70000);

    /* program to TCP/IP */
    memcpy(f, me, 6); xferBlk1 = 10;
    OK(doWrite(f, 1514) == RP_DONE && rw.count == 1514);
    OK(shown == 1 && completes == 1 && lastRc == SUCCESS && gotLen == 1514 && !memcmp(got, f, 1514));
    xferOff = 14; OK(doWrite(f, 60) == RP_DONE); OK(gotLen == 46 && !memcmp(got, f + 14, 46));
    xferOff = 61; OK(doWrite(f, 60) == RP_DONE); OK(lastRc == INVALID_PARAMETER && gotLen == 0); xferOff = 0;
    OK(doWrite(f, 13) == RP_BADPARM && rw.count == 0); OK(doWrite(f, 1515) == RP_BADPARM);
    mapFail = 1; OK(doWrite(f, 60) == RP_WRITEFAULT); mapFail = 0; OK(indOff == 0);
    { word n; TdDesc d; d.count = 0; OK(mac->xferData(&n, 0, (fpbyte)&d, mds) == GENERAL_FAILURE); }

    /* filter */
    i = shown; f[5] ^= 1; doWrite(f, 60); OK(shown == i); f[5] ^= 1;
    memset(f, 0xFF, 6); doWrite(f, 60); OK(shown == i + 1);
    memcpy(f, grp, 6); doWrite(f, 60); OK(shown == i + 1);
    OK(req(AddMulticastAddress, 0, grp) == SUCCESS); OK(req(AddMulticastAddress, 0, grp) == INVALID_PARAMETER);
    doWrite(f, 60); OK(shown == i + 2);
    OK(req(DelMulticastAddress, 0, grp) == SUCCESS); OK(req(DelMulticastAddress, 0, grp) == INVALID_PARAMETER);
    doWrite(f, 60); OK(shown == i + 2);
    req(SetPacketFilter, 4, 0); doWrite(f, 60); OK(shown == i + 3); req(SetPacketFilter, 3, 0);
    memcpy(f, me, 6);

    /* TCP/IP answers from inside the receive call */
    reply = 1; doWrite(f, 60); reply = 0; OK(answered && head - tail == 1); OK(doRead(4096) == RP_DONE && rw.count == 60);

    /* TCP/IP keeps receiving switched off for a while */
    i = shown; leaveOff = 1; OK(doWrite(f, 60) == RP_DONE); leaveOff = 0; OK(indOff == 1);
    plan(0, 0); OK(doWrite(f, 60) == RP_INTERRUPT); OK(shown == i + 1);
    plan(evNothing, evIndOn); OK(doWrite(f, 60) == RP_DONE); OK(iscript == 2 && shown == i + 2 && indOff == 0);
    mac->indOff(mds); mac->indOff(mds); mac->indOn(mds); OK(indOff == 1); mac->indOn(mds); mac->indOn(mds); OK(indOff == 0);

    /* closing while a read waits, then using it again */
    plan(evClose, 0); OK(doRead(4096) == RP_DONE && rw.count == 0); OK(cmd(CMD_CLOSE) == RP_GENFAIL);
    OK(cmd(CMD_OPEN) == RP_DONE); OK(sendFrame(tx, 60) == SUCCESS); OK(doRead(4096) == RP_DONE && rw.count == 60);
    OK(req(CloseAdapter, 0, 0) == SUCCESS); i = shown; doWrite(f, 60); OK(shown == i);
    OK(ss.rxFrames && ss.txFrames > 70000); req(ClearStatistics, 0, 0); OK(!ss.rxFrames && !ss.txFrames);
    for (j = 0; j < 256; ++j) { if (j != 0 && j != 4 && j != 7 && j != 8 && j != 9 && j != 11 && j != 13 && j != 14 && j != 16 && j != 31) { OK(cmd((byte)j) == RP_BADCMD); } }
    OK(ints == 1); OK(writing == 0);
    printf("%d checks, %d failed\n", checks, fails);
    return fails != 0;
}

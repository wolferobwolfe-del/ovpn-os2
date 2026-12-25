/*
 * ovpntap.c - virtual Ethernet adapter for OpenVPN on OS/2
 *
 * To TCP/IP this is an NDIS 2 network card.  Frames TCP/IP sends are queued
 * for the program that opened the device OVPNET$ and reads it; frames the
 * program writes are received by TCP/IP.
 *
 * The device interface is that of the "OpenVPN Virtual Net Driver" by Pavel
 * Shtemenko, whose source was never published.  This is an independent
 * implementation written from the published OpenVPN client code:
 *
 *   DosOpen   "OVPNET$", one user at a time
 *   DosRead   one whole frame; blocks until there is one
 *   DosWrite  one whole frame
 *   IOCtl     category 88h: 14h set buffer (accepted, not needed),
 *             5Ch cancel read (a blocked DosRead returns 0 bytes),
 *             60h get the 6-byte Ethernet address (new in this driver)
 *
 * The NDIS framework follows nveth, the NVIDIA NDIS driver for OS/2,
 * Copyright (C) 2007 nickk.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation; either version 2 of the License, or (at your option)
 * any later version.  There is NO WARRANTY.
 */
#include "ndis2.h"
#include "ovpntap.h"
#pragma disable_message(303) /* unused parameters are set by NDIS */

#define MAX_FRAME 1514
#define MIN_FRAME 14
#define SLOTS     32

extern word DevProtCS, DevProtDS;
extern byte EndOfData;
extern void EndOfCode(void);

static word NDISCALL GenReq(word, word, word, fpbyte, word, word);
static word NDISCALL XmitChain(word, word, fpbyte, word);
static word NDISCALL XferData(fpword, word, fpbyte, word);
static word NDISCALL RcvRelease(word, word);
static word NDISCALL IndOn(word);
static word NDISCALL IndOff(word);
static word NDISCALL SysReq(fptr, fptr, word, word, word);

static MCastBuf mcast = { NUM_MCAST, 0 };
static char desc[] = "OpenVPN Virtual Ethernet";
MacChar sc;
MacStat ss;
static MacDisp upper;
CommChar cc;
static ProtDisp prot;
static word protDS;

static byte isOpen, cancelled, writing;
static word indOff;                     /* >0: TCP/IP does not want frames now */
static word selRead, selWrite, selXmit; /* GDT selectors, one per code path */

/* Frames from TCP/IP to the program: changed with interrupts off. */
static word head, tail;                 /* free-running, equal when empty */
static struct { word len; byte data[MAX_FRAME]; } ring[SLOTS];

/* The one frame being handed to TCP/IP. */
static byte rxFrame[MAX_FRAME];
static word rxLen;
static byte indicate;

/* ---------------- calls from the protocol ---------------- */

static byte
SameAddr(const byte FAR *a, const byte FAR *b)
{
    word i;
    for (i = 0; i < 6; ++i)
    {
        if (a[i] != b[i])
        {
            return 0;
        }
    }
    return 1;
}

static word
FindMcast(const byte FAR *a)
{
    word i;
    for (i = 0; i < mcast.count && !SameAddr(mcast.addr[i].a, a); ++i)
    {
    }
    return i;
}

static word NDISCALL
GenReq(word prot_id, word handle, word parm, fpbyte buf, word op, word ds)
{
    word old = DevSetDS(ds);
    word rc = SUCCESS;
    word i, flags = IntOff();

    switch (op)
    {
        case OpenAdapter:
            if (ss.status & MS_OPEN)
            {
                rc = INVALID_FUNCTION;
            }
            ss.status |= MS_OPEN;
            break;

        case CloseAdapter:
            if (!(ss.status & MS_OPEN))
            {
                rc = INVALID_FUNCTION;
            }
            ss.status &= ~(dword)MS_OPEN;
            break;

        case SetPacketFilter:
            if (parm & ~7)
            {
                rc = INVALID_PARAMETER;
            }
            else
            {
                ss.filter = parm;
            }
            break;

        case SetLookAhead:              /* whole frames are always shown */
        case UpdateStatistics:
            break;

        case ClearStatistics:
            ss.rxFrames = ss.rxBytes = ss.rxNoBuf = ss.rxMcast = ss.rxBcast = 0;
            ss.rxMcastBytes = ss.rxBcastBytes = 0;
            ss.txFrames = ss.txBytes = ss.txMcast = ss.txBcast = 0;
            ss.txMcastBytes = ss.txBcastBytes = 0;
            break;

        case SetStationAddress:
            Copy(sc.currAddr, buf, 6);
            break;

        case AddMulticastAddress:
            if (FindMcast(buf) < mcast.count || mcast.count == NUM_MCAST)
            {
                rc = INVALID_PARAMETER;
            }
            else
            {
                Copy(mcast.addr[mcast.count].a, buf, 6);
                ++mcast.count;
            }
            break;

        case DelMulticastAddress:
            i = FindMcast(buf);
            if (i == mcast.count)
            {
                rc = INVALID_PARAMETER;
            }
            else
            {
                --mcast.count;
                Copy(mcast.addr[i].a, mcast.addr[mcast.count].a, 6);
            }
            break;

        default:
            rc = NOT_SUPPORTED;
    }
    IntRestore(flags);
    DevSetDS(old);
    return rc;
}

/* TCP/IP sends a frame.  Copied at once, so there is never a later confirmation. */
static word NDISCALL
XmitChain(word prot_id, word handle, fpbyte p, word ds)
{
    word old = DevSetDS(ds);
    TxDesc FAR *d = (TxDesc FAR *)p;
    word rc = SUCCESS;
    word i, n = 0, flags = IntOff();
    byte *to = ring[head % SLOTS].data;
    dword total = d->immLen;

    for (i = 0; i < d->count && i < MAX_BLOCKS; ++i)
    {
        total += d->blk[i].len;
    }
    if (d->count > MAX_BLOCKS || total < MIN_FRAME || total > MAX_FRAME)
    {
        rc = INVALID_PARAMETER;
    }
    else if (!isOpen)
    {
        ++ss.txHwErr;                   /* no cable: gone, but not an error */
    }
    else if (head - tail == SLOTS)
    {
        rc = OUT_OF_RESOURCE;
    }
    else
    {
        if (d->immLen)
        {
            Copy(to, d->imm, d->immLen);
            n = d->immLen;
        }
        for (i = 0; i < d->count && rc == SUCCESS; ++i)
        {
            word len = d->blk[i].len;
            fpbyte from = d->blk[i].ptr;
            if (!len)
            {
                continue;
            }
            if (d->blk[i].ptrType != 2)
            {
                if (DevPhysToGDT((dword)from, len, selXmit))
                {
                    rc = GENERAL_FAILURE;
                    break;
                }
                from = MakePtr(selXmit);
            }
            Copy(to + n, from, len);
            n += len;
        }
        if (rc == SUCCESS)
        {
            ring[head % SLOTS].len = n;
            ++head;
            ++ss.txFrames;
            ss.txBytes += n;
            if (to[0] & 1)
            {
                if ((to[0] & to[1] & to[2] & to[3] & to[4] & to[5]) == 0xFF)
                {
                    ++ss.txBcast;
                    ss.txBcastBytes += n;
                }
                else
                {
                    ++ss.txMcast;
                    ss.txMcastBytes += n;
                }
            }
            DevRun(EVENT(head));
        }
    }
    IntRestore(flags);
    DevSetDS(old);
    return rc;
}

/* TCP/IP copies (part of) the frame it is being shown. */
static word NDISCALL
XferData(fpword copied, word offset, fpbyte p, word ds)
{
    word old = DevSetDS(ds);
    TdDesc FAR *d = (TdDesc FAR *)p;
    word rc = SUCCESS;
    word i, n = 0, flags = IntOff();

    if (!rxLen)
    {
        rc = GENERAL_FAILURE;
    }
    else if (offset > rxLen || d->count > MAX_BLOCKS)
    {
        rc = INVALID_PARAMETER;
    }
    else
    {
        for (i = 0; i < d->count && offset + n < rxLen; ++i)
        {
            word len = d->blk[i].len;
            fpbyte to = d->blk[i].ptr;
            if (len > rxLen - offset - n)
            {
                len = rxLen - offset - n;
            }
            if (!len)
            {
                continue;
            }
            if (d->blk[i].ptrType != 2)
            {
                if (DevPhysToGDT((dword)to, len, selXmit))
                {
                    rc = GENERAL_FAILURE;
                    break;
                }
                to = MakePtr(selXmit);
            }
            Copy(to, rxFrame + offset + n, len);
            n += len;
        }
    }
    *copied = n;
    IntRestore(flags);
    DevSetDS(old);
    return rc;
}

static word NDISCALL
RcvRelease(word handle, word ds)        /* only for receive chains, not used */
{
    return INVALID_PARAMETER;
}

static void
AllowIndications(void)
{
    word flags = IntOff();
    if (indOff && --indOff == 0)
    {
        DevRun(EVENT(indOff));
    }
    IntRestore(flags);
}

static word NDISCALL
IndOn(word ds)
{
    word old = DevSetDS(ds);
    AllowIndications();
    DevSetDS(old);
    return SUCCESS;
}

static word NDISCALL
IndOff(word ds)
{
    word old = DevSetDS(ds);
    word flags = IntOff();
    ++indOff;
    IntRestore(flags);
    DevSetDS(old);
    return SUCCESS;
}

static word NDISCALL
SysReq(fptr p1, fptr p2, word parm, word op, word ds)
{
    word old = DevSetDS(ds);
    word rc = GENERAL_FAILURE;
    CommChar FAR *pcc = (CommChar FAR *)p1;

    if (op == SYS_BIND && !(ss.status & MS_BOUND) && pcc && pcc->lower && p2)
    {
        Copy(&prot, pcc->lower, sizeof(prot));
        protDS = pcc->dataSeg;
        *(CommChar FAR * FAR *)p2 = &cc;
        ss.status |= MS_BOUND;
        rc = SUCCESS;
    }
    DevSetDS(old);
    return rc;
}

/* ---------------- calls from the program ---------------- */

static word
Open(void)
{
    word rc = RP_DONE, flags;
    if (!(ss.status & MS_BOUND))
    {
        return RP_NOTREADY;
    }
    flags = IntOff();
    if (isOpen)
    {
        rc = RP_INUSE;
    }
    else
    {
        head = tail = 0;
        cancelled = 0;
        isOpen = 1;
    }
    IntRestore(flags);
    return rc;
}

static void
CancelRead(void)
{
    word flags = IntOff();
    cancelled = 1;
    DevRun(EVENT(head));
    IntRestore(flags);
}

static word
Close(void)
{
    if (!isOpen)
    {
        return RP_GENFAIL;
    }
    isOpen = 0;
    CancelRead();
    return RP_DONE;
}

static word
Read(RpRw FAR *rp)
{
    word n, room = rp->count;
    word rc = RP_DONE;

    rp->count = 0;
    IntOff();
    while (head == tail && !cancelled && isOpen)
    {
        if (DevBlock(EVENT(head), 0xFFFFFFFFUL, 0) == SIGNALED)
        {
            return RP_INTERRUPT;
        }
        IntOff();                       /* DevBlock returns with interrupts on */
    }
    if (cancelled || !isOpen)
    {
        cancelled = 0;
    }
    else
    {
        n = ring[tail % SLOTS].len;
        if (n > room)
        {
            rc = RP_BADPARM;            /* never half a frame; it is dropped */
        }
        else if (DevPhysToGDT(rp->buffer, n, selRead))
        {
            rc = RP_GENFAIL;
        }
        else
        {
            Copy(MakePtr(selRead), ring[tail % SLOTS].data, n);
            rp->count = n;
        }
        ++tail;
    }
    IntOn();
    return rc;
}

static byte
Wanted(void)
{
    if (!(ss.status & MS_OPEN))
    {
        return 0;
    }
    if (ss.filter & FLTR_PROMISCUOUS)
    {
        return 1;
    }
    if (!(rxFrame[0] & 1))
    {
        return (ss.filter & FLTR_DIRECTED) && SameAddr(rxFrame, sc.currAddr);
    }
    if ((rxFrame[0] & rxFrame[1] & rxFrame[2] & rxFrame[3] & rxFrame[4] & rxFrame[5]) == 0xFF)
    {
        return (ss.filter & FLTR_BROADCAST) != 0;
    }
    return (ss.filter & FLTR_DIRECTED) && FindMcast(rxFrame) < mcast.count;
}

static word
Write(RpRw FAR *rp)
{
    word n = rp->count;
    word rc = RP_DONE;

    if (n < MIN_FRAME || n > MAX_FRAME)
    {
        rp->count = 0;
        return RP_BADPARM;
    }

    /* one writer at a time, and only while TCP/IP accepts frames */
    IntOff();
    while (writing || indOff)
    {
        if (DevBlock(writing ? EVENT(writing) : EVENT(indOff), 1000, 0) == SIGNALED)
        {
            rp->count = 0;
            return RP_INTERRUPT;
        }
        IntOff();
    }
    writing = 1;
    ++indOff;                           /* TCP/IP must not be entered twice */
    IntOn();

    if (DevPhysToGDT(rp->buffer, n, selWrite))
    {
        rp->count = 0;
        rc = RP_WRITEFAULT;
        AllowIndications();
    }
    else
    {
        Copy(rxFrame, MakePtr(selWrite), n);
        if (Wanted())
        {
            ++ss.rxFrames;
            ss.rxBytes += n;
            if (rxFrame[0] & 1)
            {
                if (rxFrame[0] == 0xFF)
                {
                    ++ss.rxBcast;
                    ss.rxBcastBytes += n;
                }
                else
                {
                    ++ss.rxMcast;
                    ss.rxMcastBytes += n;
                }
            }
            indicate = 0xFF;
            rxLen = n;
            prot.rcvLookahead(cc.moduleId, n, n, rxFrame, &indicate, protDS);
            rxLen = 0;
            if (indicate)               /* else TCP/IP calls IndOn itself later */
            {
                AllowIndications();
            }
            prot.indComplete(cc.moduleId, protDS);
        }
        else
        {
            AllowIndications();
        }
    }
    IntOff();
    writing = 0;
    DevRun(EVENT(writing));
    IntOn();
    return rc;
}

static word
Ioctl(RpIoctl FAR *rp)
{
    if (rp->category == 0x88 && rp->function == 0x14)
    {
        return RP_DONE;
    }
    if (rp->category == 0x88 && rp->function == 0x5C)
    {
        CancelRead();
        return RP_DONE;
    }
    if (rp->category == 0x88 && rp->function == 0x60)
    {
        if (rp->dataLen < 6 || !rp->data || DevNoWrite(rp->data, 6))
        {
            return RP_BADPARM;
        }
        Copy(rp->data, sc.currAddr, 6);
        rp->dataLen = 6;
        return RP_DONE;
    }
    return RP_BADCMD;
}

static word
Init(RpInit FAR *rp)
{
    word ok;

#ifndef HOST_TEST
    Device_Help = rp->u.in.devHelp;
#endif
    sc.size = sizeof(sc);
    Copy(sc.type, "DIX+802.3", 10);
    sc.addrLen = 6;
    sc.mcast = &mcast;
    sc.linkSpeed = 100000000UL;
    sc.service = SVC_BROADCAST | SVC_MULTICAST | SVC_PROMISCUOUS | SVC_SET_ADDRESS
                 | SVC_STATS_CURRENT | SVC_OPEN_ADAPTER | SVC_GDT_ADDRESSES | SVC_MULTI_TRANSFER;
    sc.maxFrame = sc.txBlk = sc.rxBlk = MAX_FRAME;
    sc.txCap = (dword)MAX_FRAME * SLOTS;
    sc.rxCap = MAX_FRAME;
    sc.vendor[0] = sc.vendor[1] = sc.vendor[2] = 0xFF;
    sc.desc = desc;
    sc.txDepth = SLOTS;
    sc.maxBlocks = MAX_BLOCKS;

    ss.size = sizeof(ss);
    ss.diagTime = ss.clearTime = 0xFFFFFFFFUL;
    ss.status = MS_HW_OK;
    ss.rxCrc = ss.rxErr = ss.rxTooLong = ss.rxTooShort = ss.rxHwErr = ss.txTimeout = 0;

    upper.cc = &cc;
    upper.genReq = GenReq;
    upper.xmitChain = XmitChain;
    upper.xferData = XferData;
    upper.rcvRelease = RcvRelease;
    upper.indOn = IndOn;
    upper.indOff = IndOff;

    cc.size = sizeof(cc);
    cc.major = 1;
    cc.upLevel = cc.upType = cc.lowType = 1;
    cc.dataSeg = DevProtDS;
    cc.sysReq = SysReq;
    cc.sc = &sc;
    cc.ss = &ss;
    cc.upper = &upper;

    ok = DevAllocGDTSel(&selRead, 1) == 0 && DevAllocGDTSel(&selWrite, 1) == 0
         && DevAllocGDTSel(&selXmit, 1) == 0 && Configure(); /* PROTOCOL.INI and PROTMAN */
#ifndef HOST_TEST
    rp->u.out.units = 0;
    rp->u.out.finalCS = ok ? (word)EndOfCode : 0;
    rp->u.out.finalDS = ok ? (word)&EndOfData : 0;
    rp->u.out.bpb = 0;
#endif
    return ok ? RP_DONE : RP_GENFAIL;
}

#ifndef HOST_TEST
#pragma aux Strategy far parm [es bx];
#endif

void
Strategy(RpHead FAR *rp)
{
    word rc;
    switch (rp->command)
    {
        case CMD_INIT:
            rc = Init((RpInit FAR *)rp);
            break;

        case CMD_OPEN:
            rc = Open();
            break;

        case CMD_CLOSE:
            rc = Close();
            break;

        case CMD_READ:
            rc = Read((RpRw FAR *)rp);
            break;

        case CMD_WRITE:
        case CMD_WRITEV:
            rc = Write((RpRw FAR *)rp);
            break;

        case CMD_IOCTL:
            rc = Ioctl((RpIoctl FAR *)rp);
            break;

        case CMD_RFLUSH:
        case CMD_WFLUSH:
        case CMD_INIT_DONE:
            rc = RP_DONE;
            break;

        default:
            rc = RP_BADCMD;
    }
    rp->status = rc;
}

/*
 * ndis2.h - NDIS 2.0.1 and OS/2 device driver structures, and the kernel
 * services (DevHelps) the driver uses.
 *
 * Derived from ndis.h, devrp.h and devhelp.h of nveth, the NVIDIA NDIS driver
 * for OS/2, Copyright (C) 2007 nickk.  Converted to C and reduced.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation; either version 2 of the License, or (at your option)
 * any later version.  There is NO WARRANTY.
 */
#ifndef NDIS2_H
#define NDIS2_H

typedef unsigned char byte;
typedef unsigned short word;
typedef unsigned long dword;

#ifdef HOST_TEST                /* 32-bit Windows test build, see test\taptest.c */
#define FAR
#define NDISCALL
#else
#define FAR far
#define NDISCALL far pascal
#endif

typedef byte FAR *fpbyte;
typedef char FAR *fpchar;
typedef word FAR *fpword;
typedef void FAR *fptr;

#pragma pack(1)

/* ---- NDIS ---- */
#define opGetPMInfo         1
#define opRegisterModule    2
#define SYS_BIND            2

#define SetStationAddress   3
#define OpenAdapter         4
#define CloseAdapter        5
#define SetPacketFilter     7
#define AddMulticastAddress 8
#define DelMulticastAddress 9
#define UpdateStatistics    10
#define ClearStatistics     11
#define SetLookAhead        14

#define SUCCESS             0x0000
#define OUT_OF_RESOURCE     0x0006
#define INVALID_PARAMETER   0x0007
#define INVALID_FUNCTION    0x0008
#define NOT_SUPPORTED       0x0009
#define GENERAL_FAILURE     0x00FF

#define SVC_BROADCAST       0x00000001UL
#define SVC_MULTICAST       0x00000002UL
#define SVC_PROMISCUOUS     0x00000008UL
#define SVC_SET_ADDRESS     0x00000010UL
#define SVC_STATS_CURRENT   0x00000020UL
#define SVC_OPEN_ADAPTER    0x00000800UL
#define SVC_GDT_ADDRESSES   0x00004000UL
#define SVC_MULTI_TRANSFER  0x00008000UL

#define FLTR_DIRECTED       1
#define FLTR_BROADCAST      2
#define FLTR_PROMISCUOUS    4

#define MS_HW_OK            0x0007
#define MS_BOUND            0x0008
#define MS_OPEN             0x0010

#define NAME_LEN            16
#define NUM_MCAST           16
#define MAX_BLOCKS          8

typedef struct { word max, count; struct { byte a[16]; } addr[NUM_MCAST]; } MCastBuf;

typedef struct {
    word size; char type[NAME_LEN]; word addrLen;
    byte permAddr[16], currAddr[16];
    dword funcAddr; MCastBuf FAR *mcast;
    dword linkSpeed, service; word maxFrame;
    dword txCap; word txBlk; dword rxCap; word rxBlk;
    byte vendor[3], adapter; fpchar desc; word irq, txDepth, maxBlocks;
} MacChar;

typedef struct {
    word size; dword diagTime, status; word filter; fptr media; dword clearTime;
    dword rxFrames, rxCrc, rxBytes, rxNoBuf, rxMcast, rxBcast, rxErr, rxTooLong, rxTooShort,
          rxMcastBytes, rxBcastBytes, rxHwErr;
    dword txFrames, txBytes, txMcast, txBcast, txBcastBytes, txMcastBytes, txTimeout, txHwErr;
} MacStat;

struct CommChar;

typedef struct {
    struct CommChar FAR *cc;
    word (NDISCALL *genReq)(word, word, word, fpbyte, word, word);
    word (NDISCALL *xmitChain)(word, word, fpbyte, word);
    word (NDISCALL *xferData)(fpword, word, fpbyte, word);
    word (NDISCALL *rcvRelease)(word, word);
    word (NDISCALL *indOn)(word);
    word (NDISCALL *indOff)(word);
} MacDisp;

typedef struct {
    struct CommChar FAR *cc;
    dword flags;
    word (NDISCALL *reqConfirm)(word, word, word, word, word, word);
    word (NDISCALL *xmitConfirm)(word, word, word, word, word);
    word (NDISCALL *rcvLookahead)(word, word, word, fpbyte, fpbyte, word);
    word (NDISCALL *indComplete)(word, word);
    word (NDISCALL *rcvChain)(word, word, word, fpbyte, fpbyte, word);
    word (NDISCALL *statusInd)(word, word, fpbyte, word, word);
} ProtDisp;

typedef struct CommChar {
    word size, level, specLevel; byte major, minor; dword bindFunc;
    char name[NAME_LEN];
    byte upLevel, upType, lowLevel, lowType;
    word moduleId, dataSeg;
    word (NDISCALL *sysReq)(fptr, fptr, word, word, word);
    MacChar FAR *sc; MacStat FAR *ss; MacDisp FAR *upper; ProtDisp FAR *lower;
    dword rsv1, rsv2;
} CommChar;

typedef struct { byte ptrType, rsv; word len; fpbyte ptr; } DataBlk; /* type 0 physical, 2 GDT */
typedef struct { word immLen; fpbyte imm; word count; DataBlk blk[MAX_BLOCKS]; } TxDesc;
typedef struct { word count; DataBlk blk[MAX_BLOCKS]; } TdDesc;

typedef struct { word type, len; } Param;           /* the value follows */
typedef struct Keyword {
    struct Keyword FAR *next, FAR *prev; char key[NAME_LEN]; word count; Param param[1];
} Keyword;
typedef struct ModCfg {
    struct ModCfg FAR *next, FAR *prev; char name[NAME_LEN]; Keyword kw[1];
} ModCfg;
typedef struct { word opcode, status; fptr p1, p2; word w1; } PmReq;

/* ---- device driver request packets ---- */
typedef struct { byte length, unit, command; word status; byte flags, rsv[3]; fptr link; } RpHead;
typedef struct {
    RpHead h;
    union {
        struct { byte rsv; dword devHelp; fpchar args; byte drive; } in;
        struct { byte units; word finalCS, finalDS; fptr bpb; } out;
    } u;
} RpInit;
typedef struct { RpHead h; byte media; dword buffer; word count; dword start; word sfn; } RpRw;
typedef struct {
    RpHead h; byte category, function; fpbyte parm, data; word sfn, parmLen, dataLen;
} RpIoctl;

#pragma pack()

#define CMD_INIT      0
#define CMD_READ      4
#define CMD_RFLUSH    7
#define CMD_WRITE     8
#define CMD_WRITEV    9
#define CMD_WFLUSH    11
#define CMD_OPEN      13
#define CMD_CLOSE     14
#define CMD_IOCTL     16
#define CMD_INIT_DONE 31

#define RP_DONE       0x0100
#define RP_NOTREADY   0x8102
#define RP_BADCMD     0x8103
#define RP_WRITEFAULT 0x810A
#define RP_GENFAIL    0x810C
#define RP_INTERRUPT  0x8111
#define RP_BADPARM    0x8113
#define RP_INUSE      0x8114

/* ---- kernel services ---- */
#define EVENT(v) ((dword)(void FAR *)&(v))
#define WOKEN    0              /* DevBlock results */
#define TIMEDOUT 1
#define SIGNALED 2

word DevAllocGDTSel(word FAR *sel, word count);
word DevPhysToGDT(dword phys, word len, word sel);
word DevBlock(dword id, dword ms, byte noSignals);      /* call with interrupts off */
void DevRun(dword id);
word DevNoWrite(fptr p, word len);       /* nonzero if the caller may not write there */
word DevSetDS(word ds);
word IntOff(void);              /* returns the flags for IntRestore */
void IntRestore(word flags);
void IntOn(void);
void Copy(fptr to, const void FAR *from, word n);
fptr MakePtr(word sel);

#ifndef HOST_TEST
extern dword Device_Help;

#pragma aux DevAllocGDTSel = \
    "mov dl,2Dh" "call dword ptr Device_Help" "jc bad" "xor ax,ax" "bad:" \
    parm [es di] [cx] value [ax] modify [bx dx];

/* AX:BX physical address, CX length, SI selector */
#pragma aux DevPhysToGDT = \
    "xchg ax,bx" "mov dl,2Eh" "call dword ptr Device_Help" "jc bad" "xor ax,ax" "bad:" \
    parm [bx ax] [cx] [si] value [ax] modify [dx di];

/* AX:BX event, DI:CX milliseconds, DH nonzero to ignore signals */
#pragma aux DevBlock = \
    "xchg ax,bx" "xchg di,cx" "mov dl,04h" "call dword ptr Device_Help" \
    "mov ax,0" "jnc woke" "mov ax,1" "jz woke" "inc ax" "woke:" "sti" \
    parm [bx ax] [cx di] [dh] value [ax] modify [dx si es];

#pragma aux DevRun = \
    "xchg ax,bx" "mov dl,05h" "call dword ptr Device_Help" \
    parm [bx ax] modify [cx dx si di es];

/* AX:DI address, CX length, DH 1 = for writing */
#pragma aux DevNoWrite = \
    "xchg ax,di" "mov dx,0127h" "call dword ptr Device_Help" "mov ax,0" "jnc good" "inc ax" "good:" \
    parm [di ax] [cx] value [ax] modify [bx dx si es];

#pragma aux DevSetDS = "mov ax,ds" "mov ds,dx" parm [dx] value [ax];
#pragma aux IntOff = "pushf" "pop ax" "cli" value [ax];
#pragma aux IntRestore = "push ax" "popf" parm [ax];
#pragma aux IntOn = "sti";

#pragma aux Copy = \
    "push ds" "mov ds,dx" "cld" "shr cx,1" "rep movsw" "adc cx,cx" "rep movsb" "pop ds" \
    parm [es di] [dx si] [cx] modify [si di cx];

#pragma aux MakePtr = "xor ax,ax" parm [dx] value [dx ax];
#endif
#endif

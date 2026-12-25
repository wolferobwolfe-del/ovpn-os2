/*
 * config.c - start-up: find our section in PROTOCOL.INI and register with the
 * Protocol Manager.  Runs once, at ring 3, while CONFIG.SYS is processed.
 *
 * Follows nveth, the NVIDIA NDIS driver for OS/2, Copyright (C) 2007 nickk.
 * GNU GPL, version 2 or (at your option) any later version.  NO WARRANTY.
 */
#include "ndis2.h"
#include "ovpntap.h"

#ifndef HOST_TEST
#define API far pascal
#else
#define API
#endif
word API DOSOPEN(fpchar, fpword, dword FAR *, dword, word, word, word, dword);
word API DOSCLOSE(word);
word API DOSWRITE(word, fptr, word, fpword);
word API DOSDEVIOCTL(fptr, fptr, word, word, word);
word API DOSGETDATETIME(fptr);

static void
Say(char *s)
{
    word n = 0, done;
    while (s[n])
    {
        ++n;
    }
    DOSWRITE(1, s, n, &done);
}

static char
Upper(char c)
{
    return c >= 'a' && c <= 'z' ? c - 32 : c;
}

static byte
Same(fpchar a, char *b)
{
    word i;
    for (i = 0; i < NAME_LEN; ++i)
    {
        if (Upper(a[i]) != b[i])
        {
            return 0;
        }
        if (!b[i])
        {
            return 1;
        }
    }
    return 1;
}

static fpchar
FindString(ModCfg FAR *m, char *key)
{
    Keyword FAR *k;
    for (k = m->kw; k; k = k->next)
    {
        if (Same(k->key, key))
        {
            return k->count && k->param[0].type == 1 ? (fpchar)&k->param[1] : 0;
        }
    }
    return 0;
}

/* 12 hex digits, individual (not group) address */
static byte
ParseAddr(fpchar s, byte *to)
{
    word i;
    byte v;
    for (i = 0; i < 12; ++i)
    {
        char c = Upper(s[i]);
        if (c >= '0' && c <= '9')
        {
            v = c - '0';
        }
        else if (c >= 'A' && c <= 'F')
        {
            v = c - 'A' + 10;
        }
        else
        {
            return 0;
        }
        to[i / 2] = (byte)((to[i / 2] << 4) | v);
    }
    return s[12] == 0 && !(to[0] & 1);
}

word
Configure(void)
{
    static byte addr[6], now[12];
    static char hex[] = "0123456789ABCDEF";
    static char text[] = "............\r\n";
    static PmReq rq;
    static word h;
    static dword action;
    ModCfg FAR *m;
    fpchar s;
    word i, rc;

    Say("OpenVPN virtual Ethernet driver (GPL, no warranty)\r\n");
    if (DOSOPEN("PROTMAN$", &h, &action, 0, 0, 1, 0x42, 0))
    {
        Say("OVPNET$: PROTMAN is not loaded. Driver not loaded.\r\n");
        return 0;
    }
    rq.opcode = opGetPMInfo;
    rc = DOSDEVIOCTL(0, &rq, 0x58, 0x81, h);
    m = rc || rq.status ? 0 : (ModCfg FAR *)rq.p1;
    for (; m; m = m->next)
    {
        s = FindString(m, "DRIVERNAME");
        if (s && Same(s, "OVPNET$"))
        {
            break;
        }
    }
    if (!m)
    {
        DOSCLOSE(h);
        Say("OVPNET$: no section in PROTOCOL.INI. Driver not loaded.\r\n");
        return 0;
    }
    Copy(cc.name, m->name, NAME_LEN);

    s = FindString(m, "NETADDRESS");
    if (s && !ParseAddr(s, addr))
    {
        DOSCLOSE(h);
        Say("OVPNET$: NETADDRESS must be 12 hex digits, the 2nd even. Driver not loaded.\r\n");
        return 0;
    }
    if (!s)
    {
        /* locally administered, and different on each computer and boot */
        DOSGETDATETIME(now);            /* h m s 1/100 day month year.. */
        addr[0] = 0x02;
        addr[1] = 0x4F;
        addr[2] = (byte)(now[4] * 8 + now[5]);
        addr[3] = (byte)(now[0] * 10 + now[1]);
        addr[4] = (byte)(now[1] * 4 + now[2]);
        addr[5] = now[3];
    }
    Copy(sc.permAddr, addr, 6);
    Copy(sc.currAddr, addr, 6);

    rq.opcode = opRegisterModule;
    rq.status = 0;
    rq.p1 = &cc;
    rq.p2 = 0;
    rc = DOSDEVIOCTL(0, &rq, 0x58, 0x81, h);
    DOSCLOSE(h);
    if (rc || rq.status)
    {
        Say("OVPNET$: PROTMAN refused the driver. Driver not loaded.\r\n");
        return 0;
    }
    for (i = 0; i < 6; ++i)
    {
        text[i * 2] = hex[addr[i] >> 4];
        text[i * 2 + 1] = hex[addr[i] & 15];
    }
    Say("OVPNET$ loaded, address ");
    Say(text);
    return 1;
}

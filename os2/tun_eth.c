/*
 * tun_eth.c - carry a layer 3 (dev tun) tunnel over an Ethernet adapter
 *
 * OS/2 only has Ethernet-like virtual adapters.  To TCP/IP, the far side of
 * the tunnel is made to look like one machine that owns every address on the
 * subnet except ours: it answers all ARP requests, and all packets go to it.
 */
#include <string.h>
#include "tun_eth.h"

uint8_t tun_eth_mac[6] = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };
static const uint8_t far_mac[6] = { 0x06, 0x4f, 0x56, 0x50, 0x4e, 0x01 };

int
tun_eth_from_ip(uint8_t *f, int len, int *answer)
{
    int iplen;

    *answer = 0;
    if (len < ETH_HDR)
    {
        return 0;
    }
    if (!(f[6] & 1))
    {
        memcpy(tun_eth_mac, f + 6, 6);
    }

    if (f[12] == 0x08 && f[13] == 0x06)
    {
        static const uint8_t request[8] = { 0, 1, 8, 0, 6, 4, 0, 1 };
        static const uint8_t zero[4] = { 0 };
        uint8_t ip[4];
        uint8_t *a = f + ETH_HDR;       /* 8 sender MAC, 14 IP, 18 target MAC, 24 IP */
        /* Not when TCP/IP checks whether its own address is in use */
        if (len < ETH_HDR + 28 || memcmp(a, request, 8) || !memcmp(a + 14, a + 24, 4)
            || !memcmp(a + 14, zero, 4))
        {
            return 0;
        }
        a[7] = 2;
        memcpy(ip, a + 24, 4);
        memcpy(a + 18, a + 8, 10);
        memcpy(a + 8, far_mac, 6);
        memcpy(a + 14, ip, 4);
        memcpy(f, a + 18, 6);
        memcpy(f + 6, far_mac, 6);
        *answer = ETH_HDR + 28;
        if (len >= 60)
        {
            *answer = 60;
        }
        return 0;
    }

    if (f[12] != 0x08 || f[13] != 0x00 || len < ETH_HDR + 20 || (f[ETH_HDR] >> 4) != 4)
    {
        return 0;
    }
    iplen = (f[ETH_HDR + 2] << 8) | f[ETH_HDR + 3];     /* without Ethernet padding */
    return iplen >= 20 && iplen <= len - ETH_HDR ? iplen : 0;
}

int
tun_eth_to_ip(uint8_t *f, int iplen)
{
    if (iplen < 20 || (f[ETH_HDR] >> 4) != 4)
    {
        return 0;
    }
    memcpy(f, tun_eth_mac, 6);
    memcpy(f + 6, far_mac, 6);
    f[12] = 0x08;
    f[13] = 0x00;
    return iplen + ETH_HDR;
}

uint32_t
tun_eth_p2p_mask(uint32_t a, uint32_t b)
{
    uint32_t m;
    for (m = 0xfffffffcUL; m >= 0xffff0000UL; m <<= 1)
    {
        if ((a & m) == (b & m) && (a & ~m) && (b & ~m) && (a | m) != 0xffffffffUL
            && (b | m) != 0xffffffffUL)
        {
            return m;
        }
    }
    return 0;
}

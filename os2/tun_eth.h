/* tun_eth.h - carry a layer 3 (dev tun) tunnel over an Ethernet adapter */
#ifndef TUN_ETH_H
#define TUN_ETH_H
#include <stdint.h>
#define ETH_HDR 14

extern uint8_t tun_eth_mac[6];  /* our adapter's address; broadcast until known */

/* A frame TCP/IP sent.  Returns the length of the IPv4 packet at frame + 14,
 * or 0 if there is none.  If *answer is set, frame has become an ARP reply of
 * that length, to be given back to TCP/IP. */
int tun_eth_from_ip(uint8_t *frame, int len, int *answer);

/* Builds the header in front of an IPv4 packet at frame + 14.  Returns the
 * frame length, or 0 if the packet is not IPv4. */
int tun_eth_to_ip(uint8_t *frame, int iplen);

/* Netmask of the smallest subnet with both ends of a point-to-point link as
 * ordinary hosts (host byte order); 0 if it would be larger than a /16. */
uint32_t tun_eth_p2p_mask(uint32_t a, uint32_t b);
#endif

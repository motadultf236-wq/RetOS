/*
 * MotasimOS - Network Packet Buffer and Ethernet Framing
 * ---------------------------------------------------------------------
 * A single static packet buffer (one at a time is correct for our
 * polling model) and Ethernet frame build/parse helpers.
 *
 * All multi-byte fields in Ethernet, IP, ICMP are big-endian (network
 * byte order). The x86 is little-endian, so every 16/32-bit field is
 * read and written with explicit byte swapping. No htons/htonl since
 * we have no libc.
 */

#ifndef MOTASIMOS_NET_H
#define MOTASIMOS_NET_H

#include <stdint.h>

#define MOS_ETH_HEADER_SIZE  14
#define MOS_IP_HEADER_SIZE   20
#define MOS_ICMP_HEADER_SIZE 8
#define MOS_NET_BUF_SIZE     1518

#define MOS_ETHERTYPE_ARP  0x0806
#define MOS_ETHERTYPE_IP   0x0800
#define MOS_IP_PROTO_ICMP  1
#define MOS_ICMP_ECHO_REQ  8
#define MOS_ICMP_ECHO_REP  0

/* Static transmit/receive buffer - one packet at a time */
extern uint8_t gNetTxBuf[MOS_NET_BUF_SIZE];
extern uint8_t gNetRxBuf[MOS_NET_BUF_SIZE];

/* Our IP address (set during network init) */
extern uint8_t gNetMyIp[4];

/* Byte-swap helpers (network = big-endian, x86 = little-endian) */
static inline uint16_t MosNetHtons(uint16_t v)
{
    return (uint16_t)((v >> 8) | (v << 8));
}

static inline uint32_t MosNetHtonl(uint32_t v)
{
    return ((v & 0xFF000000u) >> 24) | ((v & 0x00FF0000u) >> 8) |
           ((v & 0x0000FF00u) << 8)  | ((v & 0x000000FFu) << 24);
}

/* Read/write big-endian 16-bit value at byte offset in a buffer */
static inline uint16_t MosNetRead16(const uint8_t *buf, uint16_t offset)
{
    return (uint16_t)((buf[offset] << 8) | buf[offset + 1]);
}

static inline void MosNetWrite16(uint8_t *buf, uint16_t offset, uint16_t val)
{
    buf[offset]     = (uint8_t)(val >> 8);
    buf[offset + 1] = (uint8_t)(val & 0xFF);
}

static inline uint32_t MosNetRead32(const uint8_t *buf, uint16_t offset)
{
    return ((uint32_t)buf[offset] << 24) | ((uint32_t)buf[offset+1] << 16) |
           ((uint32_t)buf[offset+2] << 8) | buf[offset+3];
}

static inline void MosNetWrite32(uint8_t *buf, uint16_t offset, uint32_t val)
{
    buf[offset]   = (uint8_t)(val >> 24);
    buf[offset+1] = (uint8_t)(val >> 16);
    buf[offset+2] = (uint8_t)(val >> 8);
    buf[offset+3] = (uint8_t)(val & 0xFF);
}

#endif /* MOTASIMOS_NET_H */

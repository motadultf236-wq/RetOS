/*
 * MotasimOS - ICMP Implementation
 * ---------------------------------------------------------------------
 * Fully original implementation of ICMP echo request/reply (RFC 792)
 * over IPv4 over Ethernet. No libc used.
 *
 * IP header layout (20 bytes, no options):
 *   [0]      Version (4) + IHL (5)  = 0x45
 *   [1]      DSCP/ECN               = 0x00
 *   [2..3]   Total Length
 *   [4..5]   Identification
 *   [6..7]   Flags + Fragment Offset = 0x4000 (don't fragment)
 *   [8]      TTL                    = 64
 *   [9]      Protocol               = 1 (ICMP)
 *   [10..11] Header Checksum
 *   [12..15] Source IP
 *   [16..19] Destination IP
 *
 * ICMP echo header (8 bytes):
 *   [0]  Type (8=request, 0=reply)
 *   [1]  Code = 0
 *   [2..3] Checksum
 *   [4..5] Identifier
 *   [6..7] Sequence Number
 */

#include "icmp.h"
#include "net.h"
#include "arp.h"
#include "ne2000.h"

#define PING_TIMEOUT    1000000
#define PING_PAYLOAD_SZ 32
#define PING_IDENTIFIER 0x4D4F   /* 'MO' */

static uint16_t gIcmpSeq = 0;

static uint16_t MosInetChecksum(const uint8_t *data, uint16_t len)
{
    uint32_t sum = 0;
    uint16_t i;

    for (i = 0; i + 1 < len; i += 2) {
        sum += (uint16_t)((data[i] << 8) | data[i+1]);
    }
    if (len & 1) { sum += (uint16_t)(data[len-1] << 8); }

    while (sum >> 16) { sum = (sum & 0xFFFF) + (sum >> 16); }

    return (uint16_t)(~sum);
}

static void MosBuildIcmpEcho(uint8_t *frame, const uint8_t destMac[6],
                               const uint8_t destIp[4], uint16_t seq)
{
    uint8_t myMac[6];
    uint16_t totalLen;
    uint16_t icmpChecksum;
    uint8_t  i;

    MosNe2000GetMac(myMac);
    totalLen = (uint16_t)(MOS_IP_HEADER_SIZE + MOS_ICMP_HEADER_SIZE + PING_PAYLOAD_SZ);

    /* Ethernet header */
    for (i = 0; i < 6; i++) { frame[i] = destMac[i]; }
    for (i = 0; i < 6; i++) { frame[6+i] = myMac[i]; }
    MosNetWrite16(frame, 12, MOS_ETHERTYPE_IP);

    /* IP header */
    frame[14] = 0x45;                       /* version 4, IHL 5 */
    frame[15] = 0x00;                       /* DSCP/ECN          */
    MosNetWrite16(frame, 16, totalLen);
    MosNetWrite16(frame, 18, seq);          /* identification     */
    MosNetWrite16(frame, 20, 0x4000);       /* don't fragment     */
    frame[22] = 64;                         /* TTL                */
    frame[23] = MOS_IP_PROTO_ICMP;
    MosNetWrite16(frame, 24, 0);            /* checksum=0 for now */
    for (i = 0; i < 4; i++) { frame[26+i] = gNetMyIp[i]; }
    for (i = 0; i < 4; i++) { frame[30+i] = destIp[i]; }

    /* IP header checksum */
    MosNetWrite16(frame, 24, MosInetChecksum(&frame[14], MOS_IP_HEADER_SIZE));

    /* ICMP echo request */
    frame[34] = MOS_ICMP_ECHO_REQ;
    frame[35] = 0;
    MosNetWrite16(frame, 36, 0);            /* checksum=0 for now */
    MosNetWrite16(frame, 38, PING_IDENTIFIER);
    MosNetWrite16(frame, 40, seq);
    for (i = 0; i < PING_PAYLOAD_SZ; i++) { frame[42+i] = (uint8_t)('a' + (i % 26)); }

    /* ICMP checksum covers ICMP header + payload */
    icmpChecksum = MosInetChecksum(&frame[34], (uint16_t)(MOS_ICMP_HEADER_SIZE + PING_PAYLOAD_SZ));
    MosNetWrite16(frame, 36, icmpChecksum);
}

uint8_t MosIcmpPing(const uint8_t targetIp[4], uint32_t *outRttMs)
{
    uint8_t  destMac[6];
    uint16_t seq;
    uint32_t timeout;
    uint16_t rxLen;

    if (!MosNe2000IsDetected()) { return 0; }

    if (!MosArpResolve(targetIp, destMac)) { return 0; }

    seq = ++gIcmpSeq;
    MosBuildIcmpEcho(gNetTxBuf, destMac, targetIp, seq);

    if (!MosNe2000Send(gNetTxBuf, (uint16_t)(MOS_ETH_HEADER_SIZE + MOS_IP_HEADER_SIZE +
                                              MOS_ICMP_HEADER_SIZE + PING_PAYLOAD_SZ))) {
        return 0;
    }

    for (timeout = 0; timeout < PING_TIMEOUT; timeout++) {
        if (!MosNe2000Receive(gNetRxBuf, MOS_NET_BUF_SIZE, &rxLen)) { continue; }

        {
            uint16_t ethertype = MosNetRead16(gNetRxBuf, 12);
            uint8_t  proto;
            uint8_t  icmpType;
            uint16_t rxSeq;
            uint16_t rxId;

            if (ethertype == MOS_ETHERTYPE_ARP) {
                MosArpHandlePacket(gNetRxBuf, rxLen);
                continue;
            }

            if (ethertype != MOS_ETHERTYPE_IP) { continue; }
            if (rxLen < MOS_ETH_HEADER_SIZE + MOS_IP_HEADER_SIZE + MOS_ICMP_HEADER_SIZE) { continue; }

            proto    = gNetRxBuf[23];
            icmpType = gNetRxBuf[34];
            rxId     = MosNetRead16(gNetRxBuf, 38);
            rxSeq    = MosNetRead16(gNetRxBuf, 40);

            if (proto    != MOS_IP_PROTO_ICMP)  { continue; }
            if (icmpType != MOS_ICMP_ECHO_REP)  { continue; }
            if (rxId     != PING_IDENTIFIER)     { continue; }
            if (rxSeq    != seq)                 { continue; }

            /* Got our reply - estimate RTT from iteration count.
             * Each iteration is roughly a few microseconds of polling;
             * 1000000 iterations ≈ a few seconds; scale accordingly. */
            *outRttMs = timeout / 500;
            if (*outRttMs == 0) { *outRttMs = 1; }
            return 1;
        }
    }

    return 0; /* timeout */
}

uint8_t MosIcmpParseIp(const char *str, uint8_t outIp[4])
{
    uint8_t  octet = 0;
    uint16_t val   = 0;
    uint8_t  dots  = 0;

    while (*str != '\0') {
        char c = *str++;

        if (c >= '0' && c <= '9') {
            val = (uint16_t)(val * 10 + (c - '0'));
            if (val > 255) { return 0; }
        } else if (c == '.') {
            if (dots >= 3) { return 0; }
            outIp[octet++] = (uint8_t)val;
            val = 0;
            dots++;
        } else {
            return 0;
        }
    }

    if (dots != 3) { return 0; }
    outIp[octet] = (uint8_t)val;
    return 1;
}

/*
 * MotasimOS - ARP Implementation
 * ---------------------------------------------------------------------
 * Fully original implementation of RFC 826 ARP for IPv4 over Ethernet.
 * No libc used.
 *
 * ARP packet layout (after Ethernet header, EtherType 0x0806):
 *   [0..1]   HTYPE = 0x0001 (Ethernet)
 *   [2..3]   PTYPE = 0x0800 (IPv4)
 *   [4]      HLEN  = 6
 *   [5]      PLEN  = 4
 *   [6..7]   OPER  = 1 (request) or 2 (reply)
 *   [8..13]  Sender MAC
 *   [14..17] Sender IP
 *   [18..23] Target MAC
 *   [24..27] Target IP
 *  Total: 28 bytes
 */

#include "arp.h"
#include "net.h"
#include "ne2000.h"

#define ARP_CACHE_SIZE 4
#define ARP_TIMEOUT    500000  /* polling iterations before giving up */

#define ARP_HTYPE  0x0001
#define ARP_PTYPE  0x0800
#define ARP_REQUEST 1
#define ARP_REPLY   2

typedef struct {
    uint8_t ip[4];
    uint8_t mac[6];
    uint8_t valid;
} MosArpEntry;

static MosArpEntry gArpCache[ARP_CACHE_SIZE];

static void MosMemCopy(uint8_t *dst, const uint8_t *src, uint16_t len)
{
    uint16_t i;
    for (i = 0; i < len; i++) { dst[i] = src[i]; }
}

static uint8_t MosIpEqual(const uint8_t *a, const uint8_t *b)
{
    return (uint8_t)(a[0]==b[0] && a[1]==b[1] && a[2]==b[2] && a[3]==b[3]);
}

static void MosArpCacheStore(const uint8_t ip[4], const uint8_t mac[6])
{
    uint8_t i;
    uint8_t oldest = 0;

    /* Update existing entry if present */
    for (i = 0; i < ARP_CACHE_SIZE; i++) {
        if (gArpCache[i].valid && MosIpEqual(gArpCache[i].ip, ip)) {
            MosMemCopy(gArpCache[i].mac, mac, 6);
            return;
        }
    }
    /* Find empty slot or evict slot 0 (simple FIFO) */
    for (i = 0; i < ARP_CACHE_SIZE; i++) {
        if (!gArpCache[i].valid) { oldest = i; break; }
    }
    MosMemCopy(gArpCache[oldest].ip,  ip,  4);
    MosMemCopy(gArpCache[oldest].mac, mac, 6);
    gArpCache[oldest].valid = 1;
}

static uint8_t MosArpCacheLookup(const uint8_t ip[4], uint8_t outMac[6])
{
    uint8_t i;
    for (i = 0; i < ARP_CACHE_SIZE; i++) {
        if (gArpCache[i].valid && MosIpEqual(gArpCache[i].ip, ip)) {
            MosMemCopy(outMac, gArpCache[i].mac, 6);
            return 1;
        }
    }
    return 0;
}

static void MosArpSendRequest(const uint8_t targetIp[4])
{
    uint8_t  myMac[6];
    uint8_t *f = gNetTxBuf;

    MosNe2000GetMac(myMac);

    /* Ethernet header */
    /* Dest: broadcast FF:FF:FF:FF:FF:FF */
    f[0]=0xFF; f[1]=0xFF; f[2]=0xFF; f[3]=0xFF; f[4]=0xFF; f[5]=0xFF;
    MosMemCopy(&f[6], myMac, 6);
    MosNetWrite16(f, 12, MOS_ETHERTYPE_ARP);

    /* ARP payload */
    MosNetWrite16(f, 14, ARP_HTYPE);
    MosNetWrite16(f, 16, ARP_PTYPE);
    f[18] = 6; f[19] = 4;
    MosNetWrite16(f, 20, ARP_REQUEST);
    MosMemCopy(&f[22], myMac, 6);
    MosMemCopy(&f[28], gNetMyIp, 4);
    f[32]=0; f[33]=0; f[34]=0; f[35]=0; f[36]=0; f[37]=0; /* target MAC: unknown */
    MosMemCopy(&f[38], targetIp, 4);

    MosNe2000Send(f, 42);
}

void MosArpHandlePacket(const uint8_t *ethFrame, uint16_t frameLen)
{
    const uint8_t *arp = ethFrame + MOS_ETH_HEADER_SIZE;
    uint16_t       oper;
    uint8_t        myMac[6];

    if (frameLen < MOS_ETH_HEADER_SIZE + 28) { return; }
    if (MosNetRead16(arp, 0) != ARP_HTYPE) { return; }
    if (MosNetRead16(arp, 2) != ARP_PTYPE) { return; }

    oper = MosNetRead16(arp, 6);

    /* Cache sender's MAC/IP regardless of request or reply */
    MosArpCacheStore(&arp[10], &arp[8]);

    if (oper == ARP_REQUEST && MosIpEqual(&arp[24], gNetMyIp)) {
        /* Someone is asking for our MAC — reply */
        uint8_t *f = gNetTxBuf;

        MosNe2000GetMac(myMac);

        MosMemCopy(&f[0], &ethFrame[6], 6);   /* dest = sender */
        MosMemCopy(&f[6], myMac, 6);
        MosNetWrite16(f, 12, MOS_ETHERTYPE_ARP);

        MosMemCopy(&f[14], arp, 8);            /* copy HTYPE/PTYPE/HLEN/PLEN/OPER area */
        MosNetWrite16(f, 20, ARP_REPLY);
        MosMemCopy(&f[22], myMac, 6);
        MosMemCopy(&f[28], gNetMyIp, 4);
        MosMemCopy(&f[32], &arp[8], 6);        /* target MAC = sender MAC */
        MosMemCopy(&f[38], &arp[14], 4);       /* target IP  = sender IP  */

        MosNe2000Send(f, 42);
    }
}

uint8_t MosArpResolve(const uint8_t targetIp[4], uint8_t outMac[6])
{
    uint32_t timeout;
    uint16_t rxLen;

    if (MosArpCacheLookup(targetIp, outMac)) { return 1; }

    MosArpSendRequest(targetIp);

    for (timeout = 0; timeout < ARP_TIMEOUT; timeout++) {
        if (MosNe2000Receive(gNetRxBuf, MOS_NET_BUF_SIZE, &rxLen)) {
            uint16_t ethertype = MosNetRead16(gNetRxBuf, 12);

            if (ethertype == MOS_ETHERTYPE_ARP) {
                MosArpHandlePacket(gNetRxBuf, rxLen);
            }
            if (MosArpCacheLookup(targetIp, outMac)) { return 1; }
        }
    }
    return 0;
}

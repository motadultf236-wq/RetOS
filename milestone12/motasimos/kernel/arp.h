/*
 * MotasimOS - ARP (Address Resolution Protocol)
 * ---------------------------------------------------------------------
 * Resolves IPv4 addresses to MAC addresses. Maintains a small static
 * ARP cache (4 entries) since dynamic allocation doesn't exist yet.
 * Sends ARP requests and waits (polling) for replies.
 */

#ifndef MOTASIMOS_ARP_H
#define MOTASIMOS_ARP_H

#include <stdint.h>

/* Sends an ARP request for targetIp. Polls for a reply up to ~1 second.
 * Returns 1 and fills outMac[6] if resolved, 0 on timeout. */
uint8_t MosArpResolve(const uint8_t targetIp[4], uint8_t outMac[6]);

/* Processes an incoming ARP packet (Ethernet payload starting at
 * arpData, length arpLen). Replies to ARP requests targeting our IP,
 * and caches any ARP replies we see. Call from the receive loop. */
void MosArpHandlePacket(const uint8_t *ethFrame, uint16_t frameLen);

#endif /* MOTASIMOS_ARP_H */

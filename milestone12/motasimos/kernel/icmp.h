/*
 * MotasimOS - ICMP Ping
 * ---------------------------------------------------------------------
 * Sends ICMP echo requests (ping) and waits for replies.
 * Uses ARP to resolve the target IP to a MAC before sending.
 */

#ifndef MOTASIMOS_ICMP_H
#define MOTASIMOS_ICMP_H

#include <stdint.h>

/* Pings targetIp. Fills outRttMs with a rough round-trip time estimate
 * based on polling iteration count. Returns 1 if a reply was received,
 * 0 on timeout. */
uint8_t MosIcmpPing(const uint8_t targetIp[4], uint32_t *outRttMs);

/* Parses a dotted-decimal IP string into 4 bytes.
 * Returns 1 on success, 0 on parse failure. */
uint8_t MosIcmpParseIp(const char *str, uint8_t outIp[4]);

#endif /* MOTASIMOS_ICMP_H */

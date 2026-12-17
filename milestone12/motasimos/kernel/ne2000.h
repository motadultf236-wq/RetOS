/*
 * MotasimOS - NE2000 NIC Driver
 * ---------------------------------------------------------------------
 * Full TX/RX implementation for the NE2000/RTL8029 NIC.
 *
 * NE2000 onboard RAM layout (256-byte pages):
 *   Page 0x40: TX buffer  (6 pages = 1536 bytes, fits max Ethernet frame)
 *   Page 0x46: RX ring start (PSTART)
 *   Page 0x80: RX ring end   (PSTOP)
 *
 * The receive ring is managed by two 8-bit page pointers:
 *   CURR (page 3 reg 0x07): where the card writes next incoming packet
 *   BNRY (page 0 reg 0x03): last page the driver has finished reading
 * A ring is empty when BNRY+1 == CURR (mod ring size).
 *
 * TX is simpler: write the packet into the TX buffer via remote DMA,
 * then issue a transmit command. One packet in flight at a time (no
 * TX queue) which is correct for our polling model.
 */

#ifndef MOTASIMOS_NE2000_H
#define MOTASIMOS_NE2000_H

#include <stdint.h>

#define MOS_NE2000_MAX_FRAME 1518

void    MosNe2000Init(void);
uint8_t MosNe2000IsDetected(void);
void    MosNe2000GetMac(uint8_t outMac[6]);

/* Sends a raw Ethernet frame. Returns 1 on success, 0 if NIC not
 * present or frame too large. Blocks (polls) until TX completes. */
uint8_t MosNe2000Send(const uint8_t *frame, uint16_t length);

/* Checks for a received frame. Returns 1 and writes up to bufLen bytes
 * into buf, reporting actual frame length via *outLength. Returns 0 if
 * the RX ring is empty. Call repeatedly to drain all pending frames. */
uint8_t MosNe2000Receive(uint8_t *buf, uint16_t bufLen, uint16_t *outLength);

#endif /* MOTASIMOS_NE2000_H */

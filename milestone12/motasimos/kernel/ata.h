/*
 * MotasimOS - ATA (IDE) PIO Disk Driver
 * ---------------------------------------------------------------------
 * Polling-based 28-bit LBA PIO driver for the primary ATA bus, master
 * drive. This talks directly to the disk controller's I/O ports - the
 * kernel has no other way to read/write disk once past the boot
 * chain, since stage2's BIOS-based disk access only exists in 16-bit
 * real mode.
 */

#ifndef MOTASIMOS_ATA_H
#define MOTASIMOS_ATA_H

#include <stdint.h>

/* Reads sectorCount 512-byte sectors starting at lba into buffer.
 * Returns 1 on success, 0 on error or timeout. */
uint8_t MosAtaReadSectors(uint32_t lba, uint8_t sectorCount, void *buffer);

/* Writes sectorCount 512-byte sectors starting at lba from buffer,
 * then flushes the drive's write cache. Returns 1 on success, 0 on
 * error or timeout. */
uint8_t MosAtaWriteSectors(uint32_t lba, uint8_t sectorCount, const void *buffer);

#endif /* MOTASIMOS_ATA_H */

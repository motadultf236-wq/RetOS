/*
 * MotasimOS - ATA (IDE) PIO Disk Driver
 * ---------------------------------------------------------------------
 * Fully original implementation of the standard ATA PIO register
 * protocol (I/O ports 0x1F0-0x1F7 on the primary bus) - a documented
 * hardware interface, not source code belonging to any OS project.
 */

#include "ata.h"
#include "io.h"

#define ATA_PRIMARY_DATA       0x1F0
#define ATA_PRIMARY_SECCOUNT   0x1F2
#define ATA_PRIMARY_LBA_LOW    0x1F3
#define ATA_PRIMARY_LBA_MID    0x1F4
#define ATA_PRIMARY_LBA_HIGH   0x1F5
#define ATA_PRIMARY_DRIVE_HEAD 0x1F6
#define ATA_PRIMARY_COMMAND    0x1F7
#define ATA_PRIMARY_STATUS     0x1F7

#define ATA_STATUS_ERR 0x01
#define ATA_STATUS_DRQ 0x08
#define ATA_STATUS_BSY 0x80

#define ATA_CMD_READ_SECTORS  0x20
#define ATA_CMD_WRITE_SECTORS 0x30
#define ATA_CMD_CACHE_FLUSH   0xE7

#define ATA_DRIVE_MASTER_LBA 0xE0 /* master drive, LBA addressing, head bits 0 */

static uint8_t MosAtaWaitReady(void)
{
    uint32_t timeout = 1000000;

    while (timeout != 0) {
        uint8_t status = MosInByte(ATA_PRIMARY_STATUS);

        if ((status & ATA_STATUS_BSY) == 0) {
            return (uint8_t)((status & ATA_STATUS_ERR) == 0);
        }
        timeout--;
    }
    return 0;
}

static uint8_t MosAtaWaitDataRequest(void)
{
    uint32_t timeout = 1000000;

    while (timeout != 0) {
        uint8_t status = MosInByte(ATA_PRIMARY_STATUS);

        if (status & ATA_STATUS_ERR) {
            return 0;
        }
        if (status & ATA_STATUS_DRQ) {
            return 1;
        }
        timeout--;
    }
    return 0;
}

static void MosAtaSelectLba(uint32_t lba, uint8_t sectorCount)
{
    MosOutByte(ATA_PRIMARY_DRIVE_HEAD, (uint8_t)(ATA_DRIVE_MASTER_LBA | ((lba >> 24) & 0x0F)));
    MosOutByte(ATA_PRIMARY_SECCOUNT, sectorCount);
    MosOutByte(ATA_PRIMARY_LBA_LOW, (uint8_t)(lba & 0xFF));
    MosOutByte(ATA_PRIMARY_LBA_MID, (uint8_t)((lba >> 8) & 0xFF));
    MosOutByte(ATA_PRIMARY_LBA_HIGH, (uint8_t)((lba >> 16) & 0xFF));
}

uint8_t MosAtaReadSectors(uint32_t lba, uint8_t sectorCount, void *buffer)
{
    uint16_t *dest = (uint16_t *)buffer;
    uint8_t   sector;

    if (!MosAtaWaitReady()) {
        return 0;
    }

    MosAtaSelectLba(lba, sectorCount);
    MosOutByte(ATA_PRIMARY_COMMAND, ATA_CMD_READ_SECTORS);

    for (sector = 0; sector < sectorCount; sector++) {
        int32_t word;

        if (!MosAtaWaitDataRequest()) {
            return 0;
        }
        for (word = 0; word < 256; word++) {
            dest[word] = MosInWord(ATA_PRIMARY_DATA);
        }
        dest += 256;
    }

    return 1;
}

uint8_t MosAtaWriteSectors(uint32_t lba, uint8_t sectorCount, const void *buffer)
{
    const uint16_t *src = (const uint16_t *)buffer;
    uint8_t          sector;

    if (!MosAtaWaitReady()) {
        return 0;
    }

    MosAtaSelectLba(lba, sectorCount);
    MosOutByte(ATA_PRIMARY_COMMAND, ATA_CMD_WRITE_SECTORS);

    for (sector = 0; sector < sectorCount; sector++) {
        int32_t word;

        if (!MosAtaWaitDataRequest()) {
            return 0;
        }
        for (word = 0; word < 256; word++) {
            MosOutWord(ATA_PRIMARY_DATA, src[word]);
        }
        src += 256;
    }

    if (!MosAtaWaitReady()) {
        return 0;
    }

    MosOutByte(ATA_PRIMARY_COMMAND, ATA_CMD_CACHE_FLUSH);
    return MosAtaWaitReady();
}

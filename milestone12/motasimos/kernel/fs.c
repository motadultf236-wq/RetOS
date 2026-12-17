/*
 * MotasimOS - MOSFS Filesystem
 * ---------------------------------------------------------------------
 * Fully original implementation. On-disk layout (all fields explicit
 * little-endian byte offsets - never derived from sizeof() of an
 * in-memory struct, since compiler struct padding must never leak
 * into a disk format):
 *
 *   LBA MOS_FS_START_LBA         : superblock (1 sector)
 *     bytes [0..3]   magic
 *     bytes [4..7]   nextFreeLba
 *     bytes [8..11]  fileCount
 *
 *   LBA MOS_FS_START_LBA+1 ..    : directory table (MOS_FS_DIR_SECTORS
 *                                  sectors, MOS_FS_ENTRIES_PER_SECTOR
 *                                  fixed-size entries per sector)
 *     each 32-byte entry:
 *       bytes [0..19]  name (NUL-padded)
 *       bytes [20..23] startLba
 *       bytes [24..27] sizeBytes
 *       byte  [28]     used
 *       bytes [29..31] reserved
 *
 *   LBA MOS_FS_DATA_START_LBA .. : file data, contiguous per file
 *
 * No libc (memcpy/memset) is used anywhere below - this is a
 * freestanding, -nostdlib kernel, so every buffer copy/zero is a
 * hand-written loop to avoid the compiler silently emitting a call to
 * a library function that does not exist in this environment.
 */

#include "fs.h"
#include "ata.h"

#define MOS_FS_MAGIC               0x53464F4Du /* 'MOFS' - this project's own format tag */
#define MOS_FS_SECTOR_SIZE         512u
#define MOS_FS_START_LBA           2048u
#define MOS_FS_DIR_SECTORS         2u
#define MOS_FS_ENTRY_DISK_SIZE     32u
#define MOS_FS_ENTRIES_PER_SECTOR  (MOS_FS_SECTOR_SIZE / MOS_FS_ENTRY_DISK_SIZE)
#define MOS_FS_DATA_START_LBA      (MOS_FS_START_LBA + 1u + MOS_FS_DIR_SECTORS)

typedef struct {
    char     name[MOS_FS_NAME_LENGTH + 1];
    uint32_t startLba;
    uint32_t sizeBytes;
    uint8_t  used;
} MosFsDirEntry;

static uint32_t      gNextFreeLba;
static uint32_t      gFileCount;
static MosFsDirEntry gDirectory[MOS_FS_MAX_FILES];

static uint32_t MosFsUnpackU32(const uint8_t *bytes)
{
    return ((uint32_t)bytes[0]) | ((uint32_t)bytes[1] << 8) |
           ((uint32_t)bytes[2] << 16) | ((uint32_t)bytes[3] << 24);
}

static void MosFsPackU32(uint8_t *bytes, uint32_t value)
{
    bytes[0] = (uint8_t)(value & 0xFF);
    bytes[1] = (uint8_t)((value >> 8) & 0xFF);
    bytes[2] = (uint8_t)((value >> 16) & 0xFF);
    bytes[3] = (uint8_t)((value >> 24) & 0xFF);
}

static uint8_t MosFsStringEquals(const char *a, const char *b)
{
    uint8_t i = 0;

    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) {
            return 0;
        }
        i++;
    }
    return (uint8_t)(a[i] == b[i]);
}

static void MosFsZeroSector(uint8_t *sector)
{
    uint32_t i;

    for (i = 0; i < MOS_FS_SECTOR_SIZE; i++) {
        sector[i] = 0;
    }
}

static void MosFsEncodeEntry(uint8_t *out, const MosFsDirEntry *entry)
{
    uint8_t i;

    for (i = 0; i <= MOS_FS_NAME_LENGTH; i++) {
        out[i] = (uint8_t)entry->name[i];
    }
    MosFsPackU32(&out[MOS_FS_NAME_LENGTH + 1], entry->startLba);
    MosFsPackU32(&out[MOS_FS_NAME_LENGTH + 5], entry->sizeBytes);
    out[MOS_FS_NAME_LENGTH + 9]  = entry->used;
    out[MOS_FS_NAME_LENGTH + 10] = 0;
    out[MOS_FS_NAME_LENGTH + 11] = 0;
    out[MOS_FS_NAME_LENGTH + 12] = 0;
}

static void MosFsDecodeEntry(const uint8_t *in, MosFsDirEntry *entry)
{
    uint8_t i;

    for (i = 0; i <= MOS_FS_NAME_LENGTH; i++) {
        entry->name[i] = (char)in[i];
    }
    entry->startLba  = MosFsUnpackU32(&in[MOS_FS_NAME_LENGTH + 1]);
    entry->sizeBytes = MosFsUnpackU32(&in[MOS_FS_NAME_LENGTH + 5]);
    entry->used      = in[MOS_FS_NAME_LENGTH + 9];
}

static void MosFsResetToEmpty(void)
{
    uint32_t i;

    gFileCount = 0;
    gNextFreeLba = MOS_FS_DATA_START_LBA;
    for (i = 0; i < MOS_FS_MAX_FILES; i++) {
        gDirectory[i].name[0] = '\0';
        gDirectory[i].startLba = 0;
        gDirectory[i].sizeBytes = 0;
        gDirectory[i].used = 0;
    }
}

static uint8_t MosFsFlushMetadata(void)
{
    uint8_t  superblock[MOS_FS_SECTOR_SIZE];
    uint32_t entryIndex;
    uint32_t sectorIndex;

    MosFsZeroSector(superblock);
    MosFsPackU32(&superblock[0], MOS_FS_MAGIC);
    MosFsPackU32(&superblock[4], gNextFreeLba);
    MosFsPackU32(&superblock[8], gFileCount);

    if (!MosAtaWriteSectors(MOS_FS_START_LBA, 1, superblock)) {
        return 0;
    }

    entryIndex = 0;
    for (sectorIndex = 0; sectorIndex < MOS_FS_DIR_SECTORS; sectorIndex++) {
        uint8_t  dirSector[MOS_FS_SECTOR_SIZE];
        uint32_t slot;

        MosFsZeroSector(dirSector);

        for (slot = 0; slot < MOS_FS_ENTRIES_PER_SECTOR; slot++) {
            if (entryIndex < gFileCount) {
                MosFsEncodeEntry(&dirSector[slot * MOS_FS_ENTRY_DISK_SIZE], &gDirectory[entryIndex]);
                entryIndex++;
            }
        }

        if (!MosAtaWriteSectors(MOS_FS_START_LBA + 1 + sectorIndex, 1, dirSector)) {
            return 0;
        }
    }

    return 1;
}

void MosFsMount(void)
{
    uint8_t  superblock[MOS_FS_SECTOR_SIZE];
    uint32_t magic;
    uint32_t entryIndex;
    uint32_t sectorIndex;

    MosFsResetToEmpty();

    if (!MosAtaReadSectors(MOS_FS_START_LBA, 1, superblock)) {
        return; /* disk not accessible - stays as a fresh empty filesystem */
    }

    magic = MosFsUnpackU32(&superblock[0]);
    if (magic != MOS_FS_MAGIC) {
        return; /* not formatted yet - stays as a fresh empty filesystem */
    }

    gNextFreeLba = MosFsUnpackU32(&superblock[4]);
    gFileCount = MosFsUnpackU32(&superblock[8]);
    if (gFileCount > MOS_FS_MAX_FILES) {
        gFileCount = MOS_FS_MAX_FILES;
    }

    entryIndex = 0;
    for (sectorIndex = 0; sectorIndex < MOS_FS_DIR_SECTORS && entryIndex < gFileCount; sectorIndex++) {
        uint8_t  dirSector[MOS_FS_SECTOR_SIZE];
        uint32_t slot;

        if (!MosAtaReadSectors(MOS_FS_START_LBA + 1 + sectorIndex, 1, dirSector)) {
            break;
        }

        for (slot = 0; slot < MOS_FS_ENTRIES_PER_SECTOR && entryIndex < gFileCount; slot++) {
            MosFsDecodeEntry(&dirSector[slot * MOS_FS_ENTRY_DISK_SIZE], &gDirectory[entryIndex]);
            entryIndex++;
        }
    }
}

uint8_t MosFsCreateFile(const char *name, const uint8_t *data, uint32_t sizeBytes)
{
    uint32_t sectorsNeeded;
    uint32_t targetIndex;
    uint32_t existingIndex;
    uint8_t  found = 0;
    uint32_t startLba;
    uint32_t sectorIndex;
    uint8_t  nameIndex;

    if (sizeBytes > MOS_FS_MAX_FILE_BYTES) {
        return 0;
    }

    for (existingIndex = 0; existingIndex < gFileCount; existingIndex++) {
        if (MosFsStringEquals(gDirectory[existingIndex].name, name)) {
            found = 1;
            targetIndex = existingIndex;
            break;
        }
    }

    if (!found) {
        if (gFileCount >= MOS_FS_MAX_FILES) {
            return 0; /* directory full */
        }
        targetIndex = gFileCount;
    }

    sectorsNeeded = (sizeBytes + MOS_FS_SECTOR_SIZE - 1) / MOS_FS_SECTOR_SIZE;
    if (sectorsNeeded == 0) {
        sectorsNeeded = 1;
    }

    startLba = gNextFreeLba;

    for (sectorIndex = 0; sectorIndex < sectorsNeeded; sectorIndex++) {
        uint8_t  sectorBuffer[MOS_FS_SECTOR_SIZE];
        uint32_t sourceOffset = sectorIndex * MOS_FS_SECTOR_SIZE;
        uint32_t byteInSector;

        for (byteInSector = 0; byteInSector < MOS_FS_SECTOR_SIZE; byteInSector++) {
            uint32_t sourceIndex = sourceOffset + byteInSector;
            sectorBuffer[byteInSector] = (sourceIndex < sizeBytes) ? data[sourceIndex] : 0;
        }

        if (!MosAtaWriteSectors(startLba + sectorIndex, 1, sectorBuffer)) {
            return 0;
        }
    }

    nameIndex = 0;
    while (name[nameIndex] != '\0' && nameIndex < MOS_FS_NAME_LENGTH) {
        gDirectory[targetIndex].name[nameIndex] = name[nameIndex];
        nameIndex++;
    }
    gDirectory[targetIndex].name[nameIndex] = '\0';
    gDirectory[targetIndex].startLba = startLba;
    gDirectory[targetIndex].sizeBytes = sizeBytes;
    gDirectory[targetIndex].used = 1;

    if (!found) {
        gFileCount++;
    }
    gNextFreeLba = startLba + sectorsNeeded;

    return MosFsFlushMetadata();
}

uint8_t MosFsReadFile(const char *name, uint8_t *outBuffer, uint32_t bufferCapacity, uint32_t *outSize)
{
    uint32_t index;

    for (index = 0; index < gFileCount; index++) {
        uint32_t sizeBytes;
        uint32_t sectorsToRead;
        uint32_t copyLength;
        uint32_t sectorIndex;

        if (!MosFsStringEquals(gDirectory[index].name, name)) {
            continue;
        }

        sizeBytes = gDirectory[index].sizeBytes;
        sectorsToRead = (sizeBytes + MOS_FS_SECTOR_SIZE - 1) / MOS_FS_SECTOR_SIZE;
        if (sectorsToRead == 0) {
            sectorsToRead = 1;
        }
        copyLength = (sizeBytes < bufferCapacity) ? sizeBytes : bufferCapacity;

        for (sectorIndex = 0; sectorIndex < sectorsToRead; sectorIndex++) {
            uint8_t  sectorBuffer[MOS_FS_SECTOR_SIZE];
            uint32_t destOffset = sectorIndex * MOS_FS_SECTOR_SIZE;
            uint32_t byteInSector;

            if (!MosAtaReadSectors(gDirectory[index].startLba + sectorIndex, 1, sectorBuffer)) {
                return 0;
            }

            for (byteInSector = 0; byteInSector < MOS_FS_SECTOR_SIZE; byteInSector++) {
                uint32_t destIndex = destOffset + byteInSector;

                if (destIndex < copyLength) {
                    outBuffer[destIndex] = sectorBuffer[byteInSector];
                }
            }
        }

        if (outSize != 0) {
            *outSize = copyLength;
        }
        return 1;
    }

    return 0;
}

uint8_t MosFsGetFileCount(void)
{
    return (uint8_t)gFileCount;
}

uint8_t MosFsGetFileInfo(uint8_t index, MosFsFileInfo *outInfo)
{
    uint8_t i;

    if (index >= gFileCount) {
        return 0;
    }

    for (i = 0; i <= MOS_FS_NAME_LENGTH; i++) {
        outInfo->name[i] = gDirectory[index].name[i];
    }
    outInfo->sizeBytes = gDirectory[index].sizeBytes;
    return 1;
}

uint8_t MosFsDeleteFile(const char *name)
{
    uint32_t index;
    uint32_t i;

    for (index = 0; index < gFileCount; index++) {
        if (MosFsStringEquals(gDirectory[index].name, name)) {
            /* Shift remaining entries down to fill the gap */
            for (i = index; i < gFileCount - 1; i++) {
                uint8_t j = 0;
                while (gDirectory[i + 1].name[j] != '\0') {
                    gDirectory[i].name[j] = gDirectory[i + 1].name[j];
                    j++;
                }
                gDirectory[i].name[j] = '\0';
                gDirectory[i].startLba  = gDirectory[i + 1].startLba;
                gDirectory[i].sizeBytes = gDirectory[i + 1].sizeBytes;
                gDirectory[i].used      = gDirectory[i + 1].used;
            }
            gDirectory[gFileCount - 1].name[0] = '\0';
            gDirectory[gFileCount - 1].used     = 0;
            gFileCount--;
            return MosFsFlushMetadata();
        }
    }
    return 0;
}

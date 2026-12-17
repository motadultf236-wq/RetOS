/*
 * MotasimOS - mosfsinstall
 * ---------------------------------------------------------------------
 * Host-side build tool: compiled natively for the development machine,
 * NOT freestanding, and never runs inside MotasimOS itself. Writes a
 * file directly into the MOSFS region of a MotasimOS disk image,
 * following exactly the same on-disk format kernel/fs.c implements at
 * runtime - so a file placed here at build time (like a bundled app)
 * is already visible to ls/cat/run once the OS boots.
 *
 * This is an independent second implementation of this project's own
 * disk format, not a copy of fs.c (fs.c cannot be reused directly - it
 * calls the kernel's ATA port-I/O driver, which only exists inside a
 * running MotasimOS kernel). A build-time installer being a separate
 * program from the kernel's own driver is completely ordinary; every
 * OS's "mkfs"-style tooling works this way.
 *
 * Usage: mosfsinstall <disk.img> <name-on-disk> <input-file>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MOS_FS_MAGIC              0x53464F4DUL
#define MOS_FS_SECTOR_SIZE        512UL
#define MOS_FS_START_LBA          2048UL
#define MOS_FS_DIR_SECTORS        2UL
#define MOS_FS_ENTRY_DISK_SIZE    32UL
#define MOS_FS_ENTRIES_PER_SECTOR (MOS_FS_SECTOR_SIZE / MOS_FS_ENTRY_DISK_SIZE)
#define MOS_FS_DATA_START_LBA     (MOS_FS_START_LBA + 1UL + MOS_FS_DIR_SECTORS)
#define MOS_FS_MAX_FILES          32UL
#define MOS_FS_NAME_LENGTH        19UL

static unsigned long ReadU32Le(const unsigned char *bytes)
{
    return (unsigned long)bytes[0] | ((unsigned long)bytes[1] << 8) |
           ((unsigned long)bytes[2] << 16) | ((unsigned long)bytes[3] << 24);
}

static void WriteU32Le(unsigned char *bytes, unsigned long value)
{
    bytes[0] = (unsigned char)(value & 0xFF);
    bytes[1] = (unsigned char)((value >> 8) & 0xFF);
    bytes[2] = (unsigned char)((value >> 16) & 0xFF);
    bytes[3] = (unsigned char)((value >> 24) & 0xFF);
}

static int ReadSector(FILE *disk, unsigned long lba, unsigned char *buffer)
{
    if (fseek(disk, (long)(lba * MOS_FS_SECTOR_SIZE), SEEK_SET) != 0) {
        return 0;
    }
    return fread(buffer, 1, MOS_FS_SECTOR_SIZE, disk) == MOS_FS_SECTOR_SIZE;
}

static int WriteSector(FILE *disk, unsigned long lba, const unsigned char *buffer)
{
    if (fseek(disk, (long)(lba * MOS_FS_SECTOR_SIZE), SEEK_SET) != 0) {
        return 0;
    }
    return fwrite(buffer, 1, MOS_FS_SECTOR_SIZE, disk) == MOS_FS_SECTOR_SIZE;
}

int main(int argc, char **argv)
{
    FILE          *disk;
    FILE          *input;
    unsigned char  superblock[MOS_FS_SECTOR_SIZE];
    unsigned long  magic;
    unsigned long  nextFreeLba;
    unsigned long  fileCount;
    long           inputSizeSigned;
    unsigned long  inputSize;
    unsigned char *inputData;
    unsigned long  sectorsNeeded;
    unsigned long  startLba;
    unsigned long  sectorIndex;
    unsigned char  dirEntry[MOS_FS_ENTRY_DISK_SIZE];
    unsigned long  dirSectorIndex;
    unsigned long  dirSlotIndex;
    unsigned char  dirSector[MOS_FS_SECTOR_SIZE];
    size_t         nameLength;
    size_t         i;

    if (argc != 4) {
        fprintf(stderr, "usage: %s <disk.img> <name-on-disk> <input-file>\n", argv[0]);
        return 1;
    }

    if (strlen(argv[2]) > MOS_FS_NAME_LENGTH) {
        fprintf(stderr, "mosfsinstall: name too long (max %lu chars)\n", MOS_FS_NAME_LENGTH);
        return 1;
    }

    disk = fopen(argv[1], "r+b");
    if (disk == NULL) {
        fprintf(stderr, "mosfsinstall: cannot open disk image %s\n", argv[1]);
        return 1;
    }

    input = fopen(argv[3], "rb");
    if (input == NULL) {
        fprintf(stderr, "mosfsinstall: cannot open input file %s\n", argv[3]);
        fclose(disk);
        return 1;
    }

    fseek(input, 0, SEEK_END);
    inputSizeSigned = ftell(input);
    fseek(input, 0, SEEK_SET);

    if (inputSizeSigned < 0) {
        fprintf(stderr, "mosfsinstall: cannot determine input size\n");
        fclose(input);
        fclose(disk);
        return 1;
    }
    inputSize = (unsigned long)inputSizeSigned;

    inputData = (unsigned char *)malloc(inputSize > 0 ? inputSize : 1);
    if (inputData == NULL) {
        fprintf(stderr, "mosfsinstall: out of memory\n");
        fclose(input);
        fclose(disk);
        return 1;
    }
    if (inputSize > 0 && fread(inputData, 1, inputSize, input) != inputSize) {
        fprintf(stderr, "mosfsinstall: short read on input file\n");
        free(inputData);
        fclose(input);
        fclose(disk);
        return 1;
    }
    fclose(input);

    if (!ReadSector(disk, MOS_FS_START_LBA, superblock)) {
        fprintf(stderr, "mosfsinstall: cannot read superblock sector (disk image too small?)\n");
        free(inputData);
        fclose(disk);
        return 1;
    }

    magic = ReadU32Le(&superblock[0]);
    if (magic == MOS_FS_MAGIC) {
        nextFreeLba = ReadU32Le(&superblock[4]);
        fileCount = ReadU32Le(&superblock[8]);
    } else {
        /* Not formatted yet - this install formats it. */
        nextFreeLba = MOS_FS_DATA_START_LBA;
        fileCount = 0;
    }

    if (fileCount >= MOS_FS_MAX_FILES) {
        fprintf(stderr, "mosfsinstall: directory is full\n");
        free(inputData);
        fclose(disk);
        return 1;
    }

    sectorsNeeded = (inputSize + MOS_FS_SECTOR_SIZE - 1) / MOS_FS_SECTOR_SIZE;
    if (sectorsNeeded == 0) {
        sectorsNeeded = 1;
    }
    startLba = nextFreeLba;

    for (sectorIndex = 0; sectorIndex < sectorsNeeded; sectorIndex++) {
        unsigned char sectorBuffer[MOS_FS_SECTOR_SIZE];
        unsigned long sourceOffset = sectorIndex * MOS_FS_SECTOR_SIZE;
        unsigned long byteInSector;

        for (byteInSector = 0; byteInSector < MOS_FS_SECTOR_SIZE; byteInSector++) {
            unsigned long sourceIndex = sourceOffset + byteInSector;
            sectorBuffer[byteInSector] = (sourceIndex < inputSize) ? inputData[sourceIndex] : 0;
        }

        if (!WriteSector(disk, startLba + sectorIndex, sectorBuffer)) {
            fprintf(stderr, "mosfsinstall: disk write error\n");
            free(inputData);
            fclose(disk);
            return 1;
        }
    }

    memset(dirEntry, 0, sizeof(dirEntry));
    nameLength = strlen(argv[2]);
    for (i = 0; i < nameLength; i++) {
        dirEntry[i] = (unsigned char)argv[2][i];
    }
    WriteU32Le(&dirEntry[MOS_FS_NAME_LENGTH + 1], startLba);
    WriteU32Le(&dirEntry[MOS_FS_NAME_LENGTH + 5], inputSize);
    dirEntry[MOS_FS_NAME_LENGTH + 9] = 1; /* used */

    dirSectorIndex = fileCount / MOS_FS_ENTRIES_PER_SECTOR;
    dirSlotIndex = fileCount % MOS_FS_ENTRIES_PER_SECTOR;

    if (!ReadSector(disk, MOS_FS_START_LBA + 1 + dirSectorIndex, dirSector)) {
        fprintf(stderr, "mosfsinstall: cannot read directory sector\n");
        free(inputData);
        fclose(disk);
        return 1;
    }
    memcpy(&dirSector[dirSlotIndex * MOS_FS_ENTRY_DISK_SIZE], dirEntry, MOS_FS_ENTRY_DISK_SIZE);
    if (!WriteSector(disk, MOS_FS_START_LBA + 1 + dirSectorIndex, dirSector)) {
        fprintf(stderr, "mosfsinstall: cannot write directory sector\n");
        free(inputData);
        fclose(disk);
        return 1;
    }

    memset(superblock, 0, sizeof(superblock));
    WriteU32Le(&superblock[0], MOS_FS_MAGIC);
    WriteU32Le(&superblock[4], startLba + sectorsNeeded);
    WriteU32Le(&superblock[8], fileCount + 1);
    if (!WriteSector(disk, MOS_FS_START_LBA, superblock)) {
        fprintf(stderr, "mosfsinstall: cannot write superblock\n");
        free(inputData);
        fclose(disk);
        return 1;
    }

    free(inputData);
    fclose(disk);

    printf("mosfsinstall: wrote '%s' (%lu bytes) at lba %lu\n", argv[2], inputSize, startLba);
    return 0;
}

/*
 * MotasimOS - mailpkg Package Manager
 * ---------------------------------------------------------------------
 * Fully original implementation. Parses the MPKG on-disk format
 * (see kernel/mpkg.h) and extracts each contained file into MOSFS.
 * No libc used - freestanding kernel, all string/copy ops are
 * hand-written loops.
 */

#include "mailpkg.h"
#include "mpkg.h"
#include "fs.h"

#define MOS_MPKG_MAX_SIZE (MOS_FS_MAX_FILE_BYTES)

static uint8_t  gPkgBuffer[MOS_MPKG_MAX_SIZE];
static uint8_t  gFileDataBuffer[MOS_MPKG_MAX_FILE_DATA];

static uint32_t MosMailpkgUnpackU32(const uint8_t *bytes)
{
    return ((uint32_t)bytes[0])
         | ((uint32_t)bytes[1] << 8)
         | ((uint32_t)bytes[2] << 16)
         | ((uint32_t)bytes[3] << 24);
}

static void MosMailpkgCopyStr(char *dst, const uint8_t *src, uint8_t maxLen)
{
    uint8_t i;

    for (i = 0; i < maxLen; i++) {
        dst[i] = (char)src[i];
        if (src[i] == 0) {
            break;
        }
    }
    dst[maxLen] = '\0';
}

static uint8_t MosMailpkgLoad(const char *pkgName, uint32_t *outSize)
{
    uint32_t fileSize;
    uint32_t magic;
    uint32_t version;

    if (!MosFsReadFile(pkgName, gPkgBuffer, MOS_MPKG_MAX_SIZE, &fileSize)) {
        return 0;
    }

    if (fileSize < MOS_MPKG_HEADER_SIZE) {
        return 0;
    }

    magic   = MosMailpkgUnpackU32(&gPkgBuffer[0]);
    version = MosMailpkgUnpackU32(&gPkgBuffer[4]);

    if (magic != MOS_MPKG_MAGIC) {
        return 0;
    }
    if (version != MOS_MPKG_VERSION) {
        return 0;
    }

    *outSize = fileSize;
    return 1;
}

uint8_t MosMailpkgInspect(const char *pkgName, MosMailpkgInfo *outInfo)
{
    uint32_t fileSize;

    if (!MosMailpkgLoad(pkgName, &fileSize)) {
        return 0;
    }

    MosMailpkgCopyStr(outInfo->name,        &gPkgBuffer[8],   MOS_MPKG_NAME_LENGTH);
    MosMailpkgCopyStr(outInfo->version,     &gPkgBuffer[40],  MOS_MPKG_VER_LENGTH);
    MosMailpkgCopyStr(outInfo->description, &gPkgBuffer[48],  MOS_MPKG_DESC_LENGTH);
    outInfo->fileCount = (uint8_t)MosMailpkgUnpackU32(&gPkgBuffer[112]);

    return 1;
}

uint8_t MosMailpkgInstall(const char *pkgName)
{
    uint32_t fileSize;
    uint32_t fileCount;
    uint32_t offset;
    uint32_t fileIndex;

    if (!MosMailpkgLoad(pkgName, &fileSize)) {
        return 0;
    }

    fileCount = MosMailpkgUnpackU32(&gPkgBuffer[112]);
    if (fileCount == 0 || fileCount > MOS_MPKG_MAX_FILES) {
        return 0;
    }

    offset = MOS_MPKG_HEADER_SIZE;

    for (fileIndex = 0; fileIndex < fileCount; fileIndex++) {
        char     fileName[MOS_MPKG_FILENAME_LENGTH + 1];
        uint32_t dataSize;
        uint32_t byteIndex;

        if (offset + MOS_MPKG_FILE_HEADER_SIZE > fileSize) {
            return 0;
        }

        MosMailpkgCopyStr(fileName, &gPkgBuffer[offset], MOS_MPKG_FILENAME_LENGTH);
        dataSize = MosMailpkgUnpackU32(&gPkgBuffer[offset + 24]);

        offset += MOS_MPKG_FILE_HEADER_SIZE;

        if (offset + dataSize > fileSize) {
            return 0;
        }
        if (dataSize > MOS_MPKG_MAX_FILE_DATA) {
            return 0;
        }

        for (byteIndex = 0; byteIndex < dataSize; byteIndex++) {
            gFileDataBuffer[byteIndex] = gPkgBuffer[offset + byteIndex];
        }

        if (!MosFsCreateFile(fileName, gFileDataBuffer, dataSize)) {
            return 0;
        }

        offset += dataSize;
    }

    return 1;
}

/*
 * MotasimOS - MEXE App Loader
 * ---------------------------------------------------------------------
 * Fully original implementation. MEXE on-disk format - a 16-byte
 * header (all fields explicit little-endian byte offsets, same
 * discipline as MOSFS) followed immediately by raw flat machine code:
 *
 *   bytes [0..3]   magic       - must equal MOS_EXE_MAGIC
 *   bytes [4..7]   entryOffset - byte offset of the entry point,
 *                                relative to the start of the code
 *                                (always 0 in this version: the app's
 *                                own linker script places its entry
 *                                function first)
 *   bytes [8..11]  codeSize    - length of the code blob that follows
 *   bytes [12..15] version     - format version, must equal 1
 *
 * No libc (memcpy/memset) is used below, same reasoning as fs.c: this
 * is a freestanding, -nostdlib kernel.
 */

#include "exec.h"
#include "mosapi.h"
#include "fs.h"
#include "font.h"

#define MOS_EXE_MAGIC       0x3158454Du /* 'MEX1' - this project's own format tag */
#define MOS_EXE_VERSION     1u
#define MOS_EXE_HEADER_SIZE 16u
#define MOS_EXE_MAX_CODE    (MOS_FS_MAX_FILE_BYTES - MOS_EXE_HEADER_SIZE)

#define MOS_EXEC_MAX_OUTPUT_LINES 5
#define MOS_EXEC_LINE_LENGTH      18

static uint8_t gExecFileBuffer[MOS_FS_MAX_FILE_BYTES];

static char    gOutputLines[MOS_EXEC_MAX_OUTPUT_LINES][MOS_EXEC_LINE_LENGTH + 1];
static uint8_t gOutputColors[MOS_EXEC_MAX_OUTPUT_LINES];
static uint8_t gOutputLineCount;

static uint32_t MosExecUnpackU32(const uint8_t *bytes)
{
    return ((uint32_t)bytes[0]) | ((uint32_t)bytes[1] << 8) |
           ((uint32_t)bytes[2] << 16) | ((uint32_t)bytes[3] << 24);
}

static void MosExecApiPrint(const char *text, uint8_t color)
{
    uint8_t i;

    if (gOutputLineCount >= MOS_EXEC_MAX_OUTPUT_LINES) {
        return; /* output area is full for this run - later lines are dropped */
    }

    i = 0;
    while (text[i] != '\0' && i < MOS_EXEC_LINE_LENGTH) {
        gOutputLines[gOutputLineCount][i] = text[i];
        i++;
    }
    gOutputLines[gOutputLineCount][i] = '\0';
    gOutputColors[gOutputLineCount] = color;
    gOutputLineCount++;
}

uint8_t MosExecRun(const char *name)
{
    uint32_t   fileSize;
    uint32_t   magic;
    uint32_t   entryOffset;
    uint32_t   codeSize;
    uint32_t   version;
    uint8_t   *codeDestination;
    uint32_t   i;
    MosAppApi  api;
    MosAppEntry entry;

    if (!MosFsReadFile(name, gExecFileBuffer, MOS_FS_MAX_FILE_BYTES, &fileSize)) {
        return 0;
    }

    if (fileSize < MOS_EXE_HEADER_SIZE) {
        return 0;
    }

    magic       = MosExecUnpackU32(&gExecFileBuffer[0]);
    entryOffset = MosExecUnpackU32(&gExecFileBuffer[4]);
    codeSize    = MosExecUnpackU32(&gExecFileBuffer[8]);
    version     = MosExecUnpackU32(&gExecFileBuffer[12]);

    if (magic != MOS_EXE_MAGIC) {
        return 0;
    }
    if (version != MOS_EXE_VERSION) {
        return 0;
    }
    if (codeSize > MOS_EXE_MAX_CODE) {
        return 0;
    }
    if (MOS_EXE_HEADER_SIZE + codeSize > fileSize) {
        return 0;
    }
    if (entryOffset >= codeSize) {
        return 0;
    }

    codeDestination = (uint8_t *)MOS_APP_LOAD_ADDRESS;
    for (i = 0; i < codeSize; i++) {
        codeDestination[i] = gExecFileBuffer[MOS_EXE_HEADER_SIZE + i];
    }

    gOutputLineCount = 0; /* fresh output area for this run */
    api.Print = MosExecApiPrint;

    entry = (MosAppEntry)(codeDestination + entryOffset);
    entry(&api);

    return 1;
}

void MosExecDrawOutput(int32_t x, int32_t y)
{
    uint8_t i;

    for (i = 0; i < gOutputLineCount; i++) {
        MosFontDrawString(x, y + (int32_t)i * 9, gOutputLines[i], gOutputColors[i]);
    }
}

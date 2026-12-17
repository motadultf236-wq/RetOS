/*
 * MotasimOS - mpkgbuild
 * ---------------------------------------------------------------------
 * Host-side build tool: compiled natively, never runs inside
 * MotasimOS. Creates a .mpkg archive from a simple text manifest file.
 *
 * Manifest format (plain text, one directive per line):
 *   name     <package-name>      (required, max 31 chars)
 *   version  <version-string>    (required, max 7 chars, e.g. "1.0.0")
 *   desc     <description>       (required, max 63 chars)
 *   app      <disk-name> <file>  (adds a MEXE app; disk-name is what
 *                                 mailpkg installs it as on MOSFS)
 *   cmd      <disk-name> <file>  (adds a command script/binary)
 *   data     <disk-name> <file>  (adds a plain data file)
 *
 * Lines starting with '#' are comments and are ignored.
 *
 * Usage: mpkgbuild <manifest.txt> <output.mpkg>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MOS_MPKG_MAGIC            0x474B504DUL
#define MOS_MPKG_VERSION          1UL
#define MOS_MPKG_HEADER_SIZE      120UL
#define MOS_MPKG_FILE_HEADER_SIZE 32UL
#define MOS_MPKG_NAME_LENGTH      31UL
#define MOS_MPKG_VER_LENGTH       7UL
#define MOS_MPKG_DESC_LENGTH      63UL
#define MOS_MPKG_FILENAME_LENGTH  19UL
#define MOS_MPKG_MAX_FILES        8UL
#define MOS_MPKG_MAX_FILE_DATA    16368UL

#define MOS_MPKG_FILETYPE_DATA    0UL
#define MOS_MPKG_FILETYPE_APP     1UL
#define MOS_MPKG_FILETYPE_CMD     2UL

typedef struct {
    char          diskName[20];
    unsigned long fileType;
    char          sourcePath[256];
} MpkgFileEntry;

static char          gName[32];
static char          gVersion[8];
static char          gDesc[64];
static MpkgFileEntry gFiles[8];
static unsigned long gFileCount;

static void WriteU32Le(FILE *out, unsigned long value)
{
    unsigned char bytes[4];
    bytes[0] = (unsigned char)(value & 0xFF);
    bytes[1] = (unsigned char)((value >> 8) & 0xFF);
    bytes[2] = (unsigned char)((value >> 16) & 0xFF);
    bytes[3] = (unsigned char)((value >> 24) & 0xFF);
    fwrite(bytes, 1, 4, out);
}

static void WritePaddedStr(FILE *out, const char *str, size_t fieldSize)
{
    size_t i;
    size_t len = strlen(str);

    for (i = 0; i < fieldSize; i++) {
        fputc((i < len) ? str[i] : 0, out);
    }
}

static void TrimRight(char *str)
{
    size_t len = strlen(str);

    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r' ||
                        str[len - 1] == ' '  || str[len - 1] == '\t')) {
        str[--len] = '\0';
    }
}

static int ParseManifest(const char *manifestPath)
{
    FILE *f;
    char  line[512];

    f = fopen(manifestPath, "r");
    if (f == NULL) {
        fprintf(stderr, "mpkgbuild: cannot open manifest %s\n", manifestPath);
        return 0;
    }

    gName[0] = '\0';
    gVersion[0] = '\0';
    gDesc[0] = '\0';
    gFileCount = 0;

    while (fgets(line, sizeof(line), f) != NULL) {
        char *p = line;
        char  keyword[32];
        char  arg1[256];
        char  arg2[256];
        int   parsed;

        TrimRight(line);
        while (*p == ' ' || *p == '\t') { p++; }
        if (*p == '#' || *p == '\0') { continue; }

        parsed = sscanf(p, "%31s %255s %255s", keyword, arg1, arg2);
        if (parsed < 1) { continue; }

        if (strcmp(keyword, "name") == 0 && parsed >= 2) {
            strncpy(gName, arg1, MOS_MPKG_NAME_LENGTH);
            gName[MOS_MPKG_NAME_LENGTH] = '\0';
        } else if (strcmp(keyword, "version") == 0 && parsed >= 2) {
            strncpy(gVersion, arg1, MOS_MPKG_VER_LENGTH);
            gVersion[MOS_MPKG_VER_LENGTH] = '\0';
        } else if (strcmp(keyword, "desc") == 0 && parsed >= 2) {
            /* desc can have spaces - grab everything after "desc " */
            const char *descStart = p + 4;
            while (*descStart == ' ' || *descStart == '\t') { descStart++; }
            strncpy(gDesc, descStart, MOS_MPKG_DESC_LENGTH);
            gDesc[MOS_MPKG_DESC_LENGTH] = '\0';
        } else if ((strcmp(keyword, "app")  == 0 ||
                    strcmp(keyword, "cmd")  == 0 ||
                    strcmp(keyword, "data") == 0) && parsed >= 3) {
            if (gFileCount >= MOS_MPKG_MAX_FILES) {
                fprintf(stderr, "mpkgbuild: too many files (max %lu)\n", MOS_MPKG_MAX_FILES);
                fclose(f);
                return 0;
            }
            strncpy(gFiles[gFileCount].diskName, arg1, MOS_MPKG_FILENAME_LENGTH);
            gFiles[gFileCount].diskName[MOS_MPKG_FILENAME_LENGTH] = '\0';
            strncpy(gFiles[gFileCount].sourcePath, arg2, 255);
            gFiles[gFileCount].sourcePath[255] = '\0';

            if (strcmp(keyword, "app")  == 0) { gFiles[gFileCount].fileType = MOS_MPKG_FILETYPE_APP; }
            else if (strcmp(keyword, "cmd")  == 0) { gFiles[gFileCount].fileType = MOS_MPKG_FILETYPE_CMD; }
            else { gFiles[gFileCount].fileType = MOS_MPKG_FILETYPE_DATA; }

            gFileCount++;
        } else {
            fprintf(stderr, "mpkgbuild: unrecognized directive '%s'\n", keyword);
        }
    }

    fclose(f);

    if (gName[0] == '\0') { fprintf(stderr, "mpkgbuild: manifest missing 'name'\n"); return 0; }
    if (gVersion[0] == '\0') { fprintf(stderr, "mpkgbuild: manifest missing 'version'\n"); return 0; }
    if (gDesc[0] == '\0') { fprintf(stderr, "mpkgbuild: manifest missing 'desc'\n"); return 0; }
    if (gFileCount == 0) { fprintf(stderr, "mpkgbuild: manifest has no files\n"); return 0; }

    return 1;
}

int main(int argc, char **argv)
{
    FILE          *out;
    unsigned long  fileIndex;

    if (argc != 3) {
        fprintf(stderr, "usage: %s <manifest.txt> <output.mpkg>\n", argv[0]);
        return 1;
    }

    if (!ParseManifest(argv[1])) {
        return 1;
    }

    out = fopen(argv[2], "wb");
    if (out == NULL) {
        fprintf(stderr, "mpkgbuild: cannot open output %s\n", argv[2]);
        return 1;
    }

    /* Write 120-byte package header */
    WriteU32Le(out, MOS_MPKG_MAGIC);
    WriteU32Le(out, MOS_MPKG_VERSION);
    WritePaddedStr(out, gName,    32);
    WritePaddedStr(out, gVersion, 8);
    WritePaddedStr(out, gDesc,    64);
    WriteU32Le(out, gFileCount);
    WriteU32Le(out, 0); /* reserved */

    for (fileIndex = 0; fileIndex < gFileCount; fileIndex++) {
        FILE          *src;
        long           srcSizeSigned;
        unsigned long  srcSize;
        unsigned char *data;

        src = fopen(gFiles[fileIndex].sourcePath, "rb");
        if (src == NULL) {
            fprintf(stderr, "mpkgbuild: cannot open %s\n", gFiles[fileIndex].sourcePath);
            fclose(out);
            return 1;
        }

        fseek(src, 0, SEEK_END);
        srcSizeSigned = ftell(src);
        fseek(src, 0, SEEK_SET);

        if (srcSizeSigned < 0 || (unsigned long)srcSizeSigned > MOS_MPKG_MAX_FILE_DATA) {
            fprintf(stderr, "mpkgbuild: file %s too large (max %lu bytes)\n",
                    gFiles[fileIndex].sourcePath, MOS_MPKG_MAX_FILE_DATA);
            fclose(src);
            fclose(out);
            return 1;
        }
        srcSize = (unsigned long)srcSizeSigned;

        data = (unsigned char *)malloc(srcSize > 0 ? srcSize : 1);
        if (data == NULL) {
            fprintf(stderr, "mpkgbuild: out of memory\n");
            fclose(src);
            fclose(out);
            return 1;
        }
        if (srcSize > 0 && fread(data, 1, srcSize, src) != srcSize) {
            fprintf(stderr, "mpkgbuild: short read on %s\n", gFiles[fileIndex].sourcePath);
            free(data);
            fclose(src);
            fclose(out);
            return 1;
        }
        fclose(src);

        /* Write 32-byte file header */
        WritePaddedStr(out, gFiles[fileIndex].diskName, 20);
        WriteU32Le(out, gFiles[fileIndex].fileType);
        WriteU32Le(out, srcSize);
        WriteU32Le(out, 0); /* reserved */

        /* Write raw file data */
        if (srcSize > 0) {
            fwrite(data, 1, srcSize, out);
        }
        free(data);

        printf("  + %s (%s, %lu bytes, type=%lu)\n",
               gFiles[fileIndex].diskName,
               gFiles[fileIndex].sourcePath,
               srcSize,
               gFiles[fileIndex].fileType);
    }

    fclose(out);
    printf("mpkgbuild: wrote %s (%lu files)\n", argv[2], gFileCount);
    return 0;
}

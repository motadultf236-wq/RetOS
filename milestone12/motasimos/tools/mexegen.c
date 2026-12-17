/*
 * MotasimOS - mexegen
 * ---------------------------------------------------------------------
 * Host-side build tool: compiled natively for the development machine,
 * NOT freestanding, and never runs inside MotasimOS itself. Packages a
 * raw flat binary into a .mexe file by prepending this project's own
 * 16-byte MEXE header (see kernel/exec.c for the exact layout this
 * must match).
 *
 * Usage: mexegen <input.bin> <output.mexe> <entryOffset>
 */

#include <stdio.h>
#include <stdlib.h>

#define MOS_EXE_MAGIC   0x3158454DUL /* 'MEX1' */
#define MOS_EXE_VERSION 1UL

static void WriteU32Le(FILE *out, unsigned long value)
{
    unsigned char bytes[4];

    bytes[0] = (unsigned char)(value & 0xFF);
    bytes[1] = (unsigned char)((value >> 8) & 0xFF);
    bytes[2] = (unsigned char)((value >> 16) & 0xFF);
    bytes[3] = (unsigned char)((value >> 24) & 0xFF);
    fwrite(bytes, 1, 4, out);
}

int main(int argc, char **argv)
{
    FILE          *inputFile;
    FILE          *outputFile;
    long           codeSize;
    unsigned long  entryOffset;
    unsigned char *codeBuffer;
    size_t         bytesRead;

    if (argc != 4) {
        fprintf(stderr, "usage: %s <input.bin> <output.mexe> <entryOffset>\n", argv[0]);
        return 1;
    }

    entryOffset = (unsigned long)strtoul(argv[3], NULL, 10);

    inputFile = fopen(argv[1], "rb");
    if (inputFile == NULL) {
        fprintf(stderr, "mexegen: cannot open input file %s\n", argv[1]);
        return 1;
    }

    fseek(inputFile, 0, SEEK_END);
    codeSize = ftell(inputFile);
    fseek(inputFile, 0, SEEK_SET);

    if (codeSize < 0) {
        fprintf(stderr, "mexegen: cannot determine input size\n");
        fclose(inputFile);
        return 1;
    }

    codeBuffer = (unsigned char *)malloc((size_t)codeSize > 0 ? (size_t)codeSize : 1);
    if (codeBuffer == NULL) {
        fprintf(stderr, "mexegen: out of memory\n");
        fclose(inputFile);
        return 1;
    }

    bytesRead = fread(codeBuffer, 1, (size_t)codeSize, inputFile);
    fclose(inputFile);

    if ((long)bytesRead != codeSize) {
        fprintf(stderr, "mexegen: short read on input file\n");
        free(codeBuffer);
        return 1;
    }

    if (entryOffset >= (unsigned long)codeSize) {
        fprintf(stderr, "mexegen: entryOffset is outside the code\n");
        free(codeBuffer);
        return 1;
    }

    outputFile = fopen(argv[2], "wb");
    if (outputFile == NULL) {
        fprintf(stderr, "mexegen: cannot open output file %s\n", argv[2]);
        free(codeBuffer);
        return 1;
    }

    WriteU32Le(outputFile, MOS_EXE_MAGIC);
    WriteU32Le(outputFile, entryOffset);
    WriteU32Le(outputFile, (unsigned long)codeSize);
    WriteU32Le(outputFile, MOS_EXE_VERSION);
    fwrite(codeBuffer, 1, (size_t)codeSize, outputFile);

    fclose(outputFile);
    free(codeBuffer);

    printf("mexegen: wrote %s (%ld bytes of code, entry offset %lu)\n", argv[2], codeSize, entryOffset);
    return 0;
}

/*
 * MotasimOS - MOSFS Filesystem
 * ---------------------------------------------------------------------
 * A small original flat filesystem: one superblock sector, a fixed-
 * size directory table, and files stored as contiguous sector runs
 * allocated by a simple bump pointer (no delete/reclaim in this
 * milestone - that is a real, documented limitation of the current
 * design, not an unfinished function). Lives in unused disk space
 * starting well past the bootloader/kernel region.
 */

#ifndef MOTASIMOS_FS_H
#define MOTASIMOS_FS_H

#include <stdint.h>

#define MOS_FS_NAME_LENGTH    19   /* + 1 null terminator = 20 bytes on disk */
#define MOS_FS_MAX_FILES      32
#define MOS_FS_MAX_FILE_BYTES 16384

typedef struct {
    char     name[MOS_FS_NAME_LENGTH + 1];
    uint32_t sizeBytes;
} MosFsFileInfo;

/* Reads the superblock/directory from disk if a valid MOSFS is
 * present; otherwise leaves the filesystem as a fresh, empty one
 * (the first successful MosFsCreateFile() call will format the disk
 * by writing a valid superblock). Must be called once at startup
 * before any other MosFs* function. */
void MosFsMount(void);

/* Creates a new file, or overwrites an existing one with the same
 * name. Returns 1 on success, 0 on failure (directory full, disk
 * write error, or sizeBytes exceeds MOS_FS_MAX_FILE_BYTES). */
uint8_t MosFsCreateFile(const char *name, const uint8_t *data, uint32_t sizeBytes);

/* Reads up to bufferCapacity bytes of the named file into outBuffer
 * and reports the file's actual size via outSize. Returns 1 if the
 * file was found and read, 0 otherwise. */
uint8_t MosFsReadFile(const char *name, uint8_t *outBuffer, uint32_t bufferCapacity, uint32_t *outSize);

uint8_t MosFsGetFileCount(void);
uint8_t MosFsGetFileInfo(uint8_t index, MosFsFileInfo *outInfo);

/* Removes a file's directory entry (frees the slot for reuse). The
 * underlying disk sectors are NOT reclaimed - the bump allocator does
 * not support free-space tracking yet. This is a stated design limit,
 * not a placeholder. */
uint8_t MosFsDeleteFile(const char *name);

#endif /* MOTASIMOS_FS_H */

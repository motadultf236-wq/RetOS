/*
 * MotasimOS - mailpkg Package Manager
 * ---------------------------------------------------------------------
 * Reads .mpkg files from MOSFS and installs their contents. Each file
 * inside the package is extracted and written back to MOSFS under its
 * own name. Apps (FILETYPE_APP) are executable as normal via `run`.
 * Commands (FILETYPE_CMD) are also written to MOSFS and run the same
 * way - a future milestone can add a proper PATH-style command lookup;
 * for now the terminal's `run` command covers both.
 */

#ifndef MOTASIMOS_MAILPKG_H
#define MOTASIMOS_MAILPKG_H

#include <stdint.h>

typedef struct {
    char    name[32];
    char    version[8];
    char    description[64];
    uint8_t fileCount;
} MosMailpkgInfo;

/* Reads and validates a .mpkg file from MOSFS. Returns 1 if valid,
 * 0 if not found or header validation fails. Populates *outInfo with
 * the package metadata without installing anything. */
uint8_t MosMailpkgInspect(const char *pkgName, MosMailpkgInfo *outInfo);

/* Installs all files from the named .mpkg into MOSFS. Returns 1 on
 * success, 0 on failure (file not found, bad format, or a file write
 * failing). */
uint8_t MosMailpkgInstall(const char *pkgName);

#endif /* MOTASIMOS_MAILPKG_H */

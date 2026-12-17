/*
 * MotasimOS - MPKG Package Format
 * ---------------------------------------------------------------------
 * Original archive format for MotasimOS packages. On-disk layout:
 *
 *   Package header (64 bytes, all fields little-endian):
 *     bytes [0..3]   magic      = 0x474B504Du ('MPKG')
 *     bytes [4..7]   version    = 1
 *     bytes [8..39]  name       (32 bytes, NUL-padded)
 *     bytes [40..47] pkgVersion (8 bytes, NUL-padded, e.g. "1.0.0")
 *     bytes [48..111] desc      (64 bytes, NUL-padded)
 *     bytes [112..115] fileCount
 *     bytes [116..119] reserved
 *
 *   For each file (file header is 32 bytes):
 *     bytes [0..19]  filename   (20 bytes, NUL-padded)
 *     bytes [20..23] fileType   (0=data, 1=mexe app, 2=terminal command)
 *     bytes [24..27] dataSize   (bytes of file data that follow)
 *     bytes [28..31] reserved
 *
 *   Immediately after each file header: dataSize bytes of raw file data.
 *   Files are stored consecutively with no padding between them.
 *
 * No compression in this version - that is a stated design decision for
 * this milestone, not an unimplemented function. Compression support is
 * real future work once the kernel has more headroom.
 */

#ifndef MOTASIMOS_MPKG_H
#define MOTASIMOS_MPKG_H

#include <stdint.h>

#define MOS_MPKG_MAGIC            0x474B504Du
#define MOS_MPKG_VERSION          1u
#define MOS_MPKG_HEADER_SIZE      120u
#define MOS_MPKG_FILE_HEADER_SIZE 32u

#define MOS_MPKG_NAME_LENGTH      31u
#define MOS_MPKG_VER_LENGTH       7u
#define MOS_MPKG_DESC_LENGTH      63u
#define MOS_MPKG_FILENAME_LENGTH  19u

#define MOS_MPKG_FILETYPE_DATA    0u
#define MOS_MPKG_FILETYPE_APP     1u
#define MOS_MPKG_FILETYPE_CMD     2u

#define MOS_MPKG_MAX_FILES        8u
#define MOS_MPKG_MAX_FILE_DATA    (MOS_FS_MAX_FILE_BYTES - MOS_MPKG_FILE_HEADER_SIZE)

#endif /* MOTASIMOS_MPKG_H */

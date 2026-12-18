/* uw2_arch.h - reading UW2 archives (LS10 / LS11 / LW11) in C11.
 *
 * The format was taken from the reference SomeFormats2/.../resource_tools/archives.py and verified
 * on the uw2_orig archives (14 .LZW files, 675 records) — see
 * notes/findings/resource-formats.md.
 * Layout: "LS10"/"LS11"/"LW11", literal dictionary of 256 bytes at offset 16,
 * catalog at 272: 12-byte rows (indexed) or 32-byte rows (named LW11),
 * big-endian fields: compressed size, unpacked size, offset;
 * record data - a Wyle-LZSS stream. Check against the reference - tools/archcheck.py.
 */
#ifndef UW2_ARCH_H
#define UW2_ARCH_H

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"

typedef struct {
    int index;
    char name[17];      /* LW11 only, otherwise empty */
    uint32_t packed;
    uint32_t unpacked;
    uint32_t offset;
} uw2_arch_entry;

typedef struct {
    uint8_t dictionary[256];
    int named;
    uw2_arch_entry *entries;
    size_t count;
} uw2_archive;

int uw2_archive_open(const uint8_t *data, size_t size, uw2_archive *out, uw2_err *err);
void uw2_archive_free(uw2_archive *archive);
int uw2_archive_extract(const uint8_t *data, size_t size, const uw2_archive *archive,
                        int index, uw2_buf *out, uw2_err *err);

/* Wyle-LZSS stream: zero_history - LW11 mode. */
int uw2_decode_wyle(const uint8_t *source, size_t source_size,
                    const uint8_t dictionary[256], uint32_t output_size,
                    int zero_history, uw2_buf *out, uw2_err *err);

#endif /* UW2_ARCH_H */

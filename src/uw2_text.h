/* uw2_text.h - UW2 text banks in C11 (MENU/MESSAGE/MESSAGE2/SNR*.MES).
 *
 * The format was taken from the reference SomeFormats2/.../resource_tools/text_banks.py and verified
 * on uw2_orig/ (10 of 10 files, 5,995 records):
 *   * big-endian table of offsets of width 2 (MENU/MESSAGE) or 4 (SNR*.MES),
 *     its first value = the table length, offsets strictly increase;
 *   * menu record: declared-width byte, line-count byte, NUL strings;
 *   * message/scenario record: one NUL string;
 *   * after the strings - only zeros (padding).
 * Comparison of the port against the reference - tools/textcheck.py.
 */
#ifndef UW2_TEXT_H
#define UW2_TEXT_H

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"

typedef enum {
    UW2_TEXT_MENU = 0,
    UW2_TEXT_MESSAGE = 1,
    UW2_TEXT_SCENARIO = 2
} uw2_text_kind;

typedef struct {
    uint32_t off;       /* offset of the string in bank.data */
    uint32_t len;       /* length without NUL */
} uw2_text_str;

typedef struct {
    int index;
    uint32_t offset;    /* offset of the record block in the file */
    uint32_t size;      /* block length */
    uint32_t first;     /* first index in strs */
    uint32_t count;     /* number of strings */
} uw2_text_record;

typedef struct {
    uw2_buf data;               /* copy of the file: strings point here */
    uw2_text_record *recs;
    size_t rec_count;
    uw2_text_str *strs;
    size_t str_count;
} uw2_text_bank;

void uw2_text_free(uw2_text_bank *bank);
int uw2_text_read(const uint8_t *data, size_t size, int width, uw2_text_kind kind,
                  uw2_text_bank *out, uw2_err *err);

/* Round-trip check: parse, rebuild, compare with the source. */
int uw2_text_rebuild_matches(const uint8_t *data, size_t size, int width,
                             uw2_text_kind kind, uw2_err *err);

const char *uw2_text_kind_name(uw2_text_kind kind);
int uw2_text_parse_kind(const char *name, uw2_text_kind *out);

/* Record string by index within the record (NULL if out of range). */
const char *uw2_text_at(const uw2_text_bank *bank, size_t record, size_t which);

/* Escape a string into a buffer (for line-by-line dumps). */
int uw2_text_escape(const char *text, size_t len, uw2_buf *out);

#endif /* UW2_TEXT_H */

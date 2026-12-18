/* uw2_text.c - parsing UW2 text banks in C11.
 * Ported from the reference implementation resource_tools/text_banks.py.
 */
#include "uw2_text.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t be(const uint8_t *p, int width) {
    uint32_t value = 0;
    for (int i = 0; i < width; ++i) value = (value << 8) | p[i];
    return value;
}

const char *uw2_text_kind_name(uw2_text_kind kind) {
    switch (kind) {
        case UW2_TEXT_MENU: return "menu";
        case UW2_TEXT_MESSAGE: return "message";
        case UW2_TEXT_SCENARIO: return "scenario";
    }
    return "?";
}

int uw2_text_parse_kind(const char *name, uw2_text_kind *out) {
    if (strcmp(name, "menu") == 0) { *out = UW2_TEXT_MENU; return 1; }
    if (strcmp(name, "message") == 0) { *out = UW2_TEXT_MESSAGE; return 1; }
    if (strcmp(name, "scenario") == 0) { *out = UW2_TEXT_SCENARIO; return 1; }
    return 0;
}

void uw2_text_free(uw2_text_bank *bank) {
    if (!bank) return;
    uw2_buf_free(&bank->data);
    free(bank->recs);
    free(bank->strs);
    bank->recs = NULL;
    bank->strs = NULL;
    bank->rec_count = 0;
    bank->str_count = 0;
}

const char *uw2_text_at(const uw2_text_bank *bank, size_t record, size_t which) {
    if (!bank || record >= bank->rec_count) return NULL;
    const uw2_text_record *rec = &bank->recs[record];
    if (which >= rec->count) return NULL;
    const uw2_text_str *str = &bank->strs[rec->first + which];
    return (const char *)bank->data.data + str->off;
}

int uw2_text_read(const uint8_t *data, size_t size, int width, uw2_text_kind kind,
                  uw2_text_bank *out, uw2_err *err) {
    memset(out, 0, sizeof *out);
    if (width != 2 && width != 4) {
        uw2_err_set(err, "offset table width must be 2 or 4");
        return 0;
    }
    if (size < (size_t)width) {
        uw2_err_set(err, "truncated offset table");
        return 0;
    }
    const uint32_t table = be(data, width);
    if (table < (uint32_t)width || table > size || table % (uint32_t)width) {
        uw2_err_set(err, "invalid offset table size");
        return 0;
    }
    const size_t n = table / (uint32_t)width;
    uint32_t *offsets = (uint32_t *)calloc(n, sizeof *offsets);
    if (!offsets) {
        uw2_err_set(err, "not enough memory for the table");
        return 0;
    }
    for (size_t i = 0; i < n; ++i) offsets[i] = be(data + i * (size_t)width, width);

    int ok = 1;
    for (size_t i = 1; ok && i < n; ++i) {
        if (offsets[i] <= offsets[i - 1]) {
            uw2_err_set(err, "offsets must strictly increase");
            ok = 0;
        }
    }
    for (size_t i = 0; ok && i < n; ++i) {
        if (offsets[i] < table || offsets[i] >= size) {
            uw2_err_set(err, "offset out of data");
            ok = 0;
        }
    }
    if (!ok) {
        free(offsets);
        return 0;
    }

    /* First count the total number of lines, then fill them in. */
    size_t total_strings = 0;
    for (size_t i = 0; i < n; ++i) {
        const uint32_t start = offsets[i];
        const uint32_t end = (i + 1 < n) ? offsets[i + 1] : (uint32_t)size;
        size_t count = 1;
        if (kind == UW2_TEXT_MENU) {
            if (end - start < 2) {
                uw2_err_set(err, "truncated menu record header");
                free(offsets);
                return 0;
            }
            count = data[start + 1];
        }
        total_strings += count;
    }

    out->recs = (uw2_text_record *)calloc(n, sizeof *out->recs);
    out->strs = (uw2_text_str *)calloc(total_strings ? total_strings : 1, sizeof *out->strs);
    if (!out->recs || !out->strs) {
        uw2_err_set(err, "not enough memory for records");
        free(offsets);
        uw2_text_free(out);
        return 0;
    }
    if (!uw2_buf_push(&out->data, data, size)) {
        uw2_err_set(err, "not enough memory for data");
        free(offsets);
        uw2_text_free(out);
        return 0;
    }

    size_t str_index = 0;
    for (size_t i = 0; i < n; ++i) {
        const uint32_t start = offsets[i];
        const uint32_t end = (i + 1 < n) ? offsets[i + 1] : (uint32_t)size;
        uw2_text_record *rec = &out->recs[i];
        rec->index = (int)i;
        rec->offset = start;
        rec->size = end - start;
        rec->first = (uint32_t)str_index;

        size_t position = 0;
        size_t count = 1;
        if (kind == UW2_TEXT_MENU) {
            count = data[start + 1];
            position = 2;
        }
        for (size_t k = 0; k < count; ++k) {
            size_t terminator = position;
            while (start + terminator < end && data[start + terminator] != 0) ++terminator;
            if (start + terminator >= end) {
                uw2_err_set(err, "no NUL string terminator");
                free(offsets);
                uw2_text_free(out);
                return 0;
            }
            out->strs[str_index].off = start + (uint32_t)position;
            out->strs[str_index].len = (uint32_t)(terminator - position);
            ++str_index;
            position = terminator + 1;
        }
        rec->count = (uint32_t)count;
        for (size_t p = position; start + p < end; ++p) {
            if (data[start + p] != 0) {
                uw2_err_set(err, "nonzero bytes after strings");
                free(offsets);
                uw2_text_free(out);
                return 0;
            }
        }
    }
    out->rec_count = n;
    out->str_count = str_index;
    free(offsets);
    return 1;
}

int uw2_text_rebuild_matches(const uint8_t *data, size_t size, int width,
                             uw2_text_kind kind, uw2_err *err) {
    uw2_text_bank bank;
    if (!uw2_text_read(data, size, width, kind, &bank, err)) return 0;

    uw2_buf out = {0};
    const uint32_t table_size = (uint32_t)bank.rec_count * (uint32_t)width;
    uw2_buf payload = {0};
    int ok = uw2_buf_reserve(&out, size + 16) != 0;
    for (size_t i = 0; ok && i < bank.rec_count; ++i) {
        const uw2_text_record *rec = &bank.recs[i];
        const uint32_t offset = table_size + (uint32_t)payload.size;
        for (int b = width - 1; ok && b >= 0; --b) {
            ok = uw2_buf_push_byte(&out, (uint8_t)((offset >> (b * 8)) & 0xFF)) != 0;
        }
        if (!ok) break;
        size_t written = 0;
        if (kind == UW2_TEXT_MENU) {
            ok = uw2_buf_push_byte(&payload, data[rec->offset]) != 0;
            ok = ok && uw2_buf_push_byte(&payload, (uint8_t)rec->count) != 0;
            written = 2;
        }
        for (uint32_t k = 0; ok && k < rec->count; ++k) {
            const uw2_text_str *str = &bank.strs[rec->first + k];
            ok = uw2_buf_push(&payload, bank.data.data + str->off, str->len) != 0;
            ok = ok && uw2_buf_push_byte(&payload, 0) != 0;
            written += str->len + 1;
        }
        if (!ok) break;
        if (written > rec->size) {
            uw2_err_set(err, "record does not fit in the source block");
            ok = 0;
            break;
        }
        for (size_t p = written; ok && p < rec->size; ++p) {
            ok = uw2_buf_push_byte(&payload, 0) != 0;
        }
    }
    if (ok) ok = uw2_buf_push(&out, payload.data, payload.size) != 0;
    if (ok && (out.size != size || memcmp(out.data, data, size) != 0)) {
        uw2_err_set(err, "bank does not round-trip unchanged");
        ok = 0;
    }
    uw2_buf_free(&payload);
    uw2_buf_free(&out);
    uw2_text_free(&bank);
    return ok;
}

int uw2_text_escape(const char *text, size_t len, uw2_buf *out) {
    char buf[8];
    for (size_t i = 0; i < len; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '\\': if (!uw2_buf_push(out, "\\\\", 2)) return 0; break;
            case '\n': if (!uw2_buf_push(out, "\\n", 2)) return 0; break;
            case '\r': if (!uw2_buf_push(out, "\\r", 2)) return 0; break;
            case '\t': if (!uw2_buf_push(out, "\\t", 2)) return 0; break;
            default:
                if (c < 0x20 || c >= 0x7F) {
                    snprintf(buf, sizeof buf, "\\x%02X", c);
                    if (!uw2_buf_push(out, buf, strlen(buf))) return 0;
                } else if (!uw2_buf_push_byte(out, c)) {
                    return 0;
                }
        }
    }
    return 1;
}

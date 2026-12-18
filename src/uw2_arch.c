/* uw2_arch.c - UW2 archives and the Wyle-LZSS stream in C11.
 * Ported from the reference implementation resource_tools/archives.py.
 */
#include "uw2_arch.h"

#include <stdlib.h>
#include <string.h>

#define UW2_WINDOW_SIZE 8191u
#define UW2_MAX_ENTRY_BYTES (16u << 20)
#define UW2_DICT_OFFSET 16u
#define UW2_DIR_OFFSET 272u

static uint32_t be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

/* Wyle bit reader: unary prefix up to a zero bit, then the suffix. */
typedef struct {
    const uint8_t *data;
    size_t size;
    size_t pos;
} wyle_bits;

static int wyle_bit(wyle_bits *b, unsigned *value, uw2_err *err) {
    if (b->pos >= b->size * 8) {
        uw2_err_set(err, "truncated Wyle stream");
        return 0;
    }
    *value = (unsigned)((b->data[b->pos / 8] >> (7 - b->pos % 8)) & 1u);
    ++b->pos;
    return 1;
}

static int wyle_code(wyle_bits *b, uint32_t *value, uw2_err *err) {
    uint32_t prefix = 0;
    uint32_t count = 0;
    for (;;) {
        unsigned v = 0;
        if (!wyle_bit(b, &v, err)) return 0;
        prefix = (prefix << 1) | v;
        ++count;
        if (count > 16) {
            uw2_err_set(err, "Wyle code too long");
            return 0;
        }
        if (!v) break;
    }
    uint32_t suffix = 0;
    for (uint32_t i = 0; i < count; ++i) {
        unsigned v = 0;
        if (!wyle_bit(b, &v, err)) return 0;
        suffix = (suffix << 1) | v;
    }
    *value = prefix + suffix;
    return 1;
}

int uw2_decode_wyle(const uint8_t *source, size_t source_size,
                    const uint8_t dictionary[256], uint32_t output_size,
                    int zero_history, uw2_buf *out, uw2_err *err) {
    unsigned char seen[256];
    memset(seen, 0, sizeof seen);
    for (int i = 0; i < 256; ++i) {
        if (seen[dictionary[i]]) {
            uw2_err_set(err, "literal dictionary contains duplicates");
            return 0;
        }
        seen[dictionary[i]] = 1;
    }
    if (output_size == 0 || output_size > UW2_MAX_ENTRY_BYTES) {
        uw2_err_set(err, "invalid unpacked size");
        return 0;
    }
    if (!uw2_buf_reserve(out, output_size)) {
        uw2_err_set(err, "out of memory for record");
        return 0;
    }

    wyle_bits bits;
    bits.data = source;
    bits.size = source_size;
    bits.pos = 0;

    out->size = 0;
    while (out->size < output_size) {
        uint32_t value = 0;
        if (!wyle_code(&bits, &value, err)) return 0;
        if (value < 256) {
            out->data[out->size++] = dictionary[value];
            continue;
        }
        uint32_t distance = value - 256;
        uint32_t length_code = 0;
        if (!wyle_code(&bits, &length_code, err)) return 0;
        const uint32_t length = length_code + 3;
        if (zero_history && distance == 0) distance = UW2_WINDOW_SIZE + 1;
        uint32_t limit = UW2_WINDOW_SIZE;
        if (!zero_history && (uint32_t)out->size < limit) limit = (uint32_t)out->size;
        if (zero_history) limit = UW2_WINDOW_SIZE + 1;
        if (distance == 0 || distance > limit || out->size + length > output_size) {
            uw2_err_set(err, "invalid Wyle reference");
            return 0;
        }
        for (uint32_t i = 0; i < length; ++i) {
            const uint8_t byte = (distance <= out->size) ? out->data[out->size - distance] : 0;
            out->data[out->size++] = byte;
        }
    }
    return 1;
}

void uw2_archive_free(uw2_archive *archive) {
    if (!archive) return;
    free(archive->entries);
    archive->entries = NULL;
    archive->count = 0;
}

int uw2_archive_open(const uint8_t *data, size_t size, uw2_archive *out, uw2_err *err) {
    memset(out, 0, sizeof *out);
    if (size < UW2_DIR_OFFSET) {
        uw2_err_set(err, "file is shorter than archive header");
        return 0;
    }
    const int ls10 = memcmp(data, "LS10", 4) == 0;
    const int ls11 = memcmp(data, "LS11", 4) == 0;
    const int lw11 = memcmp(data, "LW11", 4) == 0;
    if (!ls10 && !ls11 && !lw11) {
        uw2_err_set(err, "expected LS10, LS11 or LW11 archive");
        return 0;
    }
    out->named = lw11;
    memcpy(out->dictionary, data + UW2_DICT_OFFSET, 256);

    unsigned char seen[256];
    memset(seen, 0, sizeof seen);
    for (int i = 0; i < 256; ++i) {
        if (seen[out->dictionary[i]]) {
            uw2_err_set(err, "invalid literal dictionary");
            return 0;
        }
        seen[out->dictionary[i]] = 1;
    }

    const size_t row_size = out->named ? 32u : 12u;
    size_t position = UW2_DIR_OFFSET;
    size_t capacity = 16;
    out->entries = (uw2_arch_entry *)calloc(capacity, sizeof *out->entries);
    if (!out->entries) {
        uw2_err_set(err, "out of memory for directory");
        return 0;
    }
    size_t directory_end = 0;
    for (;;) {
        if (position + 4 > size) {
            uw2_err_set(err, "missing directory terminator");
            uw2_archive_free(out);
            return 0;
        }
        if (data[position] == 0 && data[position + 1] == 0 && data[position + 2] == 0
            && data[position + 3] == 0) {
            directory_end = position + 4;
            break;
        }
        if (position + row_size > size) {
            uw2_err_set(err, "directory truncated");
            uw2_archive_free(out);
            return 0;
        }
        if (out->count == capacity) {
            capacity *= 2;
            uw2_arch_entry *grown = (uw2_arch_entry *)realloc(out->entries,
                                                              capacity * sizeof *grown);
            if (!grown) {
                uw2_err_set(err, "out of memory for directory");
                uw2_archive_free(out);
                return 0;
            }
            out->entries = grown;
        }
        uw2_arch_entry *entry = &out->entries[out->count];
        memset(entry, 0, sizeof *entry);
        const size_t field = position + (out->named ? 16u : 0u);
        entry->index = (int)out->count;
        entry->packed = be32(data + field);
        entry->unpacked = be32(data + field + 4);
        entry->offset = be32(data + field + 8);
        const uint32_t limit = out->named ? UW2_MAX_ENTRY_BYTES : 65535u;
        if (entry->packed == 0 || entry->unpacked == 0 || entry->unpacked > limit
            || (uint64_t)entry->offset + entry->packed > size) {
            uw2_err_set(err, "record extends beyond archive bounds");
            uw2_archive_free(out);
            return 0;
        }
        if (out->named) {
            size_t n = 0;
            while (n < 16 && data[position + n] && n + 1 < sizeof entry->name) {
                entry->name[n] = (char)data[position + n];
                ++n;
            }
            entry->name[n] = 0;
        }
        ++out->count;
        position += row_size;
    }
    if (out->count == 0) {
        uw2_err_set(err, "archive has no records");
        uw2_archive_free(out);
        return 0;
    }
    uint64_t previous_end = directory_end;
    for (size_t i = 0; i < out->count; ++i) {
        const uw2_arch_entry *entry = &out->entries[i];
        if (entry->offset < previous_end) {
            uw2_err_set(err, "records overlap or are out of order");
            uw2_archive_free(out);
            return 0;
        }
        previous_end = (uint64_t)entry->offset + entry->packed;
    }
    return 1;
}

int uw2_archive_extract(const uint8_t *data, size_t size, const uw2_archive *archive,
                        int index, uw2_buf *out, uw2_err *err) {
    (void)size;   /* bounds already checked when opening the archive */
    if (index < 0 || (size_t)index >= archive->count) {
        uw2_err_set(err, "record index out of range");
        return 0;
    }
    const uw2_arch_entry *entry = &archive->entries[index];
    if (archive->named && entry->packed == entry->unpacked) {
        out->data = NULL;
        out->size = 0;
        out->cap = 0;
        if (!uw2_buf_push(out, data + entry->offset, entry->packed)) {
            uw2_err_set(err, "out of memory for record");
            return 0;
        }
        return 1;
    }
    return uw2_decode_wyle(data + entry->offset, entry->packed, archive->dictionary,
                           entry->unpacked, archive->named, out, err);
}

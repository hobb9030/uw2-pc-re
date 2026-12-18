/* uw2_img.c - UW2 frame decoder in C11 (four-plane, scanline-compressed).
 * Ported from the reference implementation resource_tools/images.py.
 */
#include "uw2_img.h"

#include <stdlib.h>
#include <string.h>

static uint32_t be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

static uint16_t le16(const uint8_t *p) {
    return (uint16_t)(p[0] | (p[1] << 8));
}

void uw2_frame_free(uw2_frame *frame) {
    if (!frame) return;
    free(frame->pixels);
    frame->pixels = NULL;
    frame->width = 0;
    frame->height = 0;
}

int uw2_image_slices(const uint8_t *data, size_t size, uw2_slice **out, size_t *count,
                     uw2_err *err) {
    *out = NULL;
    *count = 0;
    if (size < 4) {
        uw2_err_set(err, "truncated image directory");
        return 0;
    }
    const uint32_t table = be32(data);
    const uint32_t limit = (uint32_t)(size < 4096 ? size : 4096);
    if (table % 4 != 0 || table < 4 || table > limit) {
        uw2_err_set(err, "invalid image directory");
        return 0;
    }
    const size_t n = table / 4;
    uint32_t *offsets = (uint32_t *)calloc(n, sizeof *offsets);
    uw2_slice *slices = (uw2_slice *)calloc(n, sizeof *slices);
    if (!offsets || !slices) {
        free(offsets);
        free(slices);
        uw2_err_set(err, "out of memory for frame directory");
        return 0;
    }
    for (size_t i = 0; i < n; ++i) offsets[i] = be32(data + i * 4);

    int ok = 1;
    if (offsets[0] != table) {
        uw2_err_set(err, "first offset does not equal directory length");
        ok = 0;
    }
    for (size_t i = 1; ok && i < n; ++i) {
        if (offsets[i] <= offsets[i - 1]) {
            uw2_err_set(err, "frame offsets are not increasing");
            ok = 0;
        }
    }
    if (ok && offsets[n - 1] >= size) {
        uw2_err_set(err, "frame outside file bounds");
        ok = 0;
    }
    if (ok) {
        for (size_t i = 0; i < n; ++i) {
            slices[i].begin = offsets[i];
            slices[i].end = (i + 1 < n) ? offsets[i + 1] : (uint32_t)size;
        }
        *out = slices;
        *count = n;
        slices = NULL;
    }
    free(offsets);
    free(slices);
    return ok;
}

int uw2_decode_frame(const uint8_t *data, size_t size, uw2_frame *out, uw2_err *err) {
    memset(out, 0, sizeof *out);
    if (size < 20) {
        uw2_err_set(err, "frame shorter than header");
        return 0;
    }
    const int width = le16(data) & 0x7FFF;
    const int height = le16(data + 2);
    if (width <= 0 || width > 640 || height <= 0 || height > 400) {
        uw2_err_set(err, "invalid frame dimensions");
        return 0;
    }
    uint16_t dictionary[8];
    for (int i = 0; i < 8; ++i) dictionary[i] = le16(data + 4 + i * 2);

    const size_t stride = (size_t)((width + 3) / 4);
    const size_t groups_total = stride * (size_t)height;
    uint16_t *groups = (uint16_t *)calloc(groups_total, sizeof *groups);
    uint8_t *pixels = (uint8_t *)calloc((size_t)width * (size_t)height, 1);
    if (!groups || !pixels) {
        free(groups);
        free(pixels);
        uw2_err_set(err, "not enough memory for frame");
        return 0;
    }

    size_t pos = 20;
    size_t used = 0;           /* how many groups have been parsed already */
    int ok = 1;
    for (int y = 0; ok && y < height; ++y) {
        size_t x = 0;
        while (x < stride) {
            if (pos >= size) {
                uw2_err_set(err, "truncated graphics command");
                ok = 0;
                break;
            }
            const uint8_t op = data[pos++];
            if (op & 0x80) {
                size_t count = (size_t)(op & 15) + 1;
                size_t distance = (size_t)((op >> 4) & 3) + 1;
                if (op & 0x40) distance *= stride;
                if (x + count > stride || used < distance) {
                    uw2_err_set(err, "invalid graphics reference");
                    ok = 0;
                    break;
                }
                for (size_t i = 0; i < count; ++i) {
                    groups[used] = groups[used - distance];
                    ++used;
                }
                x += count;
                continue;
            }
            const size_t count = (size_t)(op & 7) + 1;
            const uint8_t kind = op & 0x78;
            uint16_t value = 0;
            if (kind == 0) {
                value = 0;
            } else if (kind & 0x40) {
                value = dictionary[(kind >> 3) & 7];
            } else if (kind == 0x38) {
                if (pos + 2 > size) {
                    uw2_err_set(err, "truncated graphics literal");
                    ok = 0;
                    break;
                }
                value = (uint16_t)((data[pos] << 8) | data[pos + 1]);
                pos += 2;
            } else {
                if (pos >= size) {
                    uw2_err_set(err, "truncated graphics literal");
                    ok = 0;
                    break;
                }
                const uint8_t v = data[pos++];
                switch (kind) {
                    case 8:  value = v; break;
                    case 16: value = (uint16_t)((v & 15) | ((v & 240) << 4)); break;
                    case 24: value = (uint16_t)((v & 15) | ((v & 240) << 8)); break;
                    case 32: value = (uint16_t)(v << 4); break;
                    case 40: value = (uint16_t)(((v & 15) << 4) | ((v & 240) << 8)); break;
                    case 48: value = (uint16_t)(v << 8); break;
                    default:
                        uw2_err_set(err, "unknown graphics literal type");
                        ok = 0;
                        break;
                }
                if (!ok) break;
            }
            if (x + count > stride) {
                uw2_err_set(err, "command extends past row");
                ok = 0;
                break;
            }
            for (size_t i = 0; i < count; ++i) groups[used++] = value;
            x += count;
        }
    }
    if (ok && pos != size) {
        uw2_err_set(err, "extra bytes after frame commands");
        ok = 0;
    }
    if (ok && used != groups_total) {
        uw2_err_set(err, "group count mismatch");
        ok = 0;
    }
    if (ok) {
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                const uint16_t group = groups[(size_t)y * stride + (size_t)(x / 4)];
                uint8_t value = 0;
                for (int plane = 0; plane < 4; ++plane) {
                    const int shift = plane * 4 + 3 - (x % 4);
                    value = (uint8_t)(value | (((group >> shift) & 1u) << plane));
                }
                pixels[(size_t)y * (size_t)width + (size_t)x] = value;
            }
        }
        out->width = width;
        out->height = height;
        out->pixels = pixels;
        pixels = NULL;
    }
    free(groups);
    free(pixels);
    return ok;
}

int uw2_export_frame(const uint8_t *data, size_t size, int index, uw2_frame *out,
                     uw2_err *err) {
    uw2_slice *slices = NULL;
    size_t count = 0;
    if (!uw2_image_slices(data, size, &slices, &count, err)) return 0;
    if (index < 0 || (size_t)index >= count) {
        uw2_err_set(err, "frame index out of range");
        free(slices);
        return 0;
    }
    const uw2_slice slice = slices[index];
    free(slices);
    return uw2_decode_frame(data + slice.begin, slice.end - slice.begin, out, err);
}

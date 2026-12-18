/* uw2_kao.c - parsing KAO.LZW records (portraits). See uw2_kao.h. */

#include "uw2_kao.h"

#include <string.h>

/* ------------------------------------------------------------------ */
/* Assembly from tail parts (see uw2_kao.h).                            */
/* ------------------------------------------------------------------ */
static const struct {
    unsigned dest;
    unsigned size;
    unsigned shift;
    unsigned mask;      /* 7 or 3 — how many variants in the zone */
} KAO_PARTS[5] = {
    {0,    792,  0, 7},
    {792,  1128, 3, 7},
    {504,  432,  8, 7},
    {696,  576,  6, 3},
    {1080, 456, 11, 7},
};

void uw2_kao_compose(const uint8_t *nation_block, unsigned field,
                     uint8_t out[UW2_KAO_WIDE_BYTES])
{
    unsigned pos = 0;

    if (nation_block == NULL || out == NULL) {
        return;
    }
    memset(out, 0, UW2_KAO_WIDE_BYTES);
    for (int k = 0; k < 5; ++k) {
        const unsigned idx = (field >> KAO_PARTS[k].shift) & KAO_PARTS[k].mask;
        const unsigned src = pos + idx * KAO_PARTS[k].size;
        const unsigned dest = KAO_PARTS[k].dest;

        for (unsigned i = 0; i < KAO_PARTS[k].size; ++i) {
            const unsigned d = dest + i;
            if (d >= UW2_KAO_WIDE_BYTES) {
                break;
            }
            /* the first two parts are read "as is", the remaining three — OR
             * (procedure 0x782B vs 0x789A, see kao-format.md §6.3) */
            if (k < 2) {
                out[d] = nation_block[src + i];
            } else {
                out[d] = (uint8_t)(out[d] | nation_block[src + i]);
            }
        }
        pos += (KAO_PARTS[k].mask == 7u) ? (8u * KAO_PARTS[k].size)
                                         : (4u * KAO_PARTS[k].size);
    }
}

int uw2_kao_geometry(size_t bytes, int *w, int *h)
{
    if (bytes == UW2_KAO_WIDE_BYTES) {
        if (w != NULL) {
            *w = UW2_KAO_WIDE_W;
        }
        if (h != NULL) {
            *h = UW2_KAO_WIDE_H;
        }
        return 1;
    }
    if (bytes == UW2_KAO_SMALL_BYTES) {
        if (w != NULL) {
            *w = UW2_KAO_SMALL_W;
        }
        if (h != NULL) {
            *h = UW2_KAO_SMALL_H;
        }
        return 1;
    }
    return 0;
}

int uw2_kao_decode(const uint8_t *record, size_t bytes, uint8_t *out,
                   int *out_w, int *out_h, uw2_err *err)
{
    int w = 0;
    int h = 0;
    size_t pos = 0;

    if (record == NULL || out == NULL) {
        uw2_err_set(err, "kao: empty arguments");
        return 0;
    }
    if (!uw2_kao_geometry(bytes, &w, &h)) {
        uw2_err_set(err, "kao: record size %lu B is neither 864 nor 1920",
                    (unsigned long)bytes);
        return 0;
    }
    /* Three planes are interleaved per byte: (P0,P1,P2) for each screen byte
     * (8 pixels). This is how the game outputs it: see the uw2_kao.h header. */
    for (int y = 0; y < h; ++y) {
        uint8_t *row = out + (size_t)y * (size_t)w;
        for (int xb = 0; xb < w / 8; ++xb) {
            const uint8_t p0 = record[pos + 0];
            const uint8_t p1 = record[pos + 1];
            const uint8_t p2 = record[pos + 2];
            pos += 3;
            for (int bit = 0; bit < 8; ++bit) {
                const uint8_t mask = (uint8_t)(0x80u >> bit);
                uint8_t v = 0;
                if ((p0 & mask) != 0) {
                    v = (uint8_t)(v | 1u);
                }
                if ((p1 & mask) != 0) {
                    v = (uint8_t)(v | 2u);
                }
                if ((p2 & mask) != 0) {
                    v = (uint8_t)(v | 4u);
                }
                row[xb * 8 + bit] = v;
            }
        }
    }
    if (pos != bytes) {
        uw2_err_set(err, "kao: parsed %lu B of %lu — layout does not match",
                    (unsigned long)pos, (unsigned long)bytes);
        return 0;
    }
    if (out_w != NULL) {
        *out_w = w;
    }
    if (out_h != NULL) {
        *out_h = h;
    }
    return 1;
}

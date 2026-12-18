/* uw2_char.c - CHAR.LZW sprites: layout from data and code.
 *
 * See the `uw2_char.h` header and the `notes/findings/char-sprites.md` report.
 */
#include "uw2_char.h"

#include <string.h>

int uw2_char_load(const uint8_t *record, size_t size, uw2_char *out, uw2_err *err)
{
    if (record == NULL || out == NULL || size == 0u) {
        uw2_err_set(err, "CHAR: empty record");
        return 0;
    }
    if ((size % UW2_CHAR_FRAME) != 0u) {
        uw2_err_set(err, "CHAR: %zu bytes is not a multiple of frame %u", size, UW2_CHAR_FRAME);
        return 0;
    }
    out->data = record;
    out->size = size;
    out->frames = (unsigned)(size / UW2_CHAR_FRAME);
    return 1;
}

/* `0x5E1D`: sprite = direction (`mul 0x500`), phase is `DS:0x8EEA`
 * (`xor word [0x8EEA],0x280`), i.e. frame = direction*2 + phase. */
unsigned uw2_char_hero_frame(unsigned facing, unsigned phase)
{
    return (facing % UW2_CHAR_HERO_DIRS) * UW2_CHAR_HERO_PHASES +
           (phase % UW2_CHAR_HERO_PHASES);
}

unsigned long uw2_char_frame_offset(unsigned frame)
{
    const unsigned dir = frame / UW2_CHAR_HERO_PHASES;
    const unsigned phase = frame % UW2_CHAR_HERO_PHASES;

    /* exactly `0x5E1D`: `mov cx,0x500; mul cx` + `add bx,[0x8EEA]` */
    return (unsigned long)dir * UW2_CHAR_SPRITE +
           (unsigned long)phase * UW2_CHAR_FRAME;
}

/* Build 16x16 block q of the frame into a 128 B buffer: tile copy (`0x173C`) and
 * masked overlay (`0x1795`): dest = (dest & mask) | image,
 * mask word k is applied to words k, k+16, k+32, k+48 — in the game the mask pointer
 * (`si+0x80`) is reset for each plane (`0x1880/0x1952/0x1A24`),
 * so the mask is 16 words (32 B), not 128 B; `work/mask1795.py`. */
static void block_build(const uw2_char *chr, unsigned frame, unsigned q,
                        const uint8_t *tile, uint8_t out[UW2_CHAR_IMAGE])
{
    const uint8_t *base = chr->data + (size_t)uw2_char_frame_offset(frame) +
                          (size_t)q * UW2_CHAR_BLOCK;
    const uint8_t *mask = base + UW2_CHAR_MASK_OFF;

    if (tile != NULL) {
        memcpy(out, tile, UW2_CHAR_IMAGE);
    } else {
        memset(out, 0, UW2_CHAR_IMAGE);
    }
    for (unsigned k = 0; k < UW2_CHAR_IMAGE / 2u; k++) {
        const unsigned word = k % (UW2_CHAR_MASK_BYTES / 2u);
        const unsigned img = (unsigned)base[2u * k] |
                             ((unsigned)base[2u * k + 1u] << 8);
        const unsigned msk = (unsigned)mask[2u * word] |
                             ((unsigned)mask[2u * word + 1u] << 8);
        unsigned dst = (unsigned)out[2u * k] | ((unsigned)out[2u * k + 1u] << 8);

        dst = (dst & msk) | img;
        out[2u * k] = (uint8_t)(dst & 0xFFu);
        out[2u * k + 1u] = (uint8_t)(dst >> 8);
    }
}

unsigned uw2_char_pixel(const uw2_char *chr, unsigned frame, int x, int y,
                        const uint8_t *tile)
{
    uint8_t block[UW2_CHAR_IMAGE];
    unsigned q;
    int cx;
    int cy;
    unsigned v = 0;

    if (chr == NULL || chr->data == NULL || x < 0 || y < 0 ||
        x >= UW2_CHAR_SIZE || y >= UW2_CHAR_SIZE || frame >= chr->frames) {
        return 0;
    }
    q = ((x >= 16) ? 1u : 0u) + ((y >= 16) ? 2u : 0u);
    cx = x % 16;
    cy = y % 16;
    block_build(chr, frame, q, tile, block);
    /* `0x2111`: `bl = 0`, then `inc bl` and `call 0x81E` — plane p goes to
 * VRAM plane p, i.e. bit p of the color number (as with tiles,
 * `uw2_portmap_tile_pixel`). Previously it was assembled the other way here (p=0 ->
 * most significant bit): both the sprite itself and the "transparent" pixels (taken from
 * the tile) came out in inverted colors. */
    for (unsigned p = 0; p < 4u; p++) {
        const uint8_t b = block[p * 32u + (unsigned)cy * 2u + ((unsigned)cx >> 3)];

        v |= (((unsigned)b >> (7 - (cx & 7))) & 1u) << p;
    }
    return v;
}

unsigned uw2_char_blit(const uw2_char *chr, unsigned frame, const uw2_portmap *pm,
                       unsigned left, unsigned top, unsigned view_x,
                       unsigned view_y, uint8_t *canvas, int cw, int ch)
{
    unsigned drawn = 0;

    if (chr == NULL || chr->data == NULL || pm == NULL || canvas == NULL ||
        frame >= chr->frames) {
        return 0;
    }
    for (unsigned q = 0; q < UW2_CHAR_BLOCKS; q++) {
        const unsigned map_col = left + view_x + ((q & 1u) ? 1u : 0u);
        const unsigned map_row = top + view_y + ((q >> 1) ? 1u : 0u);
        const uint8_t *tile = NULL;
        uint8_t block[UW2_CHAR_IMAGE];
        const int ox = (int)UW2_PM_VIEW_X + (int)view_x * 16 + ((q & 1u) ? 16 : 0);
        const int oy = (int)UW2_PM_VIEW_Y + (int)view_y * 16 + ((q >> 1) ? 16 : 0);

        if (map_col < UW2_PM_MAP_STRIDE && map_row < UW2_PM_MAP_STRIDE) {
            const unsigned idx =
                pm->map[map_row * UW2_PM_MAP_STRIDE + map_col];

            tile = pm->sheet + (size_t)idx * UW2_PM_TILE_BYTES;
        }
        block_build(chr, frame, q, tile, block);
        for (int cy = 0; cy < 16; cy++) {
            const int py = oy + cy;

            if (py < 0 || py >= ch) {
                continue;
            }
            for (int cx = 0; cx < 16; cx++) {
                const int px = ox + cx;
                unsigned v = 0;

                if (px < 0 || px >= cw) {
                    continue;
                }
                for (unsigned p = 0; p < 4u; p++) {
                    const uint8_t b =
                        block[p * 32u + (unsigned)cy * 2u + ((unsigned)cx >> 3)];

                    /* plane p -> bit p (`0x2111`: `inc bl; call 0x81E`),
                     * as with tiles; otherwise both the sprite colors and the
                     * "transparent" pixels restored from the tile are inverted */
                    v |= (((unsigned)b >> (7 - (cx & 7))) & 1u) << p;
                }
                canvas[(size_t)py * (size_t)cw + (size_t)px] = (uint8_t)v;
                ++drawn;
            }
        }
    }
    return drawn;
}

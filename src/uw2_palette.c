/* uw2_palette.c - UW2 palettes from the MAIN.EXE image: sea, interface, fade.
 *
 * The second half of the file (interface colors 0..7 and fade) is recovered from
 * disassembly of segment 0 - src/main/asm/seg0_mono.asm; addresses are given both in
 * image coordinates (0x97BC), in Ghidra coordinates (+0x10000), and as file
 * offsets (+0x5600). Quotes and checks - notes/findings/palette-fade.md.
 */
#include "uw2_palette.h"

#include <string.h>

static const char *kNames[UW2_PALETTE_COUNT] = {"night", "dawn", "day", "dusk", "fog"};

const char *uw2_palette_name(int which) {
    if (which < 0 || which >= UW2_PALETTE_COUNT) return "?";
    return kNames[which];
}

int uw2_palette_load(const uint8_t *image, size_t image_size, size_t image_offset,
                     uint8_t (*sets)[UW2_PALETTE_COUNT][UW2_PALETTE_BYTES], uw2_err *err) {
    const size_t need = (size_t)UW2_PALETTE_COUNT * UW2_PALETTE_BYTES;
    if (!image || image_offset > image_size || image_size - image_offset < need) {
        uw2_err_set(err, "palettes: at offset %#zx no %zu bytes", image_offset, need);
        return 0;
    }
    memcpy(sets, image + image_offset, need);
    /* all values must be 0..15: they are nibbles, otherwise the offset is wrong */
    for (int n = 0; n < UW2_PALETTE_COUNT; ++n) {
        for (int i = 0; i < UW2_PALETTE_BYTES; ++i) {
            if ((*sets)[n][i] > 15) {
                uw2_err_set(err, "palettes: value %u > 15 (palette %d, byte %d) — "
                                 "offset is wrong", (unsigned)(*sets)[n][i], n, i);
                return 0;
            }
        }
    }
    return 1;
}

void uw2_palette_to_rgb(const uint8_t (*sets)[UW2_PALETTE_COUNT][UW2_PALETTE_BYTES],
                        int which, uint8_t rgb[UW2_PALETTE_COLORS][3]) {
    if (which < 0 || which >= UW2_PALETTE_COUNT) which = 2;   /* Day by default */
    for (int i = 0; i < UW2_PALETTE_COLORS; ++i) {
        /* byte order in the record: blue, red, green (verified, see header) */
        const uint8_t b = (*sets)[which][i * 3 + 0];
        const uint8_t r = (*sets)[which][i * 3 + 1];
        const uint8_t g = (*sets)[which][i * 3 + 2];
        /* nibble -> DAC (0..60) -> 0..255 as in VGA */
        rgb[i][0] = (uint8_t)(r * 4 * 255 / 63);
        rgb[i][1] = (uint8_t)(g * 4 * 255 / 63);
        rgb[i][2] = (uint8_t)(b * 4 * 255 / 63);
    }
}

void uw2_palette_gray(uint8_t rgb[UW2_PALETTE_COLORS][3]) {
    for (int i = 0; i < UW2_PALETTE_COLORS; ++i) {
        const uint8_t level = (uint8_t)(i * 17);
        rgb[i][0] = level;
        rgb[i][1] = level;
        rgb[i][2] = level;
    }
}

/* ==================================================================== */
/* palette_set_color (SEG0 0x15DA): color word -> three DAC channels.        */
/*                                                                        */
/* The word is assembled by f_097D7 (image 0x9841):                                 */
/*   mov ah,[si+2] / shl -> hi = third byte of the triple                       */
/*   mov al,[si+1] / shl 4 -> high nibble of lo = second byte              */
/*   mov al,[si]           -> low nibble of lo = first byte              */
/* that is, the triple in the table = B, R, G (like the sea palettes):             */
/*   word = G<<8 | R<<4 | B                                              */
/*                                                                        */
/* palette_set_color splits the word like this:                              */
/*   mov ax,[bp+6] ; and ax,0Fh ; out 3C8h,al     ; color index (0..15)  */
/*   mov ax,[bp+8] ; mov bl,al                    ; color word           */
/*   and al,0F0h ; shr al,1 ; shr al,1            ; R = (lo & 0xF0) >> 2  */
/*   mov al,ah ; and al,0Fh ; shl al,1 ; shl al,1 ; G = (hi & 0x0F) << 2  */
/*   mov al,bl ; and al,0Fh ; shl al,1 ; shl al,1 ; B = (lo & 0x0F) << 2  */
/* ==================================================================== */
uint16_t uw2_palette_color_word(const uint8_t bgr[3], int invert) {
    uint16_t b = bgr[0];   /* blue  */
    uint16_t r = bgr[1];   /* red   */
    uint16_t g = bgr[2];   /* green */
    if (invert) {
        /* DS:0xC770 != 0: sub ax,0Fh; neg ax for each channel */
        b = (uint16_t)(15u - b);
        r = (uint16_t)(15u - r);
        g = (uint16_t)(15u - g);
    }
    return (uint16_t)((g << 8) | (r << 4) | b);
}

void uw2_palette_word_to_dac(uint16_t word, uint8_t rgb[3]) {
    const uint8_t lo = (uint8_t)(word & 0x00FFu);
    const uint8_t hi = (uint8_t)((word >> 8) & 0x00FFu);
    rgb[0] = (uint8_t)((lo & 0xF0u) >> 2);   /* R */
    rgb[1] = (uint8_t)((hi & 0x0Fu) << 2);   /* G */
    rgb[2] = (uint8_t)((lo & 0x0Fu) << 2);   /* B */
}

void uw2_palette_dac_to_rgb(const uint8_t dac[3], uint8_t rgb[3]) {
    /* Same scaling as in uw2_palette_to_rgb: 6 bits (0..63) -> 0..255. */
    rgb[0] = (uint8_t)((unsigned)dac[0] * 255u / 63u);
    rgb[1] = (uint8_t)((unsigned)dac[1] * 255u / 63u);
    rgb[2] = (uint8_t)((unsigned)dac[2] * 255u / 63u);
}

void uw2_palette_write_dac(const uint8_t table[UW2_PALETTE_BYTES], int invert,
                           uint8_t dac[UW2_PALETTE_COLORS][3]) {
    for (int c = 0; c < UW2_PALETTE_COLORS; ++c) {
        const uint16_t word = uw2_palette_color_word(&table[c * 3], invert);
        uw2_palette_word_to_dac(word, dac[c]);
    }
}

/* ==================================================================== */
/* Fade: target DS:0x9052, display DS:0xC176.                            */
/* ==================================================================== */
void uw2_palette_fade_init(uw2_palette_fade *st, const uint8_t *target,
                           const uint8_t *shown) {
    if (!st) return;
    if (target) memcpy(st->target, target, sizeof st->target);
    else memset(st->target, 0, sizeof st->target);
    if (shown) memcpy(st->shown, shown, sizeof st->shown);
    else memset(st->shown, 0, sizeof st->shown);
    st->skip = 0;
    st->invert = 0;
}

/* f_097BC (image 0x97BC): push di/si; mov si,9052h; loop over 0x30 bytes from [di]. */
void uw2_palette_set_fade_target(uw2_palette_fade *st,
                                 const uint8_t table[UW2_PALETTE_BYTES]) {
    if (!st || !table) return;
    memcpy(st->target, table, sizeof st->target);
}

/* Common step: shift each display byte by 1 toward the target (f_097D7). */
static int fade_step_to(uw2_palette_fade *st, const uint8_t *target,
                        uint8_t dac[UW2_PALETTE_COLORS][3]) {
    int changed = 0;
    if (!st || !target) return 0;
    for (int i = 0; i < UW2_PALETTE_BYTES; ++i) {
        const uint8_t want = target[i];
        uint8_t have = st->shown[i];
        if (have == want) continue;
        changed = 1;
        /* cmp [si],al / jbe -> inc ; otherwise dec */
        have = (uint8_t)((have > want) ? (have - 1) : (have + 1));
        st->shown[i] = have;
    }
    if (!changed) return 0;
    /* or dx,dx / je -> if nothing changed, do not touch DAC */
    if (dac) uw2_palette_write_dac(st->shown, st->invert, dac);
    return 1;
}

int uw2_palette_fade_step(uw2_palette_fade *st,
                          uint8_t dac[UW2_PALETTE_COLORS][3]) {
    if (!st) return 0;
    return fade_step_to(st, st->target, dac);
}

static int fade_run_to(uw2_palette_fade *st, const uint8_t *target,
                       uint8_t dac[UW2_PALETTE_COLORS][3], unsigned max_steps) {
    int steps = 0;
    if (!st || !target) return 0;
    /* DS:0x5EC != 0 - the transition is not shown at all (f_0988D) */
    if (st->skip) return 0;
    if (max_steps == 0u || max_steps > UW2_PALETTE_FADE_MAX) {
        max_steps = UW2_PALETTE_FADE_MAX;
    }
    while (fade_step_to(st, target, dac)) {
        ++steps;
        if ((unsigned)steps >= max_steps) break;
    }
    return steps;
}

int uw2_palette_fade_run(uw2_palette_fade *st,
                         uint8_t dac[UW2_PALETTE_COLORS][3], unsigned max_steps) {
    if (!st) return 0;
    return fade_run_to(st, st->target, dac, max_steps);
}

/* f_098B1: buffer of 0x30 zeros on the stack (loc_04A0E = memset) and transition into it.
 * Target DS:0x9052 is NOT changed in this case. */
int uw2_palette_fade_to_black(uw2_palette_fade *st,
                              uint8_t dac[UW2_PALETTE_COLORS][3], unsigned max_steps) {
    static const uint8_t black[UW2_PALETTE_BYTES] = {0};
    if (!st) return 0;
    return fade_run_to(st, black, dac, max_steps);
}

/* ==================================================================== */
/* Loading tables.                                                      */
/* ==================================================================== */
int uw2_palette_load_table(const uint8_t *image, size_t image_size,
                           size_t image_offset, uint8_t out[UW2_PALETTE_BYTES],
                           const char *what, uw2_err *err) {
    if (!image || !out || image_offset > image_size ||
        image_size - image_offset < UW2_PALETTE_BYTES) {
        uw2_err_set(err, "palette %s: at offset %#zx no %u bytes",
                    what ? what : "?", image_offset, (unsigned)UW2_PALETTE_BYTES);
        return 0;
    }
    memcpy(out, image + image_offset, UW2_PALETTE_BYTES);
    for (int i = 0; i < UW2_PALETTE_BYTES; ++i) {
        if (out[i] > 15) {
            uw2_err_set(err, "palette %s: value %u > 15 (byte %d) — "
                             "offset is wrong",
                        what ? what : "?", (unsigned)out[i], i);
            return 0;
        }
    }
    return 1;
}

int uw2_palette_load_ui(const uint8_t *image, size_t image_size,
                        size_t image_offset, uint16_t ds_addr,
                        uint8_t out[UW2_PALETTE_UI_BYTES], uw2_err *err) {
    uint8_t full[UW2_PALETTE_BYTES];
    if (!out) {
        uw2_err_set(err, "UI colors: no buffer");
        return 0;
    }
    if (!uw2_palette_load_table(image, image_size,
                                image_offset + (size_t)ds_addr, full,
                                "UI", err)) {
        return 0;
    }
    memcpy(out, full, UW2_PALETTE_UI_BYTES);
    return 1;
}

int uw2_palette_load_anim_frames(const uint8_t *image, size_t image_size,
                                 size_t image_offset, uint16_t ds_ptr_table,
                                 unsigned frames, uint16_t *out, uw2_err *err) {
    if (!image || !out || frames == 0u) {
        uw2_err_set(err, "animation frames: no buffer or zero frames");
        return 0;
    }
    if ((size_t)ds_ptr_table > image_size ||
        image_size - (size_t)ds_ptr_table < (size_t)frames * 2u) {
        uw2_err_set(err, "animation frames: pointer table outside image");
        return 0;
    }
    for (unsigned f = 0; f < frames; ++f) {
        const size_t p = image_offset + (size_t)ds_ptr_table + (size_t)f * 2u;
        const uint16_t ptr = (uint16_t)(image[p] | ((uint16_t)image[p + 1] << 8));
        if ((size_t)ptr > image_size ||
            image_size - (size_t)ptr < UW2_PALETTE_ANIM_COLORS * 2u) {
            uw2_err_set(err, "animation frames: frame %u (DS:%04X) outside image",
                        f, (unsigned)ptr);
            return 0;
        }
        for (int c = 0; c < UW2_PALETTE_ANIM_COLORS; ++c) {
            const size_t q = image_offset + (size_t)ptr + (size_t)c * 2u;
            out[f * (unsigned)UW2_PALETTE_ANIM_COLORS + (unsigned)c] =
                (uint16_t)(image[q] | ((uint16_t)image[q + 1] << 8));
        }
    }
    return 1;
}

int uw2_palette_load_slots(const uint8_t *image, size_t image_size,
                           size_t image_offset,
                           uint8_t out[UW2_PALETTE_SLOT_COUNT], uw2_err *err) {
    if (!image || !out || image_offset > image_size ||
        image_size - image_offset < UW2_PALETTE_SLOT_COUNT) {
        uw2_err_set(err, "time-of-day slots: at offset %#zx no %u bytes",
                    image_offset, (unsigned)UW2_PALETTE_SLOT_COUNT);
        return 0;
    }
    memcpy(out, image + image_offset, UW2_PALETTE_SLOT_COUNT);
    for (int i = 0; i < UW2_PALETTE_SLOT_COUNT; ++i) {
        if (out[i] >= UW2_PALETTE_COUNT) {
            uw2_err_set(err, "time-of-day slots: value %u outside 0..%d (byte %d)",
                        (unsigned)out[i], UW2_PALETTE_COUNT - 1, i);
            return 0;
        }
    }
    return 1;
}

int uw2_palette_slot_for_tick(const uint8_t slots[UW2_PALETTE_SLOT_COUNT],
                              unsigned tick) {
    /* f_193A0: al = DS:0x737; div 12 -> slot number (4 hours = 12 ticks). */
    const unsigned slot = tick / 12u;
    if (!slots || slot >= UW2_PALETTE_SLOT_COUNT) return -1;
    return (int)slots[slot];
}

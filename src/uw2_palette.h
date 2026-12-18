/* uw2_palette.h - UW2 palettes from MAIN.EXE: sea, UI and fade.
 *
 * Part 1 (already existed): sea palettes from MAIN.EXE.
 * Source: JohanLi, game-details/at-sea.md §Colours — "16 records of three bytes,
 * order blue, red, green, values 0..15, shifted left by 2 in the VGA DAC,
 * five palettes at DS:0xA892 + 0x30*n":
 *   n=0 Night, n=1 Dawn, n=2 Day (including the port map), n=3 Dusk, n=4 Fog.
 *
 * Verified by us on the image and confirmed independently: the values of all 5 palettes
 * matched JohanLi's dump (src/data/sea-palettes.json) 80/80 with the BRG byte
 * order; the other five orders give 10..22 out of 80 — see
 * notes/findings/port-toolchain.md §3.7.
 *
 * The color format matches palette_set_color (SEG0 0x15DA): nibble * 4 (0..60).
 *
 * Part 2 (session 4): UI colors 0..7 and palette fade.
 * Reconstructed from disassembly (src/main/asm/seg0_mono.asm), details and
 * quotes — notes/findings/palette-fade.md:
 *   f_097BC (SEG0 0x97BC = file 0xEDBC) — write the target to DS:0x9052;
 *   f_097D7 (SEG0 0x97D7 = file 0xEDD7) — ONE fade step: each of the 48
 *     bytes of the displayed palette DS:0xC176 shifts by 1 toward the target, then all
 *     16 colors are written to the DAC via palette_set_color; returns 1 if
 *     anything changed;
 *   f_0988D — the whole transition (steps while something changes; skipped when DS:0x5EC != 0);
 *   f_098B1 — the same to black;
 *   int1c_timer_handler (0x3F84) — animation of colors 8..15 ONLY from the frame
 *     table (DS:0xA0E8 — 4 frames, DS:0xA700 — 8 frames of the title screen).
 * Colors 0..7 have no separate table: they are the common prefix (24 bytes) of all
 * 16-color tables — it is the same for the five sea palettes and for the title
 * screen (DS:0xA892+0, 0xA8C2+0, 0xA8F2+0, 0xA922+0, 0xA952+0, 0xA680+0), and only
 * the "Info" (DS:0xAB6E) and "battle" (DS:0xA0F0) palettes differ — in colors
 * 3 and 6 (verified with tools/palfade.py).
 */
#ifndef UW2_PALETTE_INCLUDED
#define UW2_PALETTE_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"

/* DS:0 - image offset (the same value as in uw2_font.h; duplicated
 * so that this header does not depend on include order). */
#ifndef UW2_DS_OFFSET
#define UW2_DS_OFFSET 0x36570u
#endif

#define UW2_PALETTE_DS 0xA892u
#define UW2_PALETTE_IMAGE (UW2_DS_OFFSET + UW2_PALETTE_DS)
#define UW2_PALETTE_COUNT 5
#define UW2_PALETTE_COLORS 16
#define UW2_PALETTE_BYTES (UW2_PALETTE_COLORS * 3)      /* 0x30 */

/* Palette names by index. */
const char *uw2_palette_name(int which);

/* Load 5 palettes from the image (image - the stripped MAIN.EXE image). */
int uw2_palette_load(const uint8_t *image, size_t image_size, size_t image_offset,
                     uint8_t (*sets)[UW2_PALETTE_COUNT][UW2_PALETTE_BYTES], uw2_err *err);

/* Expand palette which into a 16 x RGB (0..255) table for rendering. */
void uw2_palette_to_rgb(const uint8_t (*sets)[UW2_PALETTE_COUNT][UW2_PALETTE_BYTES],
                        int which, uint8_t rgb[UW2_PALETTE_COLORS][3]);

/* Grayscale (to check indices instead of colors). */
void uw2_palette_gray(uint8_t rgb[UW2_PALETTE_COLORS][3]);

/* ------------------------------------------------------------------ */
/* Addresses of palette tables in near data (DS offsets, verified       */
/* tools/palfade.py: 0x30 bytes, all values <= 15).                    */
/* ------------------------------------------------------------------ */
#define UW2_PALETTE_TARGET_DS 0x9052u   /* fade target (f_097BC)          */
#define UW2_PALETTE_SHOWN_DS 0xC176u    /* displayed palette (BSS, outside the image) */
#define UW2_PALETTE_UI_DS 0xA892u       /* colors 0..7 — the first 24 bytes      */
#define UW2_PALETTE_INFO_DS 0xAB6Eu     /* "Info" palette (variant 0..7)     */
#define UW2_PALETTE_BATTLE_DS 0xA0F0u   /* combat (colors 0..7 same as Info)    */
#define UW2_PALETTE_TITLE_DS 0xA680u    /* title screen (0..7 same as sea) */
#define UW2_PALETTE_DIALOG_DS 0xAB3Eu   /* dialog/panel palette            */
#define UW2_PALETTE_SLOTS_DS 0xA88Au    /* time-of-day slot by (tick/12), 6 bytes    */
#define UW2_PALETTE_SLOT_COUNT 6
#define UW2_PALETTE_ANIM_SEA_DS 0xA0E8u /* 4 word pointers to frames        */
#define UW2_PALETTE_ANIM_TITLE_DS 0xA700u /* 8 word pointers to frames      */

#define UW2_PALETTE_UI_COLORS 8
#define UW2_PALETTE_UI_BYTES (UW2_PALETTE_UI_COLORS * 3)     /* 0x18 */
#define UW2_PALETTE_ANIM_COLORS 8                            /* colors 8..15 */
#define UW2_PALETTE_ANIM_SEA_FRAMES 4
#define UW2_PALETTE_ANIM_TITLE_FRAMES 8
#define UW2_PALETTE_ANIM_SEA_PERIOD 0x10                     /* INT 1Ch ticks */
#define UW2_PALETTE_ANIM_TITLE_PERIOD 8

/* Maximum fade steps: nibbles 0..15, so at most 15 shifts. */
#define UW2_PALETTE_FADE_MAX 15

/* ------------------------------------------------------------------ */
/* Color encoding as in palette_set_color (SEG0 0x15DA).               */
/* Triple in the table is B,R,G (same as sea palettes); the word that    */
/* f_097D7 assembles and passes to palette_set_color:                    */
/*   word = G<<8 | R<<4 | B                                            */
/*   DAC: R=(lo&0xF0)>>2, G=(hi&0x0F)<<2, B=(lo&0x0F)<<2 — that is,      */
/*   nibbles shifted by 2 (values 0..60).                             */
/* invert != 0 — DS:0xC770 mode (all channels as 15 - v).               */
/* ------------------------------------------------------------------ */
uint16_t uw2_palette_color_word(const uint8_t bgr[3], int invert);
void uw2_palette_word_to_dac(uint16_t word, uint8_t rgb[3]);   /* 0..60 */
void uw2_palette_dac_to_rgb(const uint8_t dac[3], uint8_t rgb[3]); /* 0..255 */

/* Write the whole 48-byte table to "DAC" (16 * 3 values 0..60). */
void uw2_palette_write_dac(const uint8_t table[UW2_PALETTE_BYTES], int invert,
                           uint8_t dac[UW2_PALETTE_COLORS][3]);

/* ------------------------------------------------------------------ */
/* Fade: target DS:0x9052, shown DS:0xC176 (state structure).    */
/* ------------------------------------------------------------------ */
typedef struct {
    uint8_t target[UW2_PALETTE_BYTES];  /* DS:0x9052 */
    uint8_t shown[UW2_PALETTE_BYTES];   /* DS:0xC176 */
    int skip;    /* DS:0x5EC != 0: f_0988D/f_098B1 take no step  */
    int invert;  /* DS:0xC770 != 0: inversion when outputting to DAC          */
} uw2_palette_fade;

/* Init: target - target, shown - what is on screen now (NULL - black). */
void uw2_palette_fade_init(uw2_palette_fade *st, const uint8_t *target,
                           const uint8_t *shown);

/* f_097BC: copy the 48-byte table to target DS:0x9052. */
void uw2_palette_set_fade_target(uw2_palette_fade *st,
                                 const uint8_t table[UW2_PALETTE_BYTES]);

/* f_097D7: one step. Returns 1 if the palette changed (and DAC written). */
int uw2_palette_fade_step(uw2_palette_fade *st,
                          uint8_t dac[UW2_PALETTE_COLORS][3]);

/* f_0988D: steps while it changes. Returns the number of steps taken
 * (0 - already matched the target or st->skip). The original waits for a
 * graphics driver tick (f_057BE) after each step - the wait is left to the caller. */
int uw2_palette_fade_run(uw2_palette_fade *st,
                         uint8_t dac[UW2_PALETTE_COLORS][3], unsigned max_steps);

/* f_098B1: same to black. */
int uw2_palette_fade_to_black(uw2_palette_fade *st,
                              uint8_t dac[UW2_PALETTE_COLORS][3], unsigned max_steps);

/* ------------------------------------------------------------------ */
/* Loading tables from the image.                                           */
/* ------------------------------------------------------------------ */

/* One table of 0x30 bytes at an image offset; checks that all values
 * <= 15 (otherwise the offset is wrong). what - name for the error message. */
int uw2_palette_load_table(const uint8_t *image, size_t image_size,
                           size_t image_offset, uint8_t out[UW2_PALETTE_BYTES],
                           const char *what, uw2_err *err);

/* Interface colors 0..7: the first 24 bytes of the table with DS address ds_addr
 * (UW2_PALETTE_UI_DS - common variant, UW2_PALETTE_INFO_DS - Info variant).
 * image_offset - image offset corresponding to DS:0 (UW2_DS_OFFSET). */
int uw2_palette_load_ui(const uint8_t *image, size_t image_size,
                        size_t image_offset, uint16_t ds_addr,
                        uint8_t out[UW2_PALETTE_UI_BYTES], uw2_err *err);

/* Animation frames for colors 8..15: in the game this is a table of word pointers
 * (near, DS-relative) and frames of 8 color words in DAC format.
 * out[f][c] - color word c (8..15) of frame f; ds_ptr_table - DS address of the pointer
 * table, image_offset - image offset corresponding to DS:0. */
int uw2_palette_load_anim_frames(const uint8_t *image, size_t image_size,
                                 size_t image_offset, uint16_t ds_ptr_table,
                                 unsigned frames, uint16_t *out, uw2_err *err);

/* Time-of-day slot table (DS:0xA88A, 6 bytes): f_193A0 takes the sea palette
 * index from it as slots[tick / 12], tick is in 20-minute units (0..71). */
int uw2_palette_load_slots(const uint8_t *image, size_t image_size,
                           size_t image_offset,
                           uint8_t out[UW2_PALETTE_SLOT_COUNT], uw2_err *err);

/* Time-of-day slot by tick: slots[tick/12]; -1 if the tick is outside the table. */
int uw2_palette_slot_for_tick(const uint8_t slots[UW2_PALETTE_SLOT_COUNT],
                              unsigned tick);

#endif /* UW2_PALETTE_INCLUDED */

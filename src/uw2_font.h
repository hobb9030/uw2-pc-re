/* uw2_font.h - the game font built into MAIN.EXE.
 *
 * Found via a project hint (the font lives in MAIN.EXE itself, not in resources)
 * and confirmed by a structural check + by eye: glyphs 'A'..'H' and digits 0..9
 * read unambiguously.
 *
 * Parameters (verified, tools/fontscan.py + work/fmt/font_search.py):
 *   image offset 0x3EBCA = DS:0x865A (image = file - 0x5600, DS = image - 0x36570);
 *   glyph 8 pixels wide, 16 rows, 1 byte per row, high bit = leftmost pixel;
 *   128 codes in a row (0x00..0x7F), 16 bytes per glyph = 2048 bytes.
 * Load check: the space glyph (0x20) is empty, 'A' and the digits have ink.
 */
#ifndef UW2_FONT_INCLUDED
#define UW2_FONT_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"

#define UW2_FONT_W 8
#define UW2_FONT_H 16
#define UW2_FONT_CODES 128
#define UW2_FONT_BYTES (UW2_FONT_CODES * UW2_FONT_H)

/* Image: the font starts here (documented constants, not magic). */
#define UW2_IMAGE_OFFSET 0x5600u
#define UW2_DS_OFFSET 0x36570u
#define UW2_FONT_DS 0x865Au
#define UW2_FONT_IMAGE (UW2_DS_OFFSET + UW2_FONT_DS)

typedef struct {
    uint8_t glyphs[UW2_FONT_BYTES];
    size_t source_offset;   /* image offset it was read from */
} uw2_font;

/* Load the font from the MAIN.EXE image: image is the already stripped image
 * (file without header and alignment, 271521 B for our MAIN.EXE). */
int uw2_font_load(const uint8_t *image, size_t image_size, size_t image_offset,
                  uw2_font *out, uw2_err *err);

/* Check by landmarks: space is empty, digits and 'A' are non-empty, '1' is narrow. */
int uw2_font_validate(const uw2_font *font, uw2_err *err);

/* Single glyph: 1 - pixel is set. */
int uw2_font_pixel(const uw2_font *font, unsigned char ch, int x, int y);

/* Draw a string into an RGB24 buffer (one character at a time, no scaling). */
void uw2_font_draw_text_rgb(const uw2_font *font, uint8_t *rgb, int width, int height,
                           int x, int y, const char *text,
                           uint8_t r, uint8_t g, uint8_t b);

/* Draw a single character. */
void uw2_font_draw_char_rgb(const uw2_font *font, uint8_t *rgb, int width, int height,
                            int x, int y, unsigned char ch,
                            uint8_t r, uint8_t g, uint8_t b);

/* Game text styles (JohanLi, game-details/ports.md §Text and font): by default
   style 1 (bold) is enabled — the glyph row is OR-ed with itself shifted one pixel
   to the left (MAIN.EXE 0x9B22). Style 4 is the "shadow". Changed by the ESC F n code. */
#define UW2_TEXT_STYLE_NORMAL 0
#define UW2_TEXT_STYLE_BOLD 1
#define UW2_TEXT_STYLE_SHADOW 4

/* Game text line spacing: glyph 16 rows + 2 (MAIN.EXE 0x9C63). */
#define UW2_TEXT_LINE_HEIGHT 18

void uw2_font_draw_char_styled(const uw2_font *font, uint8_t *rgb, int width, int height,
                               int x, int y, unsigned char ch,
                               uint8_t r, uint8_t g, uint8_t b, int style);

/* ------------------------------------------------ game text cursor */

/* Original text cursor — five words in near data:
 *   DS:0x87F2  column (loc_044CE: `mov [87F2h], ax`, 0..0x4F)
 *   DS:0x87F4  scanline (same place, 0..0x190)
 *   DS:0x87F6  line step (loc_0464D adds it on wrap; 0x12 in the dialog,
 *              in the hero confirmation frame and in the naming window — 0x10)
 *   DS:0x87F8  left wrap bound in columns (loc_04483)
 *   DS:0x87FA  right wrap bound (same place)
 *   DS:0x87FF  color (set by `ESC C n` in loc_14790)
 * X in pixels = column * 8 (`loc_1457E` computes the address as
 * `x + (y+0x28)*80` in byte columns), Y is the scanline as is. */
typedef struct {
    int col;
    int y;
    int left;
    int right;
    int step;
    int color;
    int wrapped;   /* DS:0x8810: there was a wrap on the last character */
} uw2_text_cursor;

void uw2_text_cursor_init(uw2_text_cursor *c, int left, int right, int step, int col, int y);

/* One character into an INDEXED canvas (color = palette index), no bounds and no ESC. */
void uw2_font_draw_char_index(const uw2_font *font, uint8_t *canvas, int w, int h,
                              int x, int y, unsigned char ch, uint8_t color);

/* One character into an indexed canvas with a CELL: first the 8x16 field is filled
 * with color `bg`, then the glyph is drawn in color `fg` with style `style`.
 * This is the model of `loc_0457E` (image `0x457E`): it has TWO output paths, chosen
 * by `DS:0x8800` (background): `cmp byte [8800h],1; sbb bx,bx; inc bx; shl bx,1;
 * shl bx,1; lcall [bx+8E5Ah]` — with background 0, the path without fill, otherwise with fill.
 * Style 1 (bold, enabled by the game at startup: `mov byte [8801h],1`, image
 * `0x17032`) — the glyph row is OR-ed with itself shifted a pixel to the left. */
void uw2_font_draw_cell_index(const uw2_font *font, uint8_t *canvas, int w, int h,
                              int x, int y, unsigned char ch,
                              uint8_t fg, uint8_t bg, int style);

/* String with ESC codes and wrapping — wrap `loc_041C7` + character output
 * `loc_14790`:
 *   `ESC C n` — color (0..15), `ESC B n` / `ESC F n` — background and style (not drawn:
 *   the canvas indices do not know them), other `ESC <code>` together with the number are skipped;
 *   `\n` — new line (col = left, y += step);
 *   wrap — when `col + width > right` (`cmp [87FAh], ax` /
 *   `add ax,[87F2h]; cmp ax,[87FAh]`), after the wrap one space is consumed
 *   (`cmp byte [si],20h; inc si`).
 * The cursor moves; returns 1 if at least one character was drawn. */
int uw2_font_draw_text_index(const uw2_font *font, uint8_t *canvas, int w, int h,
                             uw2_text_cursor *cur, const char *text);

/* One character taking ESC/wrap into account — the same as the loop inside
 * uw2_font_draw_text_index, but character by character (for `%3d` formatting). */
void uw2_font_cursor_putc(const uw2_font *font, uint8_t *canvas, int w, int h,
                          uw2_text_cursor *cur, unsigned char ch);

#endif /* UW2_FONT_INCLUDED */

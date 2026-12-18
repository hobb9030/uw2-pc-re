/* uw2_font.c - game font from the MAIN.EXE image (8x16, 1 bit per pixel). */
#include "uw2_font.h"

#include <string.h>

int uw2_font_load(const uint8_t *image, size_t image_size, size_t image_offset,
                  uw2_font *out, uw2_err *err) {
    if (!image || !out) {
        uw2_err_set(err, "font: empty arguments");
        return 0;
    }
    if (image_offset > image_size || image_size - image_offset < UW2_FONT_BYTES) {
        uw2_err_set(err, "font: at offset %#zx no %d bytes (image %zu B)",
                    image_offset, UW2_FONT_BYTES, image_size);
        return 0;
    }
    memcpy(out->glyphs, image + image_offset, UW2_FONT_BYTES);
    out->source_offset = image_offset;
    return uw2_font_validate(out, err);
}

int uw2_font_pixel(const uw2_font *font, unsigned char ch, int x, int y) {
    if (x < 0 || x >= UW2_FONT_W || y < 0 || y >= UW2_FONT_H) return 0;
    if (ch >= UW2_FONT_CODES) return 0;
    const uint8_t byte = font->glyphs[ch * UW2_FONT_H + y];
    return (byte >> (7 - x)) & 1;
}

static int glyph_ink(const uw2_font *font, unsigned char ch) {
    int ink = 0;
    for (int y = 0; y < UW2_FONT_H; ++y) {
        uint8_t byte = font->glyphs[ch * UW2_FONT_H + y];
        while (byte) {
            ink += byte & 1;
            byte = (uint8_t)(byte >> 1);
        }
    }
    return ink;
}

static int glyph_columns(const uw2_font *font, unsigned char ch) {
    int cols = 0;
    for (int x = 0; x < UW2_FONT_W; ++x) {
        int used = 0;
        for (int y = 0; y < UW2_FONT_H && !used; ++y) used = uw2_font_pixel(font, ch, x, y);
        cols += used;
    }
    return cols;
}

int uw2_font_validate(const uw2_font *font, uw2_err *err) {
    if (glyph_ink(font, ' ') != 0) {
        uw2_err_set(err, "font: space glyph is not empty (offset looks wrong)");
        return 0;
    }
    for (unsigned char ch = '0'; ch <= '9'; ++ch) {
        if (glyph_ink(font, ch) == 0) {
            uw2_err_set(err, "font: empty glyph for digit %c", ch);
            return 0;
        }
    }
    for (unsigned char ch = 'A'; ch <= 'Z'; ++ch) {
        if (glyph_ink(font, ch) == 0) {
            uw2_err_set(err, "font: empty glyph for letter %c", ch);
            return 0;
        }
    }
    if (glyph_columns(font, '1') > 4) {
        uw2_err_set(err, "font: '1' is wider than 4 columns — does not look like this font");
        return 0;
    }
    if (glyph_columns(font, 'M') < 5) {
        uw2_err_set(err, "font: 'M' is under 5 columns — does not look like this font");
        return 0;
    }
    return 1;
}

void uw2_font_draw_char_rgb(const uw2_font *font, uint8_t *rgb, int width, int height,
                            int x, int y, unsigned char ch,
                            uint8_t r, uint8_t g, uint8_t b) {
    for (int gy = 0; gy < UW2_FONT_H; ++gy) {
        const int py = y + gy;
        if (py < 0 || py >= height) continue;
        for (int gx = 0; gx < UW2_FONT_W; ++gx) {
            const int px = x + gx;
            if (px < 0 || px >= width) continue;
            if (!uw2_font_pixel(font, ch, gx, gy)) continue;
            uint8_t *dst = rgb + ((size_t)py * (size_t)width + (size_t)px) * 3;
            dst[0] = r;
            dst[1] = g;
            dst[2] = b;
        }
    }
}

void uw2_font_draw_char_styled(const uw2_font *font, uint8_t *rgb, int width, int height,
                               int x, int y, unsigned char ch,
                               uint8_t r, uint8_t g, uint8_t b, int style) {
    const int bold = (style & UW2_TEXT_STYLE_BOLD) != 0;
    const int shadow = (style & UW2_TEXT_STYLE_SHADOW) != 0;

    /* shadow: the same letter one pixel right and down, in black */
    if (shadow) {
        for (int gy = 0; gy < UW2_FONT_H; ++gy) {
            const int py = y + gy;
            if (py < 0 || py >= height) continue;
            for (int gx = 0; gx < UW2_FONT_W; ++gx) {
                const int px = x + gx + 1;
                if (px < 0 || px >= width) continue;
                if (!uw2_font_pixel(font, ch, gx, gy)) continue;
                uint8_t *dst = rgb + ((size_t)py * (size_t)width + (size_t)px) * 3;
                dst[0] = dst[1] = dst[2] = 0;
            }
        }
    }

    for (int gy = 0; gy < UW2_FONT_H; ++gy) {
        const int py = y + gy;
        if (py < 0 || py >= height) continue;
        uint8_t row = font->glyphs[(ch < UW2_FONT_CODES ? ch : 0) * UW2_FONT_H + gy];
        if (bold) {
            /* as in the game: the line is ORed with itself, shifted left by one pixel */
            row = (uint8_t)(row | (row << 1));
        }
        for (int gx = 0; gx < UW2_FONT_W; ++gx) {
            const int px = x + gx;
            if (px < 0 || px >= width) continue;
            if (!((row >> (7 - gx)) & 1)) continue;
            uint8_t *dst = rgb + ((size_t)py * (size_t)width + (size_t)px) * 3;
            dst[0] = r;
            dst[1] = g;
            dst[2] = b;
        }
    }
}

void uw2_font_draw_text_rgb(const uw2_font *font, uint8_t *rgb, int width, int height,
                            int x, int y, const char *text,
                            uint8_t r, uint8_t g, uint8_t b) {
    int cx = x, cy = y;
    for (const char *p = text; *p; ++p) {
        if (*p == '\n') {
            cx = x;
            cy += UW2_TEXT_LINE_HEIGHT;
            continue;
        }
        if (cx + UW2_FONT_W > width) break;
        uw2_font_draw_char_rgb(font, rgb, width, height, cx, cy, (unsigned char)*p, r, g, b);
        cx += UW2_FONT_W;
    }
}

/* ------------------------------------------------ game text cursor */

void uw2_text_cursor_init(uw2_text_cursor *c, int left, int right, int step, int col, int y)
{
    if (c == NULL) {
        return;
    }
    c->left = left;
    c->right = right;
    c->step = step;
    c->col = col;
    c->y = y;
    c->color = 0;
    c->wrapped = 0;
}

void uw2_font_draw_char_index(const uw2_font *font, uint8_t *canvas, int w, int h,
                              int x, int y, unsigned char ch, uint8_t color)
{
    if (font == NULL || canvas == NULL) {
        return;
    }
    for (int gy = 0; gy < UW2_FONT_H; ++gy) {
        const int py = y + gy;

        if (py < 0 || py >= h) {
            continue;
        }
        for (int gx = 0; gx < UW2_FONT_W; ++gx) {
            const int px = x + gx;

            if (px < 0 || px >= w) {
                continue;
            }
            if (uw2_font_pixel(font, ch, gx, gy)) {
                canvas[(size_t)py * (size_t)w + (size_t)px] = color;
            }
        }
    }
}

/* loc_0457E: 8x16 cell with background and style.
 * Field fill is a separate output path that the game selects via `DS:0x8800`:
 * with background 0 only the glyph is drawn (the field is untouched), otherwise
 * first 16 rows of 8 pixels are filled with the background color. */
void uw2_font_draw_cell_index(const uw2_font *font, uint8_t *canvas, int w, int h,
                              int x, int y, unsigned char ch,
                              uint8_t fg, uint8_t bg, int style)
{
    const int bold = (style & UW2_TEXT_STYLE_BOLD) != 0;
    const uint8_t glyph = (ch < UW2_FONT_CODES) ? ch : 0u;

    if (canvas == NULL) {
        return;
    }
    if (bg != 0u) {
        for (int gy = 0; gy < UW2_FONT_H; ++gy) {
            const int py = y + gy;

            if (py < 0 || py >= h) {
                continue;
            }
            for (int gx = 0; gx < UW2_FONT_W; ++gx) {
                const int px = x + gx;

                if (px < 0 || px >= w) {
                    continue;
                }
                canvas[(size_t)py * (size_t)w + (size_t)px] = bg;
            }
        }
    }
    if (font == NULL) {
        return;
    }
    for (int gy = 0; gy < UW2_FONT_H; ++gy) {
        const int py = y + gy;
        uint8_t row = font->glyphs[(size_t)glyph * UW2_FONT_H + (size_t)gy];

        if (py < 0 || py >= h) {
            continue;
        }
        if (bold) {
            row = (uint8_t)(row | (row << 1));
        }
        for (int gx = 0; gx < UW2_FONT_W; ++gx) {
            const int px = x + gx;

            if (px < 0 || px >= w) {
                continue;
            }
            if (((row >> (7 - gx)) & 1) != 0) {
                canvas[(size_t)py * (size_t)w + (size_t)px] = fg;
            }
        }
    }
}

/* Printing a single character with wrapping: loc_041C7 decides whether wrapping
 * is needed (`col + width > right`), loc_14790 with `[8810h] != 0` moves the line
 * (loc_0464D: y += step, col = left) and prints the glyph, after which
 * `col += 1`. */
void uw2_font_cursor_putc(const uw2_font *font, uint8_t *canvas, int w, int h,
                          uw2_text_cursor *cur, unsigned char ch)
{
    if (cur == NULL) {
        return;
    }
    cur->wrapped = (cur->col + 1 > cur->right) ? 1 : 0;
    if (cur->wrapped) {
        cur->col = cur->left;
        cur->y += cur->step;
    }
    if (font != NULL && canvas != NULL) {
        uw2_font_draw_char_index(font, canvas, w, h, cur->col * UW2_FONT_W, cur->y, ch,
                                 (uint8_t)(cur->color & 0x0F));
    }
    cur->col++;
}

int uw2_font_draw_text_index(const uw2_font *font, uint8_t *canvas, int w, int h,
                             uw2_text_cursor *cur, const char *text)
{
    int drew = 0;

    if (cur == NULL || text == NULL) {
        return 0;
    }
    for (size_t pos = 0; text[pos] != '\0';) {
        unsigned char ch = (unsigned char)text[pos];

        if (ch == 0x1B) {                        /* ESC <code> <number> */
            char code = '\0';
            unsigned num = 0;

            ++pos;
            if (text[pos] == '\0') {
                break;
            }
            code = text[pos++];
            while (text[pos] >= '0' && text[pos] <= '9') {
                num = num * 10u + (unsigned)(text[pos] - '0');
                ++pos;
            }
            if (code == 'C') {
                cur->color = (int)(num & 0x0Fu);
            }
            /* ESC B n (background) and ESC F n (style) have no indices; other codes
             * (ESC =, ESC >) also change the output state in the original. */
            continue;
        }
        ++pos;
        if (ch == '\n') {
            cur->col = cur->left;
            cur->y += cur->step;
            cur->wrapped = 0;
            continue;
        }
        if (ch < 0x20 || ch >= 0x7F) {
            continue;
        }
        uw2_font_cursor_putc(font, canvas, w, h, cur, ch);
        drew = 1;
        if (cur->wrapped && text[pos] == ' ') {
            ++pos;                               /* space after wrapping is consumed */
        }
    }
    return drew;
}



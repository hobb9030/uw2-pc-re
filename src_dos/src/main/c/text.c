/*
 * Recovered C source: MAIN.EXE SEG0 text layout helpers
 *   const_2228         image 0x0444C,  4 B  return 0x2228
 *   set_text_bounds    image 0x04483, 24 B  clamp left/right to 0x4F
 *   reset_text_bounds  image 0x044B4, 10 B  set_text_bounds(0, 0x4F)
 *   set_text_color     image 0x044E2,  9 B  store text colour if <= 7
 *   copy_glyph         image 0x044FB, 39 B  copy 16 glyph bytes via mem_move
 *   spread_bits_16     image 0x04522, 27 B  p[i] |= p[i] << 1 for 16 bytes
 *   expand_bits_16     image 0x0453D, 65 B  shift 16 bytes into 18 output bytes
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Data symbols:
 *   text_left   DS:0x87F8, text_right DS:0x87FA (clamped to 0x4F)
 *   text_color  DS:0x87FF (text_static_color at DS:0x8800 next to it)
 *
 * Not in this file yet: clamp_text_cursor (0x04450, 51 B) and the wrappers
 * set_text_x/set_text_y/set_text_pos (0x044BE/0x044C6/0x044CE) that call it.
 * clamp_text_cursor's C has not reproduced the image bytes yet (the image
 * loads the global, clamps in AX and stores once; tested forms give 50 or
 * 58 B against the 51 B target).
 *
 * Verification: tools/ccheck.py against MAIN.EXE; all seven codegen-match.
 */

extern int text_left, text_right;
extern unsigned char text_color;

int _fastcall const_2228(void)
{
    return 0x2228;
}

void _fastcall set_text_bounds(unsigned left, unsigned right)
{
    if (left > 0x4f)
        left = 0x4f;
    text_left = left;
    if (right > 0x4f)
        right = 0x4f;
    text_right = right;
}

void _fastcall reset_text_bounds(void)
{
    set_text_bounds(0, 0x4f);
}

void _fastcall set_text_color(unsigned c)
{
    if (c <= 7)
        text_color = c;
}

extern char font_table[];               /* DS:0x865A, 128 glyphs 8x16 */
extern void _fastcall mem_move(char *src, char *dst, unsigned n);

void _fastcall copy_glyph(unsigned c, char *dst)
{
    if (c < 0x20 || c > 0x7f)
        return;
    mem_move(font_table + c * 16, dst, 16);
}

void _fastcall spread_bits_16(unsigned char *p)
{
    int i;
    for (i = 0; i < 16; i++)
        p[i] |= p[i] << 1;
}

void _fastcall expand_bits_16(unsigned char *src, unsigned char *dst)
{
    int i;
    *dst++ = 0;
    *dst++ = 0;
    for (i = 0; i < 8; i++) {
        *dst++ = *src >> 1;
        *dst = (*src & 1) ? 0x80 : 0;
        src++;
        *dst |= *src >> 1;
        src++;
        dst++;
    }
}

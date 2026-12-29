/*
 * Recovered C source: MAIN.EXE save/restore of the text output state
 *   save_text_state    image 0x04F25, 45 B
 *   restore_text_state image 0x04F52, 43 B
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * The pair copies cursor x/y, the two text attribute bytes, the static colour
 * and the left/right wrap bounds to the saved globals DS:0xC200/0xC202/0xC1F2/
 * 0xC1DA/0xC772/0xC1A6/0xC170 and back.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; both codegen-match.
 */

extern int text_cursor_x, text_cursor_y, text_left, text_right;
extern unsigned char text_attr2, text_color, text_static_color;
extern int text_saved_x, text_saved_y, text_saved_attr2, text_saved_color, text_saved_static_color, text_saved_left, text_saved_right;

void _fastcall save_text_state(void)
{
    text_saved_x = text_cursor_x;
    text_saved_y = text_cursor_y;
    text_saved_attr2 = text_attr2;
    text_saved_color = text_color;
    text_saved_static_color = text_static_color;
    text_saved_left = text_left;
    text_saved_right = text_right;
}

void _fastcall restore_text_state(void)
{
    text_cursor_x = text_saved_x;
    text_cursor_y = text_saved_y;
    text_attr2 = (unsigned char)text_saved_attr2;
    text_color = (unsigned char)text_saved_color;
    text_static_color = (unsigned char)text_saved_static_color;
    text_left = text_saved_left;
    text_right = text_saved_right;
}

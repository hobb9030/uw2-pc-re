/*
 * Recovered C source: MAIN.EXE SEG0 YES/NO question wrapper
 *   yesno_dialog (FUN_1000_bb68)  image 0x0BB68, 85 B
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * The function saves the dialogue text state, resets the text area to
 * cursor (0, 200), left 0, right 0x4F, calls the YES/NO question routine
 * (image 0x14169, far call 0FC4:4529) and restores the text state.
 *
 * Data symbols (DS):
 *   text_cursor_x  DS:0x87F2  (near data; image 0x3ED62)
 *   text_cursor_y  DS:0x87F4  (image 0x3ED64)
 *   text_left      DS:0x87F8  (image 0x3ED68)
 *   text_right     DS:0x87FA  (image 0x3ED6A)
 *   (see notes/findings/dialog-layer.md for the text globals)
 *
 * Manifest size: the next function starts at 0x0BBBE (extent 86 B), but the
 * last byte 0x0BBBD is a 0x00 padding byte; the function itself is 85 B.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; yesno_dialog is
 * codegen-match (13 fixups: 1 call, 12 data, all resolved).
 */

extern int text_cursor_x;
extern int text_cursor_y;
extern int text_left;
extern int text_right;

extern int FUN_2000_4169(void);         /* SEG1:0x4529, YES/NO question */

int yesno_dialog(void)
{
    int x, y, left, right, result;

    left = text_left;
    right = text_right;
    x = text_cursor_x;
    y = text_cursor_y;
    text_right = 0x4f;
    text_left = 0;
    text_cursor_x = 0;
    text_cursor_y = 200;
    result = FUN_2000_4169();
    text_left = left;
    text_right = right;
    text_cursor_x = x;
    text_cursor_y = y;
    return result;
}

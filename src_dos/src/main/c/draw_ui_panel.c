/*
 * Recovered C source: MAIN.EXE image 0x07C55, 58 B
 *   draw_ui_panel
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern void _fastcall FUN_1000_44ce(int x, int y);
extern void _fastcall FUN_1000_41c7(char *p);
extern void FUN_1000_0906(int a, int b, int c, int d, int e);
extern int text_right;
extern int text_left;
extern char str_8f60[];
void _fastcall draw_ui_panel(void)
{
    text_right = 0x31;
    text_left = 0x18;
    FUN_1000_44ce(0x18, 0x20);
    FUN_1000_41c7(str_8f60);
    FUN_1000_0906(0x18, 0x20, 0x1b, 0x70, 7);
}

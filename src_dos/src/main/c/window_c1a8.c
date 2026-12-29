/*
 * Recovered C source: MAIN.EXE image 0x0C1A8, 57 B
 *   window_c1a8
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Panel/window (0x35,0x148,0x18,0x40) with text (0x36,0x150) str_a132.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern void FUN_1000_0906(int a, int b, int c, int d, int e);
extern void _fastcall FUN_1000_44ce(int x, int y);
extern void _fastcall FUN_1000_41c7(char *p);
extern int text_right;
extern int text_left;
extern char str_a132[];
void _fastcall window_c1a8(void)
{
    FUN_1000_0906(0x35, 0x148, 0x18, 0x40, 0);
    text_right = 0x4b;
    text_left = 0x36;
    FUN_1000_44ce(0x36, 0x150);
    FUN_1000_41c7(str_a132);
}

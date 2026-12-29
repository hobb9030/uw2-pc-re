/*
 * Recovered C source: MAIN.EXE image 0x07C8F, 58 B
 *   window_7c8f
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Panel/window (0x1F,0xD0,0x1B,0x70) with text (0x1F,0xD0) str_8f67.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern void FUN_1000_0906(int a, int b, int c, int d, int e);
extern void _fastcall FUN_1000_44ce(int x, int y);
extern void _fastcall FUN_1000_41c7(char *p);
extern int text_right;
extern int text_left;
extern char str_8f67[];
void _fastcall window_7c8f(void)
{
    text_right = 0x38;
    text_left = 0x1f;
    FUN_1000_44ce(0x1f, 0xd0);
    FUN_1000_41c7(str_8f67);
    FUN_1000_0906(0x1f, 0xd0, 0x1b, 0x70, 7);
}

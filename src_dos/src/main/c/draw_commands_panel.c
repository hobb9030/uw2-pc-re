/*
 * Recovered C source: MAIN.EXE image 0x110CC, 61 B
 *   draw_commands_panel
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Panel (0x1A,0x70,0x1C,0x30) with the command list str_a498.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern void FUN_1000_0906(int a, int b, int c, int d, int e);
extern void _fastcall FUN_1000_44ce(int x, int y);
extern void _fastcall FUN_1000_41c7(char *p);
extern int text_right;
extern int text_left;
extern char str_a498[];
void _fastcall draw_commands_panel(void)
{
    FUN_1000_0906(0x1a, 0x70, 0x1c, 0x30, 7);
    FUN_1000_44ce(0x1c, 0x80);
    text_left = 0x1c;
    text_right = 0x35;
    FUN_1000_41c7(str_a498);
}

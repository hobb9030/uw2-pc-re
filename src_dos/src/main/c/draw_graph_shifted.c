/*
 * Recovered C source: MAIN.EXE image 0x07DE5, 23 B
 *   draw_graph_shifted
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern void _fastcall FUN_1000_58b7(int x, int y, int record);
void _fastcall draw_graph_shifted(int a, int b, unsigned char *p)
{
    FUN_1000_58b7(a << 3, b, p + 0x1c);
}

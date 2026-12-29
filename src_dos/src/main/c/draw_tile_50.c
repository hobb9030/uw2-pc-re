/*
 * Recovered C source: MAIN.EXE image 0x09247, 24 B
 *   draw_tile_50
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern void FUN_1000_2967(int a);
void _fastcall draw_tile_50(int a)
{
    FUN_1000_2967(a * 0x50 + 0x48);
}

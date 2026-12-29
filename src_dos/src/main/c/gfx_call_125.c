/*
 * Recovered C source: MAIN.EXE image 0x034D60, 29 B
 *   gfx_call_125
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern void _fastcall FUN_4000_57b9(int a, int b, void *c, long d);
extern int word_c0b6;
void _fastcall gfx_call_125(int a, void *b)
{
    FUN_4000_57b9(word_c0b6, 0x125, b, (long)(unsigned)(a * 0x125));
}

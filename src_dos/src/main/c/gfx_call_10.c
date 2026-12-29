/*
 * Recovered C source: MAIN.EXE image 0x035C96, 29 B
 *   gfx_call_10
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern void _fastcall FUN_4000_57b9(int a, int b, void *c, long d);
void * _fastcall gfx_call_10(int a, void *b)
{
    FUN_4000_57b9(a, 0x100, b, 0x10L);
    return b;
}

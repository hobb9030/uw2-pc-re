/*
 * Recovered C source: MAIN.EXE image 0x034D50, 16 B
 *   close_handle_c0b6
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern void _fastcall FUN_4000_57b6(void);
extern void FUN_1000_0030(int handle);
extern int word_c0b6;
void _fastcall close_handle_c0b6(void)
{
    FUN_4000_57b6();
    FUN_1000_0030(word_c0b6);
}

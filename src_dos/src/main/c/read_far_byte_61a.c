/*
 * Recovered C source: MAIN.EXE image 0x032CB7, 20 B
 *   read_far_byte_61a
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern unsigned char far *far_ptr_61a;
extern int word_e10;
extern int _fastcall FUN_4000_642f(int handle);
unsigned char _fastcall read_far_byte_61a(void)
{
    FUN_4000_642f(word_e10);
    return *far_ptr_61a++;
}

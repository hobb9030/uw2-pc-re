/*
 * Recovered C source: MAIN.EXE image 0x32CCB, 43 B
 *   read_far_word_61a
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Two bytes through the far pointer far_ptr_61a, big-endian (first byte is
 * the high byte).
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern unsigned char far *far_ptr_61a;
extern int word_e10;
extern int _fastcall FUN_4000_642f(int handle);
unsigned _fastcall read_far_word_61a(void)
{
    unsigned v;
    FUN_4000_642f(word_e10);
    v = *far_ptr_61a++;
    v <<= 8;
    v += *far_ptr_61a++;
    return v;
}

/*
 * Recovered C source: MAIN.EXE image 0x32CF6, 18 B
 *   build_far_ptr_61a
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern int far_ptr_61a;
extern int far_ptr_61a_seg;
extern int word_e10;
extern int word_614;
extern int _fastcall FUN_4000_642f(int handle);
void _fastcall build_far_ptr_61a(void)
{
    far_ptr_61a_seg = FUN_4000_642f(word_e10);
    far_ptr_61a = word_614;
}

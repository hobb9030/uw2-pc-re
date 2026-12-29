/*
 * Recovered C source: MAIN.EXE image 0x292A2, 9 B
 *   hire_sailor_action
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Lodge "Hire" menu action: opens the hiring dispatcher 0x27F3D for the
 * currently selected sailor (DS:0xB62A).
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern unsigned char byte_b62a;
extern void _fastcall FUN_3000_7f3d(unsigned char a);
void _fastcall hire_sailor_action(void)
{
    FUN_3000_7f3d(byte_b62a);
}

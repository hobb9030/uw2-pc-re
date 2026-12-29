/*
 * Recovered C source: MAIN.EXE image 0x29299, 9 B
 *   meet_sailor_action
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Lodge "Meet" menu action: opens the gossip dispatcher 0x27F2D for the
 * currently selected sailor (DS:0xB62A).
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern unsigned char byte_b62a;
extern void _fastcall FUN_3000_7f2d(unsigned char a);
void _fastcall meet_sailor_action(void)
{
    FUN_3000_7f2d(byte_b62a);
}

/*
 * Recovered C source: MAIN.EXE image 0x099F1, 28 B
 *   CHECK_99F1
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern unsigned char _pascal FUN_1000_D302(int x);
int _pascal check_99f1(int x)
{
    return FUN_1000_D302(x) <= 1;
}

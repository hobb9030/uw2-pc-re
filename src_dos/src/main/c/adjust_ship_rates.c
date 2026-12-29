/*
 * Recovered C source: MAIN.EXE image 0x19254, 59 B
 *   adjust_ship_rates
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern int _fastcall FUN_1000_4b98(int range);
extern int _fastcall FUN_1000_4b54(int a, int b);
void _fastcall adjust_ship_rates(unsigned char *q, unsigned char *p)
{
    int i;
    q[0x13] &= 0xf7;
    for (i = 0; i < 10; i++)
        p[i + 0x0e] += (unsigned char)FUN_1000_4b54(0x64 - p[i + 0x0e],
                            FUN_1000_4b98(5) + 0x0a);
}

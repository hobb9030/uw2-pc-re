/*
 * Recovered C source: MAIN.EXE image 0x34E9F, 75 B
 *   has_provisions
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern unsigned char * _fastcall FUN_1000_59ac(unsigned char slot);
extern unsigned char * _fastcall FUN_1000_598c(unsigned char slot);
int _fastcall has_provisions(void)
{
    unsigned char *p;
    unsigned char *q;
    unsigned char i;
    p = FUN_1000_59ac(0);
    q = FUN_1000_598c(0);
    for (i = 0; i < 10; i++) {
        if ((p[8] & 0x30) == 0x10 && *(int *)(q + 2) != 0)
            return 1;
        q += 0x1e;
        p += 9;
    }
    return 0;
}

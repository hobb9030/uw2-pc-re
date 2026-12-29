/*
 * Recovered C source: MAIN.EXE image 0x312DD, 80 B
 *   dec_provisions_byte
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern unsigned char * _fastcall FUN_1000_59ac(unsigned char slot);
extern unsigned char * _fastcall FUN_1000_598c(unsigned char slot);
extern int _fastcall FUN_1000_4b54(int a, int b);
int _fastcall dec_provisions_byte(void)
{
    unsigned char *p;
    unsigned char *q;
    int i;
    p = FUN_1000_59ac(0);
    q = FUN_1000_598c(0);
    for (i = 0; i < 10; i++) {
        if ((p[8] & 0x30) == 0x10) {
            int d = q[0x1c];
            q[0x1c] -= (unsigned char)FUN_1000_4b54(10, d);
        }
        p += 9;
        q += 0x1e;
    }
    return 1;
}

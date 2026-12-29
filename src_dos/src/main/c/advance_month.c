/*
 * Recovered C source: MAIN.EXE image 0x15C14, 77 B
 *   advance_month
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern unsigned char saved_month;
extern unsigned char cur_year;
extern unsigned char byte_5ec;
extern void _fastcall FUN_1000_6ed3(void);
extern unsigned char * _fastcall FUN_1000_5952(unsigned char slot);
extern unsigned char * _fastcall FUN_1000_5972(unsigned char port);
void _fastcall advance_month(void)
{
    unsigned char *p;
    int i;
    saved_month = 0;
    cur_year++;
    if (cur_year > 0x34)
        byte_5ec = 0x10;
    FUN_1000_6ed3();
    p = FUN_1000_5952(0);
    for (i = 0; i < 0x78; i++) {
        p[0x22]++;
        p += 0x2a;
    }
    p = FUN_1000_5972(0);
    for (i = 0; i < 0x1e; i++) {
        p[0x0a]++;
        p += 0x10;
    }
}

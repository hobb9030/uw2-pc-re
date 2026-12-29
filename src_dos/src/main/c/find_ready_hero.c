/*
 * Recovered C source: MAIN.EXE image 0x2BC66, 52 B
 *   find_ready_hero
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern unsigned char * _fastcall FUN_1000_5952(unsigned char slot);
extern unsigned char crew_ids[30];
extern unsigned char byte_b78f;
int _fastcall find_ready_hero(void)
{
    int i;
    unsigned char *p;
    unsigned char *q;
    p = crew_ids;
    i = 0;
    for (; i < 30; i++, p++) {
        if (*p != 0xff) {
            q = FUN_1000_5952(*p);
            if (q[0x26] >= 3) {
                byte_b78f = *p;
                return 1;
            }
        }
    }
    return 0;
}

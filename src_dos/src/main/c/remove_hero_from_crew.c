/*
 * Recovered C source: MAIN.EXE image 0x1948F, 67 B
 *   remove_hero_from_crew
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern unsigned char * _fastcall FUN_1000_5952(unsigned char slot);
extern void _fastcall FUN_1000_5b3f(unsigned char i);
extern unsigned char crew_ids[30];
void _fastcall remove_hero_from_crew(unsigned char value, unsigned char *p)
{
    int i;
    unsigned char *q;
    for (i = 0; i < 30; i++) {
        if (crew_ids[i] == p[0x1b]) {
            crew_ids[i] = 0xff;
            q = FUN_1000_5952(p[0x1b]);
            q[0x25] = 0xff;
            q[0x29] &= 0xdf;
            break;
        }
    }
    FUN_1000_5b3f(value);
}

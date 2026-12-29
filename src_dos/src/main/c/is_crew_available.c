/*
 * Recovered C source: MAIN.EXE image 0x0D29C, 72 B
 *   is_crew_available
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern unsigned char _fastcall FUN_1000_5a42(unsigned char slot);
extern unsigned char * _fastcall FUN_1000_5952(unsigned char slot);
extern unsigned char *hero_record_ptr;
int _fastcall is_crew_available(unsigned char **pp)
{
    unsigned char *p;
    unsigned char slot;
    p = *pp;
    if (p[0x28] & 4)
        return 1;
    if (p == hero_record_ptr) {
        slot = FUN_1000_5a42(3);
        if (slot != 0xff) {
            p = FUN_1000_5952(slot);
            if (p[0x28] & 4)
                return 1;
        }
        slot = FUN_1000_5a42(5);
        if (slot != 0xff) {
            p = FUN_1000_5952(slot);
            if (p[0x28] & 4)
                return 1;
        }
    }
    return 0;
}

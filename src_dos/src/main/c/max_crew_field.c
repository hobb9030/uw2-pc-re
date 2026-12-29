/*
 * Recovered C source: MAIN.EXE maximum crew field +0x1d
 *   max_crew_field  image 0xD247, 85 B
 *
 * Takes the +0x1d field of *pp, and when *pp is hero_record_ptr also checks
 * the records selected by slots 3 and 5, returning the largest value.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

extern unsigned char _fastcall FUN_1000_5a42(unsigned char slot);
extern unsigned char * _fastcall FUN_1000_5952(unsigned char slot);
extern unsigned char *hero_record_ptr;

unsigned char _fastcall max_crew_field(unsigned char **pp)
{
    unsigned char slot;
    unsigned char best;
    unsigned char v;

    best = (*pp)[0x1d];
    if (*pp == hero_record_ptr) {
        slot = FUN_1000_5a42(3);
        if (slot != 0xff) {
            v = FUN_1000_5952(slot)[0x1d];
            if (v > best)
                best = v;
        }
        slot = FUN_1000_5a42(5);
        if (slot != 0xff) {
            v = FUN_1000_5952(slot)[0x1d];
            if (v > best)
                best = v;
        }
    }
    return best;
}

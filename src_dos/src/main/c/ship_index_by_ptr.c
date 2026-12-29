/*
 * Recovered C source: MAIN.EXE image 0x0E944, 48 B
 *   ship_index_by_ptr
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Searches the ten ship slots (stride 9) for a slot whose pointer equals the
 * word at p+2; returns the position or 0.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern char * _fastcall ship_slot(unsigned char i);
int _fastcall ship_index_by_ptr(char *p)
{
    char *q;
    unsigned i;
    q = ship_slot(0);
    for (i = 0; i < 10; i++, q += 9) {
        if (*(char **)(p + 2) == q)
            return i;
    }
    return 0;
}

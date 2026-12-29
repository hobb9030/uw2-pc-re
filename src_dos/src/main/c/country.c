/*
 * Recovered C source: country relations (session 35)
 *   update_relations     image 0x1777F, 308 B
 *   set_country_relation image 0x178B3,  50 B
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; both codegen-match.
 */

extern unsigned char hero_index;
extern unsigned char *hero_record_ptr;
extern unsigned char * _fastcall country_record(unsigned char i);
extern unsigned char * _fastcall fame_record(unsigned char i);
extern int _fastcall abs_val(int x);
extern unsigned _fastcall rand_range(unsigned n);

void _fastcall update_relations(void)
{
    unsigned char *fame;
    unsigned char *country;
    unsigned char *p;
    int i, j, best;
    unsigned bestval;
    unsigned v;

    fame = fame_record(hero_index);
    country = country_record(0);
    for (i = 0; i < 6; i++) {
        best = 6;
        bestval = 0xffff;
        for (j = 0; j < 7; j++) {
            if (i == j)
                continue;
            p = country_record(j);
            v = ((long)country[j + 0x0b] * *(int *)p) / 100;
            if (v < bestval) {
                bestval = v;
                best = j;
            }
        }
        if (abs_val(200 - fame[i + 6]) > rand_range(180 - country[9]) + 100
                && (hero_record_ptr[0x29] & 7) != i)
            country[2] = 7;
        else
            country[2] = best;
        country += 0x20;
    }
    bestval = 0;
    best = 0;
    for (j = 0; j < 6; j++) {
        p = country_record(j);
        v = (100 - country[j + 0x0b]) * *(unsigned *)p;
        if (v > bestval) {
            bestval = v;
            best = j;
        }
    }
    if (abs_val(200 - fame[i + 6]) > rand_range(50) + 100)
        country[2] = 7;
    else
        country[2] = best;
}

void _fastcall set_country_relation(unsigned char *p, int *q)
{
    if (p[2] == 7)
        p[3] = 3;
    else if (p[2] == 6)
        p[3] = 6;
    p[3] = (*q > *(int *)p) ? 4 : 5;
}

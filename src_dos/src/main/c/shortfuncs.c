/*
 * Recovered C source: short independent helpers (batch)
 *   parse_digits        image 0x0409F, 53 B
 *   map_edge            image 0x099BB, 54 B
 *   is_vowel            image 0x102E1, 49 B
 *   update_duel_value   image 0x11348, 47 B
 *   is_century_nonleap  image 0x15ADD, 56 B
 *
 * Data symbols:
 *   map_a928e   DS:0x928E (52x48 map/table)
 *   duel_side   DS:0xA1AC, duel_counter DS:0xA0A4, duel_value DS:0xA1B0
 *   cur_year    DS:0x734 (year)
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; all five codegen-match.
 */

extern unsigned char map_a928e[];
extern int duel_side;
extern unsigned char duel_counter;
extern int duel_value;
extern unsigned char cur_year;

unsigned _fastcall parse_digits(unsigned char **pp)
{
    unsigned n;
    unsigned d;
    n = 0;
    while ((d = **pp - '0') < 10) {
        n = n * 10 + d;
        (*pp)++;
    }
    return n;
}

int _fastcall map_edge(int x, int y)
{
    if (x == 0 || y == 0 || x == 0x33 || y == 0x2f)
        return (map_a928e[y * 0x34 + x] & 0x80) == 0;
    return 0;
}

int _fastcall is_vowel(char *p)
{
    char c;
    c = *p;
    if (c == 'a' || c == 'A' || c == 'e' || c == 'E' ||
        c == 'i' || c == 'I' || c == 'o' || c == 'O' ||
        c == 'u' || c == 'U')
        return 1;
    return 0;
}

void _fastcall update_duel_value(void)
{
    if (duel_side % 2 == 0)
        duel_value = (200 - duel_counter) / 20;
    else
        duel_value = duel_counter / 20;
}

int _fastcall is_century_nonleap(void)
{
    int y;
    y = cur_year + 1500;
    if (y % 4 == 0 && y % 100 == 0)
        return y % 400 != 0;
    return 0;
}

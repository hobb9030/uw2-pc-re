/*
 * Recovered C source: two more independent helpers (session 34 batch 8)
 *   fill_far   image 0x0D1B3, 34 B  fill count bytes through a far pointer
 *   check_range image 0x179BF, 21 B four-argument _fastcall predicate
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; both codegen-match.
 */

void _fastcall fill_far(int count, unsigned char value, char far *p)
{
    while (count != 0) {
        *p++ = value;
        count--;
    }
}

int _fastcall check_range(int a, int b, int c, int d)
{
    if (b >= 0x4b && b <= 0x5c)
        return 1;
    return 0;
}

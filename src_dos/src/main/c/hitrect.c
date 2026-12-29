/*
 * Recovered C source: hit rectangle origin from a position word
 *   set_hit_xy  image 0x0F584, 73 B
 *
 * Input: pointer p, position word at p+4.
 *   rem  = value % 0x34
 *   quot = value / 0x34
 *   hit_x = clamp(rem  - 6, 0, 0x27)
 *   hit_y = clamp(quot - 6, 0, 0x24)
 *
 * Data symbols:
 *   hit_x  DS:0xA069, hit_y DS:0xA06A (bytes)
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */

extern unsigned char hit_x, hit_y;

void _fastcall set_hit_xy(unsigned char *p)
{
    int v;
    int rem;
    int quot;

    v = *(int *)(p + 4);
    rem = v % 0x34;
    quot = v / 0x34;
    hit_x = hit_y = 0;
    if (rem > 6) {
        hit_x = rem - 6;
        if (hit_x > 0x27)
            hit_x = 0x27;
    }
    if (quot > 6) {
        hit_y = quot - 6;
        if (hit_y > 0x24)
            hit_y = 0x24;
    }
}

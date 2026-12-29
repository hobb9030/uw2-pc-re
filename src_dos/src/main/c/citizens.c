/*
 * Recovered C source: MAIN.EXE SEG0 citizens/visibility helpers
 *   is_night          image 0x05E9A, 21 B  (1 = night, 0 = day)
 *   is_outside_view   image 0x05F7E, 40 B  (1 = outside the 23x23 view)
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * is_night: day is 0x0C <= [DS:0x737] < 0x3C (tick of the day).
 * is_outside_view: outside when x < left || x >= left+23 ||
 *                  y < top || y >= top+23 (left/top at DS:0xE38/0xE3A).
 *
 * Verification: tools/ccheck.py against MAIN.EXE; both codegen-match.
 */

extern unsigned char time_tick;         /* DS:0x737 */

int _fastcall is_night(void)
{
    if (time_tick >= 0x0c && time_tick < 0x3c)
        return 0;
    return 1;
}

extern int view_left, view_top;         /* DS:0xE38, DS:0xE3A */

int _fastcall is_outside_view(int x, int y)
{
    if (x < view_left || x >= view_left + 0x17)
        return 1;
    if (y < view_top || y >= view_top + 0x17)
        return 1;
    return 0;
}

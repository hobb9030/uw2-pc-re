/*
 * Recovered C source: MAIN.EXE SEG0 band-colour setter
 *   set_bar_colors  image 0x0923F, 8 B
 *
 * `0x923F(2, 1)` sets the two band-colour words at DS:0xBF3A/DS:0xBF3C
 * (see notes/findings/port-screen.md: bar colours, not line spacing).
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */

extern int bar_colors[2];               /* DS:0xBF3A, 32-bit pair */

void _fastcall set_bar_colors(int a, int b)
{
    bar_colors[0] = a;
    bar_colors[1] = b;
}

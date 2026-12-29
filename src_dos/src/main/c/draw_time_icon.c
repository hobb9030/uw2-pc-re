/*
 * Recovered C source: MAIN.EXE time-of-day icon selection
 *   draw_time_icon  image 0x193FA, 67 B
 *
 * Returns 0 when the palette inversion flag is set or when time_tick is not
 * one of the four icon times; otherwise copies the matching palette icon
 * (DS:0xA8C2/0xA8F2/0xA922/0xA892) and returns 1.  The original source calls
 * copy_palette directly in each switch arm (the compiler emits lea bx,[icon]).
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */

extern void _fastcall FUN_1000_97bc(char *p);
extern unsigned char palette_invert;
extern unsigned char time_tick;
extern char icon_a8c2[];
extern char icon_a8f2[];
extern char icon_a922[];
extern char icon_a892[];

int _fastcall draw_time_icon(void)
{
    if (palette_invert)
        return 0;
    switch (time_tick) {
    case 0x0c:
        FUN_1000_97bc(icon_a8c2);
        break;
    case 0x18:
        FUN_1000_97bc(icon_a8f2);
        break;
    case 0x30:
        FUN_1000_97bc(icon_a922);
        break;
    case 0x3c:
        FUN_1000_97bc(icon_a892);
        break;
    default:
        return 0;
    }
    return 1;
}

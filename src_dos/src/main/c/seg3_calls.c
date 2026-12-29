/*
 * Recovered C source: MAIN.EXE SEG3 call wrappers
 *   fill_center        image 0x2EDB0, 29 B  fill (32, 16, 26 cols, 88 px, colour 7)
 *   trim_hero_stat     image 0x31387, 28 B  hero record +0x1B -= min(byte, 0x1E); return 1
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * The dialog panel helpers (print_panel_marker 0x32151, fill_panel 0x3215B and
 * set_panel_bounds 0x32178) live in panel_text.c: their near calls require one
 * translation unit, and MSC's compiler state for that unit must not include
 * these two unrelated wrappers.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; both codegen-match.
 */

extern void FUN_1000_0906(int x, int y, int w, int h, int color);
extern void _fastcall FUN_1000_41c7(char *p);
extern unsigned _fastcall min(unsigned a, unsigned b);

extern char *hero_record_ptr;           /* DS:0xC70E */
extern char *panel_record_ptr;          /* DS:0xBC78 */
extern char panel_marker_string[];      /* DS:0xBC98 */

void _fastcall fill_center(void)
{
    FUN_1000_0906(0x20, 0x10, 0x1a, 0x58, 7);
}

int _fastcall trim_hero_stat(void)
{
    char *p = hero_record_ptr;

    p[0x1b] -= (unsigned char)min((unsigned char)p[0x1b], 0x1e);
    return 1;
}

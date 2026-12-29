/*
 * Recovered C source: display menu wrapper (session 34 batch 11)
 *   menu_display image 0x20CAE, 52 B
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */

extern int list_count;
extern int _fastcall max_name_length(char **names);
extern char _fastcall FUN_2000_3e31(int col, int y, unsigned char items,
                                    char **names, int arg5);

int _fastcall menu_display(int y, int items, char **names)
{
    list_count = items;
    return FUN_2000_3e31(0x4a - max_name_length(names), y,
                         (unsigned char)items, names, 1);
}

/*
 * Recovered C source: MAIN.EXE SEG0 menu option printer
 *   menu_print  image 0x0B12A, 81 B
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Memory model: medium (/AM) — code is far, data (including strings and the
 * pointer in menu_ptr) is near.  This was proven by compiling a function with
 * string literals and a data pointer: /AM gives 81 B matching the image, while
 * /AH and /AL give far pointers (4 B) and a 120 B function.
 *
 * Data symbols:
 *   menu_ptr          DS:0x0A03C, near pointer to the current menu struct
 *   text_static_color DS:0x08800, static text color (set to 7 here)
 *   FUN_1000_4977     image 0x04977, printf-like message formatter
 *
 * Verification: tools/ccheck.py; menu_print is codegen-match, with all three
 * calls and all ten data references resolved (six string literals + three
 * menu_ptr loads + text_static_color).
 */

struct menu {
    char pad0[12];
    unsigned char flags;
};

extern struct menu *menu_ptr;
extern char text_static_color;
extern int FUN_1000_4977(char *s, ...);

void menu_print(void)
{
    if (menu_ptr->flags & 8)
        FUN_1000_4977(" Flee  ");
    else
        FUN_1000_4977(" Fight ");
    if (menu_ptr->flags & 4)
        FUN_1000_4977(" Pack  ");
    else
        FUN_1000_4977(" Fanout");
    if (menu_ptr->flags & 1)
        FUN_1000_4977(" Chase ");
    else
        FUN_1000_4977(" Defend");
    text_static_color = 7;
}

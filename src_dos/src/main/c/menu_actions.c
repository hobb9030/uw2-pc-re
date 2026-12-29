/*
 * Recovered C source: MAIN.EXE SEG0 menu action handlers
 *   menu_action_307  image 0x0B5C1, 41 B
 *   menu_item_info   image 0x0B5EA, 8 B
 *   menu_action_308  image 0x0B5F2, 46 B
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * The functions are entries of a menu-handler table in near data (far pointers
 * at image 0x3F7EA..): 0xB5AA, 0xB5C1, 0xB5EA, 0xB5F2 follow the main menu
 * handler 0xB17B.  All calls in these three handlers go to other modules or
 * far segments, so no same-module helper needs to be in this file.
 *
 * Verification: tools/ccheck.py against MAIN.EXE:
 *   menu_action_307  codegen-match (5 call fixups)
 *   menu_item_info   codegen-match (1 call fixup)
 *   menu_action_308  codegen-match (6 call fixups)
 */

extern void FUN_1000_c1a8(void);       /* SEG0:0x0C1A8 */
extern void FUN_4000_3d36(int id);     /* SEG3:0x03D36; called with IDs 0x305/0x307/0x308 */
extern int FUN_1000_bb68(void);        /* SEG0:0x0BB68 */
extern void FUN_1000_e3a4(void);       /* SEG0:0x0E3A4 */
extern void FUN_3000_a31b(void);       /* SEG2:0x0A31B, "Info - Item" screen */

int menu_action_307(void)
{
    FUN_1000_c1a8();
    FUN_4000_3d36(0x307);
    if (FUN_1000_bb68() != 0) {
        FUN_1000_c1a8();
        return 1;
    }
    FUN_1000_c1a8();
    return 0;
}

int menu_item_info(void)
{
    FUN_3000_a31b();
    return 0;
}

int menu_action_308(void)
{
    FUN_1000_c1a8();
    FUN_4000_3d36(0x308);
    if (FUN_1000_bb68() != 0) {
        FUN_1000_c1a8();
        FUN_1000_e3a4();
        return 1;
    }
    FUN_1000_c1a8();
    return 0;
}

/*
 * Recovered C source: MAIN.EXE image 0x0A13F, 46 B
 *   menu_check_9c4e
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * If the current menu record is active (entry_active), loads the handle
 * word_e0e through 0x642F and calls 0xE8C8 when the far byte indexed by
 * menu_ptr[4] in DS:0x9C4E has bit 0x80.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern int _fastcall entry_active(char *p);
extern int word_e0e;
extern int _fastcall FUN_4000_642f(int handle);
extern unsigned char far *far_ptr_9c4e;
extern void FUN_1000_e8c8(void);
extern char *menu_ptr;
void _fastcall menu_check_9c4e(void)
{
    if (entry_active(menu_ptr)) {
        FUN_4000_642f(word_e0e);
        if (far_ptr_9c4e[*(unsigned short *)(menu_ptr + 4)] & 0x80)
            FUN_1000_e8c8();
    }
}

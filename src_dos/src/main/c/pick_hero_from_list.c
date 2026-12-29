/*
 * Recovered C source: MAIN.EXE image 0x1D3A9, 35 B
 *   pick_hero_from_list
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Builds the hero+crew list (0x2BD2), runs the common list 0x86 and maps the
 * returned list position through index_array.  Returns 0xFF on cancel.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern int _fastcall FUN_2000_2bd2(void);
extern int _fastcall FUN_2000_5544(int a, int b);
extern unsigned short index_array[];
unsigned char _fastcall pick_hero_from_list(void)
{
    int n;
    int i;
    n = FUN_2000_2bd2();
    i = FUN_2000_5544(0x86, n);
    if (i == -1)
        return 0xff;
    return (unsigned char)index_array[i];
}

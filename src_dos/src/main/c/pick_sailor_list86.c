/*
 * Recovered C source: MAIN.EXE image 0x270B7, 43 B
 *   pick_sailor_list86
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Runs the common list 0x86 with the given count and maps the result through
 * index_array; 0xFF on cancel.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern void _fastcall FUN_2000_b1f6(void);
extern int _fastcall FUN_2000_5544(int a, int b);
extern unsigned short index_array[];
unsigned char _fastcall pick_sailor_list86(int a)
{
    int i;
    FUN_2000_b1f6();
    i = FUN_2000_5544(0x86, a);
    if (i == -1)
        return 0xff;
    return (unsigned char)index_array[i];
}

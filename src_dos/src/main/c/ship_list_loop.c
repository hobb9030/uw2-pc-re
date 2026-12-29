/*
 * Recovered C source: MAIN.EXE image 0x0AC13, 53 B
 *   ship_list_loop
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Loops over the common list type 6, drawing each selected ship with 0xC515
 * and waiting with 0x7690 until the list returns -1.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern int _fastcall FUN_2000_2bd2(void);
extern int _fastcall FUN_2000_5544(int a, int b);
extern void _fastcall FUN_2000_c515(unsigned char a, int b, int c);
extern void FUN_1000_7690(void);
extern unsigned short index_array[];
void _fastcall ship_list_loop(void)
{
    int n;
    int i;
    n = FUN_2000_2bd2();
    do {
        i = FUN_2000_5544(6, n);
        FUN_1000_7690();
        if (i == -1)
            break;
        FUN_2000_c515((unsigned char)index_array[i], 6, 1);
    } while (1);
}

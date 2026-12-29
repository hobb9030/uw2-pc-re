/*
 * Recovered C source: MAIN.EXE flag bit string display
 *   show_flag_bits  image 0x320F2, 95 B
 *
 * Positions text at y, prints the ESC C0 ESC B7 prefix and "%6d:" with the
 * word at DS:0x614, then prints one character ("1"/"0") for each of the 16
 * bits of the flags word from bit 15 down to bit 0.  The bit variable must be
 * unsigned so the compiler emits shr (not sar).  It finishes by waiting and
 * printing the blank string at DS:0xBC00.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

extern void _fastcall FUN_1000_44ce(int x, int y);
extern void _fastcall FUN_1000_41c7(char *p);
extern int FUN_1000_4977(char *fmt, ...);
extern void FUN_2000_4278(void);
extern int word_614;
extern char str_bbf0[];
extern char str_bbf7[];
extern char str_bbfc[];
extern char str_bbfe[];
extern char str_bc00[];

void _fastcall show_flag_bits(int flags, int y)
{
    unsigned bit;

    FUN_1000_44ce(0, y);
    FUN_1000_41c7(str_bbf0);
    FUN_1000_4977(str_bbf7, word_614);
    for (bit = 0x8000; bit; bit >>= 1) {
        if (flags & bit)
            FUN_1000_41c7(str_bbfc);
        else
            FUN_1000_41c7(str_bbfe);
    }
    FUN_2000_4278();
    FUN_1000_44ce(0, y);
    FUN_1000_41c7(str_bc00);
}

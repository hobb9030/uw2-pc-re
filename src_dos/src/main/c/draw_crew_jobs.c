/*
 * Recovered C source: MAIN.EXE crew job labels
 *   draw_crew_jobs  image 0x1EA6D, 72 B
 *
 * Creates the small crew form and prints the three job labels
 * "First Mate", "Bookkeeper" and "Chief Navigator" at text_left columns
 * and y = 0x88, 0xA0, 0xB2.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

extern void _fastcall FUN_1000_756c(int col, int y, int w, int h, int style);
extern void _fastcall FUN_1000_41c7(char *p);
extern void _fastcall FUN_1000_44ce(int x, int y);
extern int text_left;
extern char str_ad84[];
extern char str_ad9b[];
extern char str_adb2[];

void _fastcall draw_crew_jobs(void)
{
    FUN_1000_756c(0x12, 0x60, 0x23, 0x60, 1);
    FUN_1000_41c7(str_ad84);
    FUN_1000_44ce(text_left, 0x88);
    FUN_1000_41c7(str_ad9b);
    FUN_1000_44ce(text_left, 0xa0);
    FUN_1000_41c7(str_adb2);
}

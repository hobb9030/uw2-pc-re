/*
 * Recovered C source: MAIN.EXE COLONY.DAT open wrapper
 *   open_colony_file  image 0x34D3E, 18 B
 *
 * Calls the stub/guard at 0x357B6, opens C:COLONY.DAT through the file-open
 * helper FUN_2000_5a8e (segment 0x0FC4:0x5E4E), and stores the handle in
 * word_c0b6 (DS:0xC0B6).
 *
 * Data symbols:
 *   str_bf4       DS:0xBF4  "C:COLONY.DAT"
 *   word_c0b6     DS:0xC0B6 handle used by the colony record readers
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

extern void FUN_4000_57b6(void);
extern int _fastcall FUN_2000_5a8e(char *name);
extern int word_c0b6;
extern char str_bf4[];

void _fastcall open_colony_file(void)
{
    FUN_4000_57b6();
    word_c0b6 = FUN_2000_5a8e(str_bf4);
}

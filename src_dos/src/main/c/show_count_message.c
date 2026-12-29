/*
 * Recovered C source: MAIN.EXE count message wrapper
 *   show_count_message  image 0x2A8B3, 53 B
 *
 * Shows a short window/message (0x1C9), then prints message 0x1D1 + low byte
 * of the first argument, then the format string at DS:0xB6D3 (" is %u.")
 * with the second argument, and finally calls the shared wait helper.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

extern void FUN_1000_7cc9(int n);
extern void FUN_4000_3d36(int n);
extern int FUN_1000_4977(char *fmt, ...);
extern void FUN_2000_4278(void);

void _fastcall show_count_message(int a, int b)
{
    FUN_1000_7cc9(0x1c9);
    FUN_4000_3d36((unsigned char)a + 0x1d1);
    FUN_1000_4977((char *)0xb6d3, b);
    FUN_2000_4278();
}

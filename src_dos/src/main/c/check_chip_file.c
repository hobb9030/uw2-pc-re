/*
 * Recovered C source: MAIN.EXE CHIP_NO.DAT port check
 *   check_chip_file  image 0x2D5F9, 67 B
 *
 * Opens C:CHIP_NO.DAT (DS:0xBE6), reads 0x64 bytes into a local buffer,
 * closes the handle, and returns 1 when buf[current_port] == 2.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

extern int _fastcall FUN_2000_5a8e(char *name);
extern int FUN_1000_0044(int handle, char *buf, int count);
extern void FUN_1000_0030(int handle);
extern unsigned char current_port;
extern char str_be6[];

int _fastcall check_chip_file(void)
{
    char buf[0x64];
    int h;

    h = FUN_2000_5a8e(str_be6);
    FUN_1000_0044(h, buf, 0x64);
    FUN_1000_0030(h);
    return buf[current_port] == 2;
}

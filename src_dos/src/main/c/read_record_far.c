/*
 * Recovered C source: MAIN.EXE far-buffer record read helper
 *   read_record_far  image 0x357E7, 48 B
 *
 * Seeks handle a to offset c (origin 0) and reads b bytes into the far
 * buffer d through FUN_1000_005b.  The 49-byte extent in functions-reloc
 * includes one trailing 0x00 padding byte after the final retf 8.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

extern void FUN_1000_00aa(int handle, long offset, int origin);
extern void FUN_1000_005b(int handle, int seg, int off, int count);

void _fastcall read_record_far(int a, int b, char far *d, long c)
{
    FUN_1000_00aa(a, c, 0);
    FUN_1000_005b(a, (int)((unsigned long)d >> 16), (int)d, b);
}

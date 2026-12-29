/*
 * Recovered C source: MAIN.EXE read-record helper (FUN_4000_57b9)
 *   read_record_data  image 0x357B9, 46 B
 *
 * Seeks the file handle a to offset d (origin 0) and reads b bytes into the
 * buffer c through FUN_1000_0044.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

extern void FUN_1000_00aa(int handle, long offset, int origin);
extern int FUN_1000_0044(int handle, void *buf, int count);

void _fastcall read_record_data(int a, void *c, int b, long d)
{
    FUN_1000_00aa(a, d, 0);
    FUN_1000_0044(a, c, b);
}

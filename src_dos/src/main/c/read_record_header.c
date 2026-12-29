/*
 * Recovered C source: MAIN.EXE record-header read helper
 *   read_record_header  image 0x3594B, 47 B
 *
 * Seeks to offset 0x10 from the start of handle, reads 0x100 bytes into the
 * supplied buffer, and returns the buffer pointer.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

extern void FUN_1000_00aa(int handle, long offset, int origin);
extern int FUN_1000_0044(int handle, void *buf, int count);

void * _fastcall read_record_header(int handle, void *buf)
{
    FUN_1000_00aa(handle, 0x10L, 0);
    FUN_1000_0044(handle, buf, 0x100);
    return buf;
}

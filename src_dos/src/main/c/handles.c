/*
 * Recovered C source: MAIN.EXE resource-handle cleanup
 *   close_handles  image 0x15BAC, 51 B
 *
 * Calls the cdecl resource close helper at image 0x30 for five handles in the
 * order DS:0x5DA, 0x5D8, 0x5DC, 0x5DE, 0x5E0.  The handle at 0x5DA is the
 * KAO archive handle (notes/findings/kao-format.md), 0x5D8 is used by the
 * start menu; the others are the remaining resource handles.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */

extern int handle_5d8, handle_5da, handle_5dc, handle_5de, handle_5e0;
extern void FUN_1000_0030(int handle);

void _fastcall close_handles(void)
{
    FUN_1000_0030(handle_5da);
    FUN_1000_0030(handle_5d8);
    FUN_1000_0030(handle_5dc);
    FUN_1000_0030(handle_5de);
    FUN_1000_0030(handle_5e0);
}

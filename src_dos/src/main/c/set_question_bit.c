/*
 * Recovered C source: MAIN.EXE yes/no question bit setter
 *   set_question_bit  image 0x328DE, 71 B
 *
 * Asks the shared yes/no question (FUN_2000_4169) and sets or clears the
 * selected bit in the byte array pointed to by DS:0x610.  The clear arm uses
 * the source expression `~1 << (n & 7)`, which is what the target's
 * `mov al,0xfe; shl al,cl` encodes.
 *
 * Data symbols:
 *   ptr_610  DS:0x610  near pointer to the bit array
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

extern int FUN_2000_4169(void);
extern unsigned char *ptr_610;

void _fastcall set_question_bit(unsigned char n)
{
    if (FUN_2000_4169())
        ptr_610[n >> 3] |= 1 << (n & 7);
    else
        ptr_610[n >> 3] &= ~1 << (n & 7);
}

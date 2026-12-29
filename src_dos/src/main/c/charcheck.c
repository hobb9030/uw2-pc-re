/*
 * Recovered C source: MAIN.EXE SEG2 character test
 *   check_gt_60  image 0x2D71A, 11 B  (AL > 0x60)
 *
 * `_fastcall` with a byte argument in AL; returns 1 when greater than 0x60.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */

int _fastcall check_gt_60(unsigned char c)
{
    if (c > 0x60)
        return 1;
    return 0;
}

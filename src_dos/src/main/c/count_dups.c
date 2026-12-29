/*
 * Recovered C source: MAIN.EXE duplicate-pair counter for a 5-byte array
 *   count_dups  image 0x2FA67, 44 B
 *
 * Counts equal byte pairs for 0 <= i < 4 and i < j < 5.  The inner loop is
 * written as `for (j = i; ++j < 5; )` so MSC pre-increments j and keeps the
 * target's compact register loop.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

int _fastcall count_dups(unsigned char *p)
{
    int i, j, n;

    n = 0;
    for (i = 0; i < 4; i++)
        for (j = i; ++j < 5; )
            if (p[j] == p[i])
                n++;
    return n;
}

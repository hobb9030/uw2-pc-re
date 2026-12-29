/*
 * Recovered C source: MAIN.EXE byte sum with a flag
 *   sum_bytes_with_flag  image 0x2EED0, 60 B
 *
 * Sums n bytes at p; if any byte is 1 the flag is set and, while the sum is
 * at most 11, 10 is added before returning.  The initialization order
 * i = 0; sum = 0; flag = 0 with a while loop reproduces the target register
 * zeroing order (sum/DX first, then i/SI, then flag/bp-2).
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */

int _fastcall sum_bytes_with_flag(int n, unsigned char *p)
{
    int i;
    int sum;
    int flag;

    i = 0;
    sum = 0;
    flag = 0;
    while (i < n) {
        if (p[i] == 1)
            flag = 1;
        sum += p[i];
        i++;
    }
    if (flag && sum <= 0x0b)
        sum += 0x0a;
    return sum;
}

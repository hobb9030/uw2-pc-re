/*
 * Recovered C source: MAIN.EXE image 0x17E0F, 70 B
 *   update_ship_condition
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


void _fastcall update_ship_condition(unsigned char *p)
{
    int i;
    int sum;
    unsigned char *q;
    sum = 0;
    q = p + 0x2b;
    for (i = 0; i < 10; i++) {
        if ((q[8] & 0x30) == 0x10)
            sum += q[2];
        q += 9;
    }
    p[0x28] = (unsigned char)((sum + 4) / 5);
    if (sum == 0)
        p[0x29] &= 0xfe;
}

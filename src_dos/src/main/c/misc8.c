/*
 * Recovered C source: type/flag setter (session 34 batch 10)
 *   set_record_type  image 0x1921E, 43 B
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */

void _fastcall set_record_type(int a, unsigned char *q, unsigned *p, unsigned char c)
{
    q[0x13] = (q[0x13] & 0xf8) | c;
    if (*p < 0x96 && a > 0x29)
        q[0x13] |= 8;
}

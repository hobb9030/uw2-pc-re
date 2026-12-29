/*
 * Recovered C source: MAIN.EXE SEG1 record flag setter
 *   set_field_13  image 0x19249, 11 B
 *
 * Sets bits 1 and 2 and clears bits 0 and 3 of byte +0x13 of the record
 * pointed to by BX: p[0x13] = (p[0x13] & 0xF6) | 6.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */

void _fastcall set_field_13(char *p)
{
    p[0x13] = (p[0x13] & 0xf6) | 6;
}

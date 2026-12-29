/*
 * Recovered C source: MAIN.EXE image 0x23938, 52 B
 *   set_object_pos
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Computes x = table_b378[idx*3] + x and y = table_b378[idx*3+1] + y into
 * DS:0xBF76/0xBF77; returns 1 when both coordinates are below 0x48.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern unsigned char table_b378[];
extern unsigned char byte_bf76;
extern unsigned char byte_bf77;
int _fastcall set_object_pos(unsigned char x, unsigned char y, unsigned char idx)
{
    byte_bf76 = table_b378[idx * 3] + x;
    byte_bf77 = table_b378[idx * 3 + 1] + y;
    if (byte_bf76 < 0x48 && byte_bf77 < 0x48)
        return 1;
    return 0;
}

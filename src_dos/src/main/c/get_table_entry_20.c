/*
 * Recovered C source: MAIN.EXE image 0x3611A, 30 B
 *   get_table_entry_20
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern unsigned char table_c0d6[];
unsigned char * _fastcall get_table_entry_20(int index)
{
    if (index < 0 || index >= 0x14)
        return 0;
    return table_c0d6 + index * 7;
}

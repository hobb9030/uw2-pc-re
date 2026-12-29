/*
 * Recovered C source: MAIN.EXE image 0x3614C, 42 B
 *   find_free_c0d6
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Scans the 0x14 seven-byte records at DS:0xC0D6 and returns the first one
 * whose byte 0 is 0xFF, or NULL.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern unsigned char table_c0d6[];
unsigned char * _fastcall find_free_c0d6(void)
{
    unsigned char *p;
    unsigned char i;
    for (i = 0, p = table_c0d6; i < 0x14; i++, p += 7) {
        if (*p == 0xff)
            return p;
    }
    return 0;
}

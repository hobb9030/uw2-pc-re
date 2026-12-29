/*
 * Recovered C source: MAIN.EXE SEG3 small helpers
 *   bucket13        image 0x2F0B4, 19 B  min(10, (x % 13) + 1)
 *   index_from_ptr  image 0x36138, 20 B  index of a pointer in the 7-byte table
 *
 * Calling convention: `_fastcall`.
 * index_from_ptr uses the table symbol at DS:0xC0D6 (extern char[]), so the
 * subtraction becomes `sub ax,0xC0D6` with a fixup; with a cast constant MSC
 * rewrites it to `add ax,0x3F2A`.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; both codegen-match.
 */

unsigned char _fastcall bucket13(unsigned char x)
{
    unsigned char r = x % 13 + 1;

    return r > 10 ? 10 : r;
}

extern char table_c0d6[];               /* DS:0xC0D6, 7-byte records */

int _fastcall index_from_ptr(char *p)
{
    if (p != 0)
        return (p - table_c0d6) / 7;
    return -1;
}

/*
 * Recovered C source: fixed near-data buffer copy
 *   copy_10_bytes  image 0x0E04E, 38 B  copy 10 bytes DS:0xA180 -> DS:0xA040
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Data symbols:
 *   buf_a040  DS:0xA040, 10-byte destination
 *   buf_a180  DS:0xA180, 10-byte source
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */

extern unsigned char buf_a040[10];
extern unsigned char buf_a180[10];

void _fastcall copy_10_bytes(void)
{
    unsigned char i;
    unsigned char *d = buf_a040;
    unsigned char *s = buf_a180;
    for (i = 0; i < 10; i++)
        *d++ = *s++;
}

extern char *menu_ptr;

unsigned char _fastcall count_changes(void)
{
    unsigned char cur = ((unsigned char *)menu_ptr)[0xa];
    unsigned char *p = buf_a180;
    unsigned char count = 0;
    unsigned char i = 0;

    while (*p < 6) {
        if (i >= 10)
            break;
        if (cur != *p)
            count++;
        p++;
        cur = p[-1];
        i++;
    }
    return count;
}

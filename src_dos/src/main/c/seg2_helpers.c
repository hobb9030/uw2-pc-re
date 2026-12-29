/*
 * Recovered C source: MAIN.EXE SEG2 small record helpers
 *   same_key    image 0x232D6, 26 B  compare two 4-byte keys
 *   has_goods   image 0x25170, 26 B  any of the five slots (+0x16..+0x1A) not 0xFF
 *
 * Calling convention: `_fastcall` (pointers in BX and AX).
 * has_goods needs the unsigned-char comparison: with a signed char the
 * compiler promotes to int and emits `cmp ax,0x00FF` (29 B), not the image's
 * `cmp byte [..],0xFF` (26 B).
 *
 * Verification: tools/ccheck.py against MAIN.EXE; both codegen-match.
 */

int _fastcall same_key(char *a, char *b)
{
    int r = 0;

    if (*(unsigned short *)a == *(unsigned short *)b
        && *(unsigned short *)(a + 2) == *(unsigned short *)(b + 2))
        r = 1;
    return r;
}

int _fastcall has_goods(char *p)
{
    int i;

    for (i = 0; i < 5; i++)
        if ((unsigned char)p[0x16 + i] != 0xff)
            return 1;
    return 0;
}

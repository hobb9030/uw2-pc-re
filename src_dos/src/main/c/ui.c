/*
 * Recovered C source: MAIN.EXE SEG0 small UI/geometry helpers
 *   field_14         image 0x0D1D5, 12 B  byte [(*pp) + i + 0x14]
 *   entry_active     image 0x0D2E4, 30 B  record predicate
 *   field_nibble     image 0x0D3D3,  8 B  high nibble of byte [p+0x0D]
 *   ptr_9c62         image 0x0D3DB, 19 B  0x9c62 - ((nibble & 1) << 3)
 *   ptr_9c5a         image 0x0D3EE, 15 B  0x9c5a + ((nibble & 1) << 3)
 *   in_rect_52x48    image 0x0D48A, 25 B  0 <= x < 0x34 and 0 <= y < 0x30
 *   FUN_1000_d4f2    image 0x0D4F2, 65 B  field_14/0x4B54 damage helper
 *   check_ge_50      image 0x0D533, 12 B  x >= 0x32
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Calling convention: `_fastcall` (pointer in BX; word arguments in AX, DX;
 * char in AL).  ptr_9c62/ptr_9c5a call field_nibble in the same module
 * (push cs; call near), so all three are recovered in this file.  ptr_9c5a
 * returns a pointer (the base 0x9c5a is pointer arithmetic, not an int
 * constant, which is what makes MSC emit `add ax,0x9c5a`).
 *
 * entry_active: a record is active when the pointer at p+2 is non-null, the
 * word at *q is non-zero, byte q[2] is non-zero and p[0xC] has no 0x40 bit.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; all eight codegen-match.
 */

unsigned char _fastcall field_14(char **pp, unsigned char i)
{
    return (unsigned char)(*pp)[i + 0x14];
}

int _fastcall entry_active(char *p)
{
    char *q = *(char **)(p + 2);
    if (*(unsigned short *)q != 0 && q[2] != 0 && (p[0xc] & 0x40) == 0)
        return 1;
    return 0;
}

unsigned char _fastcall field_nibble(char *p)
{
    return (unsigned char)p[0x0d] >> 4;
}

int _fastcall ptr_9c62(char *p)
{
    return 0x9c62 - ((field_nibble(p) & 1) << 3);
}

char * _fastcall ptr_9c5a(char *p)
{
    return (char *)0x9c5a + ((field_nibble(p) & 1) << 3);
}

int _fastcall in_rect_52x48(int x, int y)
{
    if (x >= 0 && x < 0x34 && y >= 0 && y < 0x30)
        return 1;
    return 0;
}

extern int _fastcall FUN_1000_4b54(int a, int b);

int _fastcall FUN_1000_d4f2(char **pp)
{
    unsigned t;
    t = (unsigned char)pp[1][4] * field_14(pp, 1) / 200;
    return FUN_1000_4b54(100, (unsigned char)(*pp)[0x1c] * t / 15 + t);
}

int _fastcall check_ge_50(unsigned x)
{
    return x >= 0x32;
}

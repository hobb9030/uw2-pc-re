/*
 * Recovered C source: small independent helpers (session 34 batch 7)
 *   calc_rating   image 0x112C4, 27 B  p[0x19]/2 + p[0x19]*p[0x1d]/50
 *   check_type6   image 0x1797F, 26 B  _pascal (public CHECK_TYPE6): type & 7 == 6
 *   hash_xy       image 0x22BE0, 22 B  (x + y) % 255
 *   const_one     image 0x311CC,  4 B  return 1
 *   dec_c1c0_27   image 0x3426F, 23 B  if (*ptr[0x27]) -- then return it
 *   set_rect      image 0x3556A, 31 B  rect_table[i] = (x, x+16, y, y+16)
 *   reset_c785    image 0x35818, 15 B  clear byte 0xC785/0xC77A and word 0xC0BC
 *   set_bd9a      image 0x363F8,  4 B  word 0xBD9A = arg
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Calling conventions: most are `_fastcall` (OMF public `@name`); check_type6
 * is `_pascal` with one stack argument (callee-clean `retf 2`) and therefore
 * has the uppercase public `CHECK_TYPE6` in the manifest.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; all eight codegen-match.
 */


struct rect { int x1, x2, y1, y2; };
extern struct rect rect_table[];
extern unsigned char byte_c785, byte_c77a;
extern int word_c0bc;
extern int word_bd9a;
extern unsigned char *ptr_c1c0;

int _fastcall hash_xy(unsigned x, unsigned y)
{
    return (x + y) % 0xff;
}

void _fastcall set_rect(unsigned i, int x, int y)
{
    rect_table[i].x1 = x;
    rect_table[i].x2 = x + 0x10;
    rect_table[i].y1 = y;
    rect_table[i].y2 = y + 0x10;
}

void _fastcall reset_c785(void)
{
    byte_c785 = 0;
    byte_c77a = 0;
    word_c0bc = 0;
}

void _fastcall set_bd9a(int v)
{
    word_bd9a = v;
}

unsigned _fastcall dec_c1c0_27(void)
{
    if (ptr_c1c0[0x27] != 0)
        ptr_c1c0[0x27]--;
    return ptr_c1c0[0x27];
}

int _fastcall const_one(void)
{
    return 1;
}

int _fastcall calc_rating(unsigned char *p)
{
    return p[0x19] / 2 + p[0x19] * p[0x1d] / 50;
}

int _pascal check_type6(char *p)
{
    return (p[0x13] & 7) == 6;
}

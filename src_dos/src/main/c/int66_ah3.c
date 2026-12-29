/*
 * Recovered C source: MAIN.EXE image 0x095F7, 47 B
 *   int66_ah3
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Driver int 0x66, AH=3, returns non-zero when word_5e6 is enabled and the
 * low byte of the returned AX is non-zero.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


union regs {
    struct { int ax, bx, cx, dx, si, di, cflag; } x;
    struct { unsigned char al, ah, bl, bh, cl, ch, dl, dh; } h;
};
extern int _int86(int intno, union regs *inregs, union regs *outregs);
extern int word_5e6;
int _fastcall int66_ah3(void)
{
    union regs r;
    if (word_5e6 == 0)
        return 0;
    r.h.ah = 3;
    return ((unsigned)_int86(0x66, &r, &r) & 0xff) != 0;
}

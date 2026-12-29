/*
 * Recovered C source: MAIN.EXE image 0x095A9, 39 B
 *   int66_ah4
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Driver int 0x66, AH=4, input AL=a, when word_5e6 is enabled.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


union regs {
    struct { int ax, bx, cx, dx, si, di, cflag; } x;
    struct { unsigned char al, ah, bl, bh, cl, ch, dl, dh; } h;
};
extern int _int86(int intno, union regs *inregs, union regs *outregs);
extern int word_5e6;
void _fastcall int66_ah4(unsigned char a)
{
    if (word_5e6 != 0) {
        union regs r;
        r.h.ah = 4;
        r.h.al = a;
        _int86(0x66, &r, &r);
    }
}

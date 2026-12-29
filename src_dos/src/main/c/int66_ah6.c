/*
 * Recovered C source: MAIN.EXE image 0x096C2, 50 B
 *   int66_ah6
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Driver int 0x66, AH=6 with DL=a, when word_5e6 is enabled and DS:0xE28
 * bit 3 is set.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


union regs {
    struct { int ax, bx, cx, dx, si, di, cflag; } x;
    struct { unsigned char al, ah, bl, bh, cl, ch, dl, dh; } h;
};
extern int _int86(int intno, union regs *inregs, union regs *outregs);
extern int word_5e6;
extern unsigned char byte_e28;
void _fastcall int66_ah6(unsigned char a)
{
    if (word_5e6 != 0 && (byte_e28 & 8)) {
        union regs r;
        r.h.al = 0;
        r.h.dl = a;
        r.h.ah = 6;
        _int86(0x66, &r, &r);
    }
}

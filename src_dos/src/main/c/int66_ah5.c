/*
 * Recovered C source: MAIN.EXE image 0x09626, 60 B
 *   int66_ah5
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Fills the segment registers with 0x36DA, then driver int 0x66x, AH=5,
 * DX=(int)p and AL=0, when word_5e6 is enabled.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


union regs {
    struct { int ax, bx, cx, dx, si, di, cflag; } x;
    struct { unsigned char al, ah, bl, bh, cl, ch, dl, dh; } h;
};
struct sregs { unsigned es, cs, ss, ds; };
extern int _int86x(int intno, union regs *inregs, union regs *outregs,
                   struct sregs *segregs);
extern int word_5e6;
extern void FUN_1000_36da(struct sregs *s);
void _fastcall int66_ah5(char *p)
{
    union regs r;
    struct sregs s;
    if (word_5e6 != 0) {
        FUN_1000_36da(&s);
        r.h.al = 0;
        r.x.dx = (int)p;
        r.h.ah = 5;
        _int86x(0x66, &r, &r, &s);
    }
}

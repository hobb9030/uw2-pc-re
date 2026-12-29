/*
 * Recovered C source: MAIN.EXE SEG0 utility cluster
 *   str_copy   image 0x04AF0, 24 B
 *   str_cat    image 0x04B08, 32 B
 *   str_len    image 0x04B28, 15 B
 *   toupper    image 0x04B37, 23 B
 *   abs_val    image 0x04B4E,  6 B
 *   min        image 0x04B54,  7 B
 *   max        image 0x04B5B, 11 B
 *   rand       image 0x04B66, 40 B  (the game's PRNG)
 *   rand_range image 0x04B98, 26 B
 *   sign       image 0x04BB2, 17 B
 *   set_mouse_bounds image 0x04BC4, 87 B  INT 33h funcs 7/8 (mouse range)
 *   mouse_init       image 0x04C1B, 136 B  INT 21h 3533h + mouse reset
 *   mouse_show       image 0x04CA3, 24 B  cursor nesting counter ++
 *   mouse_hide       image 0x04CBB, 19 B  cursor nesting counter --
 *   mouse_set_xy     image 0x04D18, 49 B  INT 33h func 4 (set cursor position)
 *   (mouse_get_xy 0x04CCE, 74 B, remains unrecovered: C gives 72 B because
 *    MSC loads mouse_offset before r.x.cx/r.x.dx)
 *   left_button      image 0x04D49, 55 B  INT 33h func 3, bit 0
 *   right_button     image 0x04D80, 55 B  INT 33h func 3, bit 1
 *   mouse_get_delta  image 0x04DB7, 63 B  INT 33h func 0Bh (motion counters)
 *   mouse_set_event_mask image 0x04DF6, 46 B  INT 33h func 0Fh
 *   mouse_driver_config  image 0x04E24, 41 B  config + mouse_offset
 *   mouse_clicked    image 0x04E52, 20 B  left || right
 *   mouse_status     image 0x04E66, 41 B  0x80 | LMB | RMB (the inventory extent
 *                                          50 also covers the separate 9-byte
 *                                          loop at 0x04E8F, not in this pass)
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Calling convention: these functions are `_fastcall` (the compiled OMF
 * publics are `@name`): word arguments arrive in AX (second in DX), pointer
 * arguments in BX.  The attribute is placed after the return type, e.g.
 * `char * _fastcall str_copy(...)`.
 *
 * Names: the MSC 6.00A compiler treats strcpy/strcat/strlen/abs as intrinsic
 * names ("intrinsic function, cannot be defined"), so the recovered
 * functions use str_copy/str_cat/str_len/abs_val instead.  Function names do
 * not affect code generation.
 *
 * Memory model: medium (/AM) - near data, far code.
 *
 * Data symbols:
 *   rand_seed  DS:0xC1CC (low word, high at DS:0xC1CE, BSS beyond the image)
 *
 * Notes:
 *   - `rand` calls the MSC runtime helper at image 0x0378C (__aFulmul, long
 *     multiply) for `rand_seed * 0x41C64E6D`.
 *   - `rand_range` calls `rand` in the same module (push cs; call near), so
 *     both are recovered in this file.
 *   - image 0x04B8E..0x04B97 is unreferenced code after `rand`'s RETF
 *     (mov [0xC1CC],AX; mov word [0xC1CE],0; RETF, i.e. a seed setter); it is
 *     not a function in notes/functions-reloc.csv and stays for a later pass.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; all 22 functions are
 * codegen-match, including call and data relocation targets.
 */

extern unsigned long rand_seed;         /* DS:0xC1CC, BSS */

char * _fastcall str_copy(char *dst, char *src)
{
    char *save = dst;

    while ((*dst++ = *src++) != '\0')
        ;
    return save;
}

char * _fastcall str_cat(char *dst, char *src)
{
    char *save = dst;

    while (*dst)
        dst++;
    while ((*dst++ = *src++) != '\0')
        ;
    return save;
}

unsigned _fastcall str_len(char *s)
{
    char *start = s;

    while (*s)
        s++;
    return s - start;
}

unsigned _fastcall min(unsigned a, unsigned b)
{
    if (a <= b)
        return a;
    return b;
}

unsigned char _fastcall toupper(unsigned char c)
{
    if (c >= 'a' && c <= 'z')
        return c - 0x20;
    return c;
}

int _fastcall abs_val(int x)
{
    return x < 0 ? -x : x;
}

unsigned _fastcall max(unsigned a, unsigned b)
{
    return a > b ? a : b;
}

unsigned _fastcall rand(void)
{
    rand_seed = rand_seed * 0x41c64e6dUL + 0x3039UL;
    return (unsigned)(rand_seed >> 16) & 0x7fff;
}

unsigned _fastcall rand_range(unsigned n)
{
    if (n == 0)
        return 0;
    return rand() % n;
}

int _fastcall sign(int x)
{
    return x < 0 ? -1 : (x > 0 ? 1 : 0);
}

#define FP_SEG(fp) (*((unsigned _far *)&(fp)+1))
#define FP_OFF(fp) (*((unsigned _far *)&(fp)))
union regs {
    struct { int ax, bx, cx, dx, si, di, cflag; } x;
    struct { unsigned char al, ah, bl, bh, cl, ch, dl, dh; } h;
};
struct sregs { unsigned int es, cs, ss, ds; };

extern int mouse_flag;
extern int _int86(int intno, union regs *inregs, union regs *outregs);
extern int _int86x(int intno, union regs *inregs, union regs *outregs, struct sregs *segregs);
extern void FUN_1000_2f1a(void);
extern void FUN_1000_2f6a(void);
extern void FUN_1000_2f90(void);
extern void FUN_1000_2fa7(int a);
extern unsigned char mouse_counter;
#define MK_FP(seg, off) ((void far *)(((unsigned long)(seg) << 16) | (unsigned int)(off)))

void _fastcall set_mouse_bounds(int x1, int y1, int x2, int y2)
{
    union regs r;
    if (mouse_flag == 0)
        return;
    r.x.ax = 7; r.x.cx = x1; r.x.dx = x2;
    _int86(0x33, &r, &r);
    r.x.ax = 8; r.x.cx = y1 + 0x28; r.x.dx = y2 + 0x28;
    _int86(0x33, &r, &r);
}

int _fastcall mouse_init(void)
{
    union regs r;
    struct sregs s;
    unsigned char far *p;

    r.h.ah = 0x35;
    r.h.al = 0x33;
    _int86x(0x21, &r, &r, &s);
    FP_OFF(p) = r.x.bx;
    FP_SEG(p) = s.es;
    if ((FP_OFF(p) | FP_SEG(p)) == 0 || *p == 0xcf) {
        mouse_flag = 0;
        return -1;
    }
    mouse_flag = 1;
    r.x.ax = 0;
    _int86(0x33, &r, &r);
    set_mouse_bounds(0, 0, 0x27f, 0x18f);
    FUN_1000_2f1a();
    FUN_1000_2fa7(7);
    return r.x.ax;
}

void _fastcall mouse_show(void)
{
    if (mouse_flag == 0)
        return;
    if (mouse_counter++ == 0)
        FUN_1000_2f6a();
}

void _fastcall mouse_hide(void)
{
    if (mouse_flag == 0)
        return;
    if (--mouse_counter == 0)
        FUN_1000_2f90();
}

extern int mouse_offset;
extern void FUN_1000_2ee9(int a, int b);

void _fastcall mouse_set_xy(int x, int y)
{
    union regs r;
    if (mouse_flag == 0)
        return;
    r.x.ax = 4;
    r.x.cx = x;
    r.x.dx = y + 0x28;
    _int86(0x33, &r, &r);
}

int _fastcall left_button(void)
{
    union regs r;
    if (mouse_flag != 0) {
        r.x.ax = 3;
        _int86(0x33, &r, &r);
        return (r.x.bx & 1) != 0;
    }
    return 0;
}

int _fastcall right_button(void)
{
    union regs r;
    if (mouse_flag != 0) {
        r.x.ax = 3;
        _int86(0x33, &r, &r);
        return (r.x.bx & 2) != 0;
    }
    return 0;
}

void _fastcall mouse_get_delta(int *x, int *y)
{
    union regs r;
    if (mouse_flag != 0) {
        r.x.ax = 0xb;
        _int86(0x33, &r, &r);
        *x = r.x.cx;
        *y = r.x.dx;
    } else {
        *x = 0;
        *y = 0;
    }
}

void _fastcall mouse_set_event_mask(int a, int b)
{
    union regs r;
    if (mouse_flag == 0)
        return;
    r.x.ax = 0xf;
    r.x.cx = a;
    r.x.dx = b;
    _int86(0x33, &r, &r);
}

void _fastcall mouse_driver_config(int a, int b)
{
    if (mouse_flag == 0)
        return;
    FUN_1000_2ee9(a, b);
    if (b == 0x2840)
        mouse_offset = 0x10;
    else
        mouse_offset = 0;
}

int _fastcall mouse_clicked(void)
{
    if (left_button() || right_button())
        return 1;
    return 0;
}

unsigned char _fastcall mouse_status(void)
{
    unsigned char f = 0x80;
    if (left_button())
        f = 0x81;
    if (right_button())
        f |= 2;
    return f;
}

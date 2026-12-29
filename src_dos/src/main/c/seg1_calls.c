/*
 * Recovered C source: MAIN.EXE SEG1 call wrappers and small helpers
 *   print_msg_1d1        image 0x147F7, 14 B  print message (arg + 0x1D1); return 0x0E
 *   clear_palette_invert image 0x15D67, 17 B  palette_invert = 0; set_bar_colors(2, 1)
 *   call_3501            image 0x16D38, 10 B  FUN_1000_3501(0)
 *   randomize_field_3    image 0x178E5, 22 B  p[3] = rand_range(3)
 *   min_square           image 0x1B7FC, 24 B  m = min(x, 0x12); m*m*0x1E
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Calling conventions:
 *   FUN_1000_3501 and FUN_4000_3d36 take their argument on the stack (cdecl);
 *   min, rand_range, set_bar_colors are `_fastcall`.
 *   `min_square` needs an unsigned-char local m: the image keeps it in BL,
 *   zero-extends into BX and multiplies with `imul bx` / `imul cx`.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; all five codegen-match.
 */

extern void FUN_4000_3d36(int msg);
extern void _fastcall set_bar_colors(int a, int b);
extern void FUN_1000_3501(int a);
extern unsigned _fastcall rand_range(unsigned n);
extern unsigned _fastcall min(unsigned a, unsigned b);
extern void FUN_1000_4977(char *fmt, ...);

extern unsigned char palette_invert;    /* DS:0xC770 */

int _fastcall print_msg_1d1(int msg)
{
    FUN_4000_3d36(msg + 0x1d1);
    return 0xe;
}

void _fastcall clear_palette_invert(void)
{
    palette_invert = 0;
    set_bar_colors(2, 1);
}

void _fastcall call_3501(void)
{
    FUN_1000_3501(0);
}

void _fastcall randomize_field_3(char *p)
{
    p[3] = rand_range(3);
}

int _fastcall min_square(unsigned char x)
{
    unsigned char m = min(x, 0x12);

    return m * m * 0x1e;
}

int _fastcall print_fleet_number(int n)
{
    FUN_1000_4977((char *)0xa5dc, n);
    return 4;
}

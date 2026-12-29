/*
 * Recovered C source: MAIN.EXE SEG2 call wrappers
 *   window_721a    image 0x1EFBE, 22 B  window (0x33, 0xE0, 0x1C, h 0x80, style 1)
 *   call_0a6f      image 0x21A21, 15 B  FUN_1000_0a6f(a, b, c)
 *   call_0ad1      image 0x21A30, 15 B  FUN_1000_0ad1(a, b, c)
 *   call_0b33      image 0x21A3F, 15 B  FUN_1000_0b33(a, b, c)
 *   fade_daily     image 0x2948B, 11 B  daily_flags |= 0x80; FUN_1000_98b1()
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * window_721a: 0x721A has the same (col, y, w, h, style) register/stack
 * layout as 0x756C, but its style parameter is `char` (the image pushes it
 * with `mov al,1`, not `mov ax,1`).
 * call_0a6f/0ad1/0b33 forward their three `_fastcall` arguments to cdecl
 * far functions.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; all five codegen-match.
 */

extern void _fastcall FUN_1000_721a(int col, int y, int w, int h, char style);
extern void FUN_1000_0a6f(int a, int b, int c);
extern void FUN_1000_0ad1(int a, int b, int c);
extern void FUN_1000_0b33(int a, int b, int c);
extern void FUN_1000_98b1(void);
extern unsigned char daily_flags;       /* DS:0xE34 */
extern void _fastcall FUN_2000_da8c(unsigned a);

void _fastcall window_721a(void)
{
    FUN_1000_721a(0x33, 0xe0, 0x1c, 0x80, 1);
}

void _fastcall call_0a6f(int a, int b, int c)
{
    FUN_1000_0a6f(a, b, c);
}

void _fastcall call_0ad1(int a, int b, int c)
{
    FUN_1000_0ad1(a, b, c);
}

void _fastcall call_0b33(int a, int b, int c)
{
    FUN_1000_0b33(a, b, c);
}

void _fastcall fade_daily(void)
{
    daily_flags |= 0x80;
    FUN_1000_98b1();
}

void _fastcall show_treasure_map(unsigned char x)
{
    FUN_2000_da8c(x);
}

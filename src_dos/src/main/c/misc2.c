/*
 * Recovered C source: MAIN.EXE clip callbacks and 0x2ACA wrappers
 *   clip_action_a  image 0x2185C, 44 B  call 0x0A6F(x, y, z) inside the clip rect
 *   clip_action_b  image 0x21888, 48 B  call 0x0AD1(x, y, z) inside the clip rect
 *   call_2aca_8a   image 0x346B2, 16 B  FUN_2000_2aca() then FUN_2000_5544(0x8A, v)
 *   call_2aca_8b   image 0x34B73, 16 B  FUN_2000_2aca() then FUN_2000_5544(0x8B, v)
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * The clip rectangle is DS:0xB00C (x1), 0xB00E (y1), 0xB010 (x2), 0xB012 (y2).
 * clip_action_a uses constant-left comparisons (`clip_x1 <= x`), clip_action_b
 * variable-left ones (`x >= clip_x1`); the two original functions differ in
 * source form and MSC's operand order must follow the image.  The extern
 * declarations must stay above the function definitions (declaration order
 * affects the compiler state).
 *
 * Verification: tools/ccheck.py against MAIN.EXE; all four codegen-match.
 */

extern int clip_x1, clip_y1, clip_x2, clip_y2;
extern void FUN_1000_0a6f(int x, int y, int z);
extern void FUN_1000_0ad1(int x, int y, int z);
extern int FUN_2000_2aca(void);
extern void _fastcall FUN_2000_5544(int a, int b);

void _fastcall clip_action_a(int x, int y, int z)
{
    if (clip_x1 <= x && clip_x2 >= x && clip_y1 <= y && clip_y2 >= y)
        FUN_1000_0a6f(x, y, z);
}

void _fastcall clip_action_b(int x, int y, int z)
{
    if (x >= clip_x1 && x <= clip_x2 && clip_y1 <= y && clip_y2 >= y)
        FUN_1000_0ad1(x, y, z);
}

void _fastcall call_2aca_8a(void)
{
    int v = FUN_2000_2aca();

    FUN_2000_5544(0x8a, v);
}

void _fastcall call_2aca_8b(void)
{
    int v = FUN_2000_2aca();

    FUN_2000_5544(0x8b, v);
}

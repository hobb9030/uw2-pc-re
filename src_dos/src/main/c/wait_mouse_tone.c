/*
 * Recovered C source: MAIN.EXE image 0x09504, 42 B
 *   wait_mouse_tone
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Waits with mouse polling; when DS:0xE28 bit 3 is set it switches the
 * speaker on first and off afterwards.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern void FUN_1000_16a0(int a);
extern void _fastcall wait_mouse(int a);
extern unsigned char byte_e28;
void _fastcall wait_mouse_tone(int a)
{
    if (byte_e28 & 8)
        FUN_1000_16a0(1);
    wait_mouse(a);
    FUN_1000_16a0(0);
}

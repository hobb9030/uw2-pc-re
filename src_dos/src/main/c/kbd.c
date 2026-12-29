/*
 * Recovered C source: MAIN.EXE SEG0 keyboard cluster
 *   kbd_flush_buffer       image 0x03FEE, 23 B
 *   kbd_dispatch_scancode  image 0x04005, 130 B
 *   kbd_get_key            image 0x04087, 24 B
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Flag order matters: /Ox maximizes optimization and favors speed (/Ot);
 * the later /Os switches to favor code size and removes the loop-alignment
 * NOP that /Ox alone inserts in kbd_flush_buffer (24 B instead of 23 B).
 * (/Ox already includes /Gs.)
 *
 * kbd_key_available (0x2A7F) and kbd_read_key (0x2A99) are original
 * assembly and remain in .asm.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; all three functions are
 * codegen-match, including their call and switch-table relocation targets.
 */

extern int kbd_key_available(void);     /* assembly, SEG0:0x2A7F */
extern int kbd_read_key(void);          /* assembly, SEG0:0x2A99 */

void kbd_flush_buffer(void)
{
    while (kbd_key_available())
        kbd_read_key();
}

char kbd_dispatch_scancode(void)
{
    unsigned key = kbd_read_key();

    if (key >= 0x100) {
        switch ((unsigned char)key) {
        case 0x3b: return 0x16;
        case 0x3c: return 0x14;
        case 0x3d: return 2;
        case 0x3e: return 0x19;
        case 0x48: return 0x1e;
        case 0x49: return 0x3f;
        case 0x4b: return 0x1d;
        case 0x4d: return 0x1c;
        case 0x50: return 0x1f;
        case 0x51: return 0x3e;
        case 0x53: return 0x7f;
        default: return -1;
        }
    }
    return key;
}

char kbd_get_key(void)
{
    char key;

    key = kbd_dispatch_scancode();
    kbd_flush_buffer();
    return key;
}

int _fastcall kbd_poll(void)
{
    return kbd_key_available();
}

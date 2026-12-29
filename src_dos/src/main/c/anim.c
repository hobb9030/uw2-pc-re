/*
 * Recovered C source: MAIN.EXE SEG0 animation/mouse wait cluster
 *   wait_mouse     image 0x057BE, 23 B  wait while mouse status (0x1685) is non-zero
 *   anim_1         image 0x057D5, 18 B  wait_mouse(a * 6)
 *   anim_2         image 0x057E7, 22 B  anim_1(g_e29 * a * 2)
 *   wait_key_loop  image 0x057FD, 68 B  mouse/key wait loop (Enter/Esc/0/mouse)
 *   anim_3         image 0x05841, 18 B  wait_key_loop(a * 6)
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * External helpers:
 *   0x1678  mouse Int 66h 0xF101 (one stack argument), 0x1685 mouse 0xF100;
 *   0x4E52  mouse-button check; 0x3FE8 kbd_poll; 0x4087 kbd_get_key.
 *   The original 0x57FD calls the 0x3FE8 thunk (kbd_poll), not the assembly
 *   kbd_key_available at 0x2A7F directly.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; all five codegen-match.
 */

extern void FUN_1000_1678(int a);
extern int FUN_1000_1685(void);
extern int FUN_1000_4e52(void);
extern int kbd_poll(void);
extern char kbd_get_key(void);
extern unsigned char g_e29;             /* DS:0xE29 */

void _fastcall wait_mouse(int a)
{
    FUN_1000_1678(a);
    while (FUN_1000_1685())
        ;
}

void _fastcall anim_1(unsigned a)
{
    wait_mouse(a * 6);
}

void _fastcall anim_2(unsigned a)
{
    anim_1((unsigned char)g_e29 * a * 2);
}

int _fastcall wait_key_loop(int a)
{
    char key;

    FUN_1000_1678(a);
    while (FUN_1000_1685()) {
        if (kbd_poll()) {
            key = kbd_get_key();
            if (key == 0x0d || key == 0x1b || key == 0x30)
                return 1;
        }
        if (FUN_1000_4e52())
            return 1;
    }
    return 0;
}

void _fastcall anim_3(unsigned a)
{
    wait_key_loop(a * 6);
}

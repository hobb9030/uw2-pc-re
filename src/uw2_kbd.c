/* uw2_kbd.c - port of the UW2 keyboard layer (stage 2 pilot).
 *
 * Source: src/main/asm/seg0_mono.asm, functions kbd_key_available /
 * kbd_read_key / kbd_dispatch_scancode + table jt_kbd_dispatch.
 * Verification against the original: tools/difftest/kprobe.c (executes image bytes)
 * + tools/kbdcheck.py (compares tables). No "should match": every value
 * in the table below was verified by executing the original.
 */
#include "uw2_kbd.h"

/* jt_kbd_dispatch: 25 words (SEG0 0x4025), index = scancode - 0x3B.
   Values match the original jump addresses, see seg0_mono.asm. */
static const unsigned char kbd_table[25] = {
    UW2_KEY_F1,    /* 0x3B F1        */
    UW2_KEY_F2,    /* 0x3C F2        */
    UW2_KEY_F3,    /* 0x3D F3        */
    UW2_KEY_F4,    /* 0x3E F4        */
    UW2_KEY_NONE,  /* 0x3F F5        */
    UW2_KEY_NONE,  /* 0x40 F6        */
    UW2_KEY_NONE,  /* 0x41 F7        */
    UW2_KEY_NONE,  /* 0x42 F8        */
    UW2_KEY_NONE,  /* 0x43 F9        */
    UW2_KEY_NONE,  /* 0x44 F10       */
    UW2_KEY_NONE,  /* 0x45 NumLock   */
    UW2_KEY_NONE,  /* 0x46 ScrollLk  */
    UW2_KEY_NONE,  /* 0x47 Home      */
    UW2_KEY_UP,    /* 0x48 Up        */
    UW2_KEY_PGUP,  /* 0x49 PgUp      */
    UW2_KEY_NONE,  /* 0x4A grey '-' */
    UW2_KEY_LEFT,  /* 0x4B Left      */
    UW2_KEY_NONE,  /* 0x4C center     */
    UW2_KEY_RIGHT, /* 0x4D Right     */
    UW2_KEY_NONE,  /* 0x4E grey '+' */
    UW2_KEY_NONE,  /* 0x4F End       */
    UW2_KEY_DOWN,  /* 0x50 Down      */
    UW2_KEY_PGDN,  /* 0x51 PgDn      */
    UW2_KEY_NONE,  /* 0x52 Ins       */
    UW2_KEY_DEL    /* 0x53 Del       */
};

/* int16h AH=1 + hack with bit 5 in 0040:0017.
   Original (0x2A7F): or byte ptr ds:[17h],20h ; mov ah,1 ; int 16h ; ZF -> AX=1/0 */
int uw2_kbd_key_available(void)
{
    int has = 0;

    uw2_bios_kbd_flags_or(0x20u);
    (void)uw2_bios_kbd(1, &has);
    return has ? 1 : 0;
}

/* Original (0x2A99):
       xor ah,ah ; int 16h ; or al,al ; je L ; xor ah,ah ; retf
     L: mov al,ah ; mov ah,1 ; retf
   That is, ASCII is returned as 0x00xx, an extended key as 0x01xx. */
uint16_t uw2_kbd_read_key(void)
{
    uint16_t ax;
    uint16_t al;
    uint16_t ah;
    int has = 0;

    ax = uw2_bios_kbd(0, &has);
    al = (uint16_t)(ax & 0x00FFu);
    ah = (uint16_t)((ax >> 8) & 0x00FFu);

    if (al == 0) {
        return (uint16_t)(0x0100u | ah);   /* mov al,ah ; mov ah,1 */
    }
    return al;                    /* xor ah,ah */
}

/* Original (0x4005):
       call kbd_read_key ; mov si,ax ; cmp si,100h ; jb ascii
       sub ah,ah ; sub ax,3Bh ; cmp ax,18h ; ja default
       shl ax,1 ; xchg ax,bx ; jmp word ptr cs:[bx+4025h]
     ascii: retf (AL as is)
     default: mov al,0FFh ; retf */
unsigned char uw2_kbd_dispatch_scancode(void)
{
    uint16_t key = uw2_kbd_read_key();
    uint16_t idx;

    if (key < 0x0100u) {
        return (unsigned char)(key & 0x00FFu);
    }
    key &= 0x00FFu;                       /* sub ah,ah */
    if (key < 0x003Bu) {                  /* sub ax,3Bh with borrow */
        return UW2_KEY_NONE;
    }
    idx = (uint16_t)(key - 0x003Bu);
    if (idx > 0x0018u) {                  /* cmp ax,18h ; ja default */
        return UW2_KEY_NONE;
    }
    return kbd_table[idx];
}

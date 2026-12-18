/* uw2_kbd.h - port of the UW2 keyboard layer (stage 2 pilot).
 *
 * What is ported (Ghidra addresses, SEG0, see tools/../notes/names.csv):
 *   kbd_dispatch_scancode   0x14005 (SEG0 0x4005) + jt_kbd_dispatch 0x14025
 *   kbd_key_available       0x12A7F (SEG0 0x2A7F)
 *   kbd_read_key            0x12A99 (SEG0 0x2A99)
 *
 * The contract is taken from the disassembler, not guessed: tools/difftest/kprobe.c
 * executes the ORIGINAL bytes of these functions in DOSBox and writes the "input -> output"
 * table; tools/kbdcheck.py compares it with the port's table.
 *
 * The port uses two platform hooks (implemented by the target platform,
 * and for verification - work/test on the host):
 *   uw2_bios_kbd(ah)         - INT 16h (ah=0 read, ah=1 poll); returns AX
 *   uw2_bios_kbd_flags_or(m) - or byte ptr 0040:0017, m (original's hack)
 *
 * C89 code, no long arithmetic and no platform dependencies.
 */
#ifndef UW2_KBD_H
#define UW2_KBD_H

#include <stdint.h>

/* Platform hooks (implemented outside the port).
 * uw2_bios_kbd(ah, &has): INT 16h. ah=0 - read, ah=1 - poll.
 *   Returns AX (16 bits, as in the original); *has = equivalent of the ZF flag
 *   (1 - key present, 0 - not).
 * uw2_bios_kbd_flags_or(m): or byte ptr 0040:0017, m (original's hack). */
uint16_t      uw2_bios_kbd(int ah, int *has);
void          uw2_bios_kbd_flags_or(unsigned char mask);

/* Codes returned by kbd_dispatch_scancode (0xFF - "not our key"). */
#define UW2_KEY_NONE      0xFFu
#define UW2_KEY_F1        0x16u
#define UW2_KEY_F2        0x14u
#define UW2_KEY_F3        0x02u
#define UW2_KEY_F4        0x19u
#define UW2_KEY_UP        0x1Eu
#define UW2_KEY_PGUP      0x3Fu
#define UW2_KEY_LEFT      0x1Du
#define UW2_KEY_RIGHT     0x1Cu
#define UW2_KEY_DOWN      0x1Fu
#define UW2_KEY_PGDN      0x3Eu
#define UW2_KEY_DEL       0x7Fu

/* Read a key in the game encoding: ASCII -> 0x00xx, extended -> 0x01xx
   (in AH - scan code). The whole AX is returned, as in the original. */
uint16_t      uw2_kbd_read_key(void);

/* 1 - key present, 0 - not. Before polling it sets bit 5 in 0040:0017,
   as the original does (otherwise the NumLock state "sticks"). */
int           uw2_kbd_key_available(void);

/* Main pilot function: poll a key and return the game code. */
unsigned char uw2_kbd_dispatch_scancode(void);

#endif /* UW2_KBD_H */

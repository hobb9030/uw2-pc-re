/* uw2_platform.h - platform layer of the port: keyboard and tick.
 *
 * The game reaches the platform in two ways (see notes/findings/platform-layer.md):
 *   * keyboard polling: INT 16h AH=0 (read) and AH=1 (is a key available),
 *     extended key = AH:scan code, AL:0, ASCII = AH:0, AL:character;
 *   * 18.2 Hz tick (INT 1Ch) - here just a counter, the handler will come with the logic.
 *
 * The job of the layer: accept SDL3 events and hand them out in the same form the
 * original sees, so the ported kbd layer (port/uw2_kbd.c, verified against the original
 * bytes 511/511) works unchanged.
 */
#ifndef UW2_PLATFORM_H
#define UW2_PLATFORM_H

#include <stdint.h>

/* Initialize the queue and counters. */
void uw2_plat_init(void);

/* Put a key in the form the BIOS returns it (AX). */
void uw2_plat_push_bios(uint16_t ax);

/* How many keys are waiting to be processed. */
int uw2_plat_pending(void);

/* Key from SDL3: scancode - SDL_Scancode, keycode - SDL_Keycode. */
void uw2_plat_push_sdl(int sdl_scancode, int sdl_keycode);

/* INT 16h: ah=0 - read (waits, but ours returns 0 if empty),
 * ah=1 - poll. Returns AX; *has = "a key is available" (equivalent of ZF). */
uint16_t uw2_bios_kbd(int ah, int *has);

/* Original hack: or byte ptr 0040:0017, mask. Here - emulation of the flags byte. */
void uw2_bios_kbd_flags_or(unsigned char mask);
unsigned char uw2_plat_flags17(void);

/* 18.2 Hz tick: increment from the main loop (by SDL time). */
void uw2_plat_tick_advance(double seconds);
int  uw2_plat_tick_count(void);

/* Convert an SDL scancode to a PC scan code (set 1). 0 - no match. */
int uw2_plat_bios_scancode(int sdl_scancode);

/* ASCII the BIOS would return for this key (0 if no character). */
int uw2_plat_bios_ascii(int sdl_keycode, int shift, int caps);

#endif /* UW2_PLATFORM_H */

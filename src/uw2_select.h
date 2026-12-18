/* uw2_select.h - character selection screen (start menu -> "New Game").
 *
 * All data — from the game, every number with its playback command
 * (notes/findings/start-menu.md §6.2, notes/findings/kao-format.md §11).
 *
 * What the game does (MAIN.EXE, f_160A5 = image 0x160A5):
 *
 *   160AE  lcall 0:0x98B1                 ; initialize/clear the screen
 *   160B6  bx = 1
 *   160B9  lcall 0:0x58B7                 ; draw record bx=1 at (0,0):
 *                                         ; this is the hero selection GRAPHICS 640x400
 *                                         ; (GRAPH2.DAT record 1, the file is opened
 *                                         ;  only in the menu procedure)
 *   160BF  call 0x16073                   ; six portraits (see below)
 *   160C2  lea bx,[0xA680]
 *   160C6  lcall 0:0x988D                 ; palette DS:0xA680 (title)
 *   160E3… loop over six heroes: builds frames 64x80 (x, x+0x40, y, y+0x50)
 *                                         ; that is, a mouse hit is computed over the
 *                                         ; 64x80 portrait rectangle
 *
 * Portraits (0x16073): `si = 5 … 0` in a loop, for each hero
 *
 *   07A710 + si*4   u16 x in PIXELS (the code divides by 8: `sar ax,3` — this is already
 *                   the column for the portrait reader, `0x79FE` accepts columns)
 *   07A712 + si*4   u16 y in scanlines
 *   bx = si         KAO record number = hero number (0..5)
 *   lcall 0:0x79FE  large portrait reader: CX=8 (64 pixels), rows 0x50 (80)
 *
 * Table `DS:0xA710` (image 0x40C80), verified by the test:
 *
 *   hero 0 Joao       x= 56  y=184
 *   hero 1 Catalina   x=104  y=280
 *   hero 2 Otto       x=184  y= 56
 *   hero 3 Ernst      x=280  y= 80
 *   hero 4 Pietro     x=328  y=256
 *   hero 5 Ali        x=512  y=168
 *
 * The hero number is the game's global key: KAO records 0..5 (verified pixel by pixel),
 * `MESSAGE.DAT` descriptions 50..55 (1-based 51..56 — JohanLi numbers from 1),
 * scenario `SNR(hero+1).DAT`/`.MES` (`scripts/stories/index.ts`: "Story n
 * (raw/SNRn.DAT) belongs to main character n − 1").
 *
 * Module without SDL: draws into a 640x400 palette index array.
 */
#ifndef UW2_SELECT_H
#define UW2_SELECT_H

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"

/* Six main heroes (kao-format.md §11). */
#define UW2_SELECT_HEROES        6u

/* Large KAO portrait: 1920 B record = 64x80 (kao-format.md §7.2). */
#define UW2_SELECT_PORTRAIT_W    64
#define UW2_SELECT_PORTRAIT_H    80

/* GRAPH2.DAT records: 1 — character selection screen 640x400, 0 — YES/NO frame
 * 144x56 (both are drawn during the start menu, leftovers.md). */
#define UW2_SELECT_BG_RECORD     1
#define UW2_SELECT_YESNO_RECORD  0

/* Palette: `lea bx,[0xA680]; lcall 0:0x988D` in f_160A5. The first 8 colors
 * were verified against an independent snapshot 8/8 (kao-format.md §11). */
#define UW2_SELECT_PALETTE_DS    0xA680u

/* Portrait position table in the MAIN.EXE image: DS:0xA710, 6 records of 4 B each. */
#define UW2_SELECT_SLOTS_DS      0xA710u
#define UW2_SELECT_SLOT_BYTES    4u

/* Hero descriptions on screen — MESSAGE.DAT, 6 consecutive records (0-based 50..55). */
#define UW2_SELECT_DESC_FIRST    50u

/* Hero h scenario — SNR(h+1).DAT / SNR(h+1).MES. */
#define UW2_SELECT_SNR_FIRST     1u

typedef struct {
    uint16_t x;     /* pixels */
    uint16_t y;     /* scanlines */
} uw2_select_slot;

/* Positions from the game table (values below are documented in the file header). */
const uw2_select_slot *uw2_select_slots(void);

/* Read the table directly from the MAIN.EXE image (DS:0xA710 offset) — for checking
 * against the module constants. `image` — image without the MZ header. */
int uw2_select_read_slots(const uint8_t *image, size_t size,
                          uw2_select_slot out[UW2_SELECT_HEROES], uw2_err *err);

/* Hero portrait rectangle: (x, y, 64, 80). */
void uw2_select_box(unsigned hero, int *x, int *y, int *w, int *h);

/* Which hero is under point (x, y): 0..5 or -1. Hit is by the 64x80 frame. */
int uw2_select_hit(int x, int y);

/* Draw the selection screen: background (640x400, may be NULL — then zeros) and six
 * portraits (64x80 each, indices 0..7, an element may be NULL — skip).
 * Returns 1 if drawn, 0 — if the canvas is smaller than 640x400. */
int uw2_select_draw(uint8_t *canvas, int canvas_w, int canvas_h,
                    const uint8_t *background,
                    const uint8_t *const portraits[UW2_SELECT_HEROES]);

/* Outline the selected hero (port level: in the game mouse hits are computed
 * over the portraits, there is no drawn selection frame in the disassembled code — [G]).
 * Color 15 of the selection palette. hero outside 0..5 — does nothing. */
void uw2_select_mark(uint8_t *canvas, int canvas_w, int canvas_h, int hero);

#endif /* UW2_SELECT_H */

/* uw2_char.h - citizen and player sprites `CHAR.LZW` (layout derived from
 * data and code, session 12).
 *
 * Report with commands — `notes/findings/char-sprites.md`.
 *
 * WHAT THE CODE GIVES (`& $PY tools\vmdump.py --exe uw2_orig\MAIN.EXE --start <address>`):
 *   `0x6023`/`0x5E2A`  frame = **640 B**: frame number * 0x280
 *   `0x8862` (city loader)  `C:CHAR.LZW` -> buffer `[0x8D0]`:
 *                      record `[0x1439]` (hero) at offset 0, record 6 at 0x1400
 *   `0x5CBE` (2x2 cell compositor)  four calls to `0x5C60` with source
 *                      offsets `+0`, `+0xA0`, `+0x140`, `+0x1E0` and points
 *                      (col, row), (col+16 px, row), (col, row+16), (col+16, row+16)
 *   `0x173C`  copy 128 B of the background TILE into buffer `[0xE0C]:0`
 *   `0x1795`  `dest = (dest & mask) | image`; the image is 128 B from `si`,
 *             the mask from `si + 0x80` (`mov bx,si; add bx,0x80`)
 *   `0x2111`  output the buffer to the screen: `es=0xA000`,
 *             `di = (y+0x28)*80 + (x>>3)`, 16 rows of 2 bytes with step +0x4E,
 *             then `inc bl; call 0x81E` (next plane) — 4 in total
 *
 * WHAT IS PROVEN BY THE DATA (`& $PY work\char_final.py`):
 *   the 160 B block = **128 B image** (4 planes of 32 = 16x16, like a tile) +
 *   **32 B mask** (16 words); mask word k applies to image words
 *   `k`, `k+16`, `k+32`, `k+48`, that is, to each of the four planes;
 *   with this layout the frame gives **10 colors**, the sprite is readable, and two frames
 *   of one sprite (halves of a 1280-byte sprite) differ in only
 *   **162** pixels and ONLY in the lower part (y = 11..31 — the legs).
 *   Tested and discarded: block step 128 and 256, mask `+0x20`/`+0x40`/`+0xA0`
 *   (16-color noise, frame differences across the whole sprite) — `work/char_sweep.py`,
 *   `work/char_twoframe.py`, `work/char_mask.py`.
 */
#ifndef UW2_CHAR_INCLUDED
#define UW2_CHAR_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_portmap.h"

#define UW2_CHAR_FRAME       640u    /* `mov cx,0x280; mul cx` */
#define UW2_CHAR_BLOCK       0xA0u   /* offsets 0/0xA0/0x140/0x1E0 */
#define UW2_CHAR_IMAGE       128u    /* 4 planes x 32 B = 16x16 */
#define UW2_CHAR_MASK_OFF    0x80u   /* `bx = si + 0x80` */
#define UW2_CHAR_MASK_BYTES  32u     /* 16 words — for each plane */
#define UW2_CHAR_BLOCKS      4u
#define UW2_CHAR_SIZE        32      /* 32x32 sprite (2x2 cells of 16) */
#define UW2_CHAR_SPRITE      1280u   /* `mov cx,0x500` — sprite = 2 frames */
#define UW2_CHAR_RECORD_HERO 5120u   /* 8 frames = 4 sprites */
#define UW2_CHAR_RECORD_TOWN 15360u  /* 24 frames = 12 sprites, loaded at 0x1400 */

/* HERO SPRITE DIRECTION (session 20). The hero record (5120 B) is
 * **4 sprites of 1280 B** (`mov cx,0x500`), i.e. 4 directions, and in each
 * two frames of 640 (`mov cx,0x280`). The sprite number comes from the direction:
 *
 *   06700  or si,si / jl 0671b        ; step UP (dy < 0)      -> ax = 0
 *   06708  mov ax,2                   ; step DOWN  (dy > 0)    -> ax = 2
 *   0670D  or di,di / jl 06716        ; sideways LEFT (dx < 0) -> ax = 3
 *   06711  mov ax,1                   ; sideways RIGHT (dx >= 0) -> ax = 1
 *   0671D  mov [bp-0x14],ax / mov si,ax   ; direction goes to bx
 *   06765  mov bx,si / call 0x5E1D        ; bx = SPRITE NUMBER
 *
 *   `0x5E1D`: xor word [0x8EEA],0x280 ; phase 0 <-> 0x280 (two frames of the sprite)
 *             mov ax,bx; mov cx,0x500; mul cx; add bx,[0x8EEA]
 *             call 0x5CBE            ; offset in the CHAR.LZW record
 *
 * So the frame number = direction * 2 + phase (0/1). Verified by the data:
 * frames 0..7 of record 0 differ, and the phases within a sprite differ only in the legs
 * (y 11..31), see `tools/heroanimcheck.py`. */
#define UW2_CHAR_HERO_DIRS   4u      /* `mov cx,0x500` — 4 directions */
#define UW2_CHAR_HERO_PHASES 2u      /* `mov cx,0x280` — 2 frames        */
#define UW2_CHAR_HERO_FRAMES (UW2_CHAR_HERO_DIRS * UW2_CHAR_HERO_PHASES)

typedef struct {
    const uint8_t *data;     /* unpacked archive record */
    size_t         size;
    unsigned       frames;   /* size / 640 */
} uw2_char;

/* Validate and bind the record: the size must be a multiple of 640. */
int uw2_char_load(const uint8_t *record, size_t size, uw2_char *out, uw2_err *err);

/* Hero frame number for direction (0 up, 1 right, 2 down, 3 left) and
 * phase (0/1 — `DS:0x8EEA`). Offset in the record = direction*0x500 + phase*0x280
 * (`0x5E1D`), i.e. frame number = direction*2 + phase. */
unsigned uw2_char_hero_frame(unsigned facing, unsigned phase);

/* Offset in the CHAR.LZW record for frame `frame` — exactly `0x5E1D`. */
unsigned long uw2_char_frame_offset(unsigned frame);

/* Color value of a sprite pixel (x, y = 0..31) for frame `frame`
 * (frame number, offset = frame * 640). 0 — "no paint" after the mask.
 * `tile` — 128 B of the cell background (result of tile copying, `0x173C`);
 * if tile == NULL, the background is zero. */
unsigned uw2_char_pixel(const uw2_char *chr, unsigned frame, int x, int y,
                        const uint8_t *tile);

/* Overlay the sprite on the city MAP: for each of the four 2x2 cells, take
 * its tile from the tileset (`uw2_portmap_tile_index`), put the sprite block on it,
 * and write the result to the canvas at screen point
 * (96 + view_x*16, 8 + view_y*16) with a step of 16 px.
 * Returns the number of pixels drawn. */
unsigned uw2_char_blit(const uw2_char *chr, unsigned frame, const uw2_portmap *pm,
                       unsigned left, unsigned top, unsigned view_x,
                       unsigned view_y, uint8_t *canvas, int cw, int ch);

#endif /* UW2_CHAR_INCLUDED */

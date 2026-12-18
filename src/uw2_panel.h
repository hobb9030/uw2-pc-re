/* uw2_panel.h - panel graphics of the UW2 dialog: a frame made of tiles from DATA1.LZW.
 *
 * What is reconstructed here (addresses = offsets in the MAIN.EXE image,
 * Ghidra = image + 0x10000; details and quotes - notes/findings/dialog-layer.md §9).
 *
 * The panel is drawn by SEG0 f_0707B (image 0x707B), called by loc_321A1 (SEG3 0x321A1)
 * right after the pair f_04E98 has "saved" the screen under the panel. All coordinates
 * of the panel record (+0x00..+0x07, DS:0xBC18+24n) go there as follows:
 *
 *     push word ptr [bx+6]        ; -> [bp+8]  = h (scan lines)
 *     sub ax,ax / push ax         ; -> [bp+6]  = edge style (loc_321A1 passes 0)
 *     mov ax, word ptr [bx]       ; AX = x (8-pixel columns)
 *     mov bx, word ptr [bx+4]     ; BX = w (columns)
 *     mov si, [0BC78h]
 *     mov dx, word ptr [si+2]     ; DX = y (scan lines)
 *     lcall 0:707B
 *
 * That is, group 1 of the record = (x, y, w, h) of the PANEL RECTANGLE ON SCREEN:
 * x,w - in 8-pixel columns, y,h - in scan lines (loc_0012E).
 * (The earlier reading "source rectangle in the sprite sheet" is wrong: f_0707B
 * itself takes tiles at FIXED offsets in the DATA1.LZW buffer.)
 *
 * The nine steps of f_0707B (order from the code) - all in the same units except
 * rasterization: `blit` is SEG0 0x2A7 via wrappers 0x3D2/0x8A6.
 *
 *   1. blit(cx,         cy,        1,      8,      0x2C20)  top-left corner
 *   2. blit(cx+1,       cy,        w-2,    8,      0x2CA0)  top edge
 *   3. blit(cx+w-1,     cy,        1,      8,      0x2C40)  top-right corner
 *   4. blit(cx,         cy+8,      1,      h-16,   0x2CC0)  left edge
 *   5. fill(cx+1,       cy+8,      w-2,    h-16,   color 7)  panel field
 *   6. blit(cx+w-1,     cy+8,      1,      h-16,   0x2CE0)  right edge
 *   7. blit(cx,         cy+h-8,    1,      8,      0x2C60)  bottom-left corner
 *   8. blit(cx+1,       cy+h-8,    w-2,    8,      0x2D00)  bottom edge
 *   9. blit(cx+w-1,     cy+h-8,    1,      8,      0x2C80)  bottom-right corner
 *
 * Edge offsets are shifted by the style: `mov ax,[bp+6]; shl ax,7; add ax,2CA0h`
 * (style 0 - solid edges 0x2CA0..0x2D1F, style 1 - dithered 0x2D20..).
 * The corners do NOT depend on the style.
 *
 * Tile format. Both wrappers read the source the same way: 4 bytes per row,
 * byte k = plane k (loc_008A6: `mov cl,4` / `lcall 0x81E` with bl=0..3;
 * 0x2A7 in mode 0: map mask 1,2,4,8 and `movsb` with `dec di` between them).
 * Bits of a byte - left to right, most significant bit = left pixel (loc_0012E computes
 * `di = 80*(y+40) + x`, i.e. x is a byte, not a pixel).
 *   -> 32 bytes = 8 rows x 8 pixels, color = sum (plane bit << k).
 * Corners are drawn as is; edges are "wallpaper": the 32-byte tile repeats across
 * the width (loc_008A6: `pop si` inside the column loop) and every 8 rows
 * (`add si,4` per row and `mov si,[bp+0Eh]` at the 8-row boundary), with the start
 * offset by the screen row: `mov si, base + 4*(y & 7)`.
 *
 * Where the tiles come from: buffer DS:0xE0A, allocated and loaded in SEG1 f_16D42
 * (image 0x16D42): `lea bx,[0B64h]` = the string "C:DATA1.LZW" (DS:0x0B64),
 * `mov ax,3EA0h` = size, `mov ax,0Eh` = archive entry. Entry 14 of file
 * DATA1.LZW unpacks to exactly 0x3EA0 = 16032 B -> the tiles are in it.
 *
 * The module has no SDL and no platform dependencies: the canvas is a plain array
 * of palette indices (640x400), the test is port/uw2_paneltest.c and
 * tools/panelcheck.py.
 */
#ifndef UW2_PANEL_H
#define UW2_PANEL_H

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_dialog.h"

/* Entry of DATA1.LZW with frame tiles (f_16D42: `mov ax,0Eh`) and its size
 * (`mov ax,3EA0h` - checked against the unpacked entry size in the test). */
#define UW2_PANEL_ARCH_RECORD  14u
#define UW2_PANEL_RECORD_SIZE  0x3EA0u

/* Tile: 8 rows x 4 bytes (planes 0..3), 8 pixels per row. */
#define UW2_PANEL_TILE         32u
#define UW2_PANEL_TILE_W       8u
#define UW2_PANEL_TILE_H       8u

/* Tile offsets in the entry (constants `mov ax,NNNNh` in f_0707B). */
#define UW2_PANEL_OFS_TL       0x2C20u  /* step 1: top-left corner */
#define UW2_PANEL_OFS_TR       0x2C40u  /* step 3: top-right */
#define UW2_PANEL_OFS_BL       0x2C60u  /* step 7: bottom-left */
#define UW2_PANEL_OFS_BR       0x2C80u  /* step 9: bottom-right */
#define UW2_PANEL_OFS_EDGE     0x2CA0u  /* step 2: top, then +0x20 cyclically */
#define UW2_PANEL_EDGE_STRIDE  0x20u
#define UW2_PANEL_STYLE_STRIDE 0x80u    /* `shl ax,7` for the edge style */
#define UW2_PANEL_STYLE_MAX    1u       /* loc_321A1 passes 0; 1 - dithered */

/* Order of edges in the entry: +0x00 top, +0x20 left, +0x40 right, +0x60 bottom. */
#define UW2_PANEL_EDGE_TOP     0u
#define UW2_PANEL_EDGE_LEFT    1u
#define UW2_PANEL_EDGE_RIGHT   2u
#define UW2_PANEL_EDGE_BOTTOM  3u

/* Panel field fill color: `mov ax,7; push ax` before SEG0 0x00906 (f_3215B
 * does the same, erasing the panel text). */
#define UW2_PANEL_FILL_COLOR   7u

/* loc_0012E limits: x <= 0x4F, x+w <= 0x50, y <= 0x18F, y+h <= 0x190. */
#define UW2_PANEL_COLS         0x50u
#define UW2_PANEL_ROWS         0x190u

typedef struct {
    uint8_t corner[4][UW2_PANEL_TILE];  /* TL, TR, BL, BR (8x8) */
    uint8_t edge[4][UW2_PANEL_TILE];    /* top, left, right, bottom (8 rows x 8 px) */
    uint8_t style;                      /* edge style, 0 or 1 */
} uw2_panel_tiles;

/* Load tiles from the unpacked archive entry (body of entry 14 of DATA1.LZW).
 * `style` - what loc_321A1 passes as the second argument (0 in the game).
 * Returns 1 on success; on insufficient size or style > MAX - 0 and text in err. */
int uw2_panel_load(const uint8_t *record, size_t size, unsigned style,
                   uw2_panel_tiles *out, uw2_err *err);

/* Tile pixel color (px, py): bit (7 - px) of byte (py * 4 + plane). */
uint8_t uw2_panel_tile_pixel(const uint8_t tile[UW2_PANEL_TILE],
                             unsigned px, unsigned py);

/* loc_0012E clipping check: 1 - rectangle is allowed. */
int uw2_panel_fits(const uw2_dlg_rect *box);

/* Draw the panel frame and fill the field (f_0707B, nine steps).
 * Returns 1 if the panel was drawn, 0 - if it was rejected by the loc_0012E
 * check or the size is degenerate (w < 2 or h < 16: in the original, `loop`
 * loops with such a counter would run 65536 iterations - we do not draw that).
 * Pixels are not written outside the canvas (the original clips in loc_0012E,
 * and the panel is always inside the screen). */
int uw2_panel_draw(uint8_t *canvas, int canvas_w, int canvas_h,
                   const uw2_panel_tiles *tiles, const uw2_dlg_rect *box);

/* Text bounds set by f_0707B: DS:0x87F8 = x+1,
 * DS:0x87FA = x+w-2, cursor y = y+8 (`loc_044CE` with ax=x+1, dx=y+8). */
void uw2_panel_text_bounds(const uw2_dlg_rect *box, uint16_t *left,
                           uint16_t *right, uint16_t *top);

#endif /* UW2_PANEL_H */

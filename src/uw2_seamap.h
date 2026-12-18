/* uw2_seamap.h - UW2 WORLD (sea) map and Chart: assembler for a 3×3 block window
 * from `WORLDMAP.LZW` + `DATA1` 10/12/18, close-up Chart view (`0x1D47E` mode 0)
 * and cell selector cursor (`0x158EB`). Data and model WITHOUT SDL.
 *
 * Report — `notes/findings/port-screen.md` §40. Addresses are image ones (image =
 * file − 0x5600); file ones from the research are given in parentheses.
 *
 * Chain (image code):
 *   1D810 (file 0x22E10) Chart:
 *     1D83A  0x1D61A(0x80, &[bp-0x100E])    sheet of 128 tiles from [0x5EE]:[0x5F0]
 *     1D842  0x1D709                         overview of 90×45 cells 6×6
 *     1D845  fleet position [0xC76E] → [bp-0xC] = (Y/24)*90 + ((24*[0x8D7]+X) mod 2160)/24
 *     1D9C6  call 0x58EB (file 0x1AEEB)      cell selector 90×45 with step 6
 *     1D879  cell (cell%90 − [0x8D7] + 90)%90, row cell/90; 2×2 bits
 *            `DS:0xF6C` (12 B/row, MSB — further west)
 *     1D8F6  has open cells → four `0x1D47E` (bx=column, [bp+6]=0, sheet,
 *            [bp+0xA]=row) at (96,8), (288,8), (96,200), (288,200)
 *   1D47E (file 0x22A7E) mode 0:
 *     1D488  bx = bx mod 90
 *     1D498  cell bit: byte [row*12 + (bx>>3)] & (0x80 >> (bx&7))
 *            NO bit → `0x906(x, y, 0x18, 0xC0, 9)` — box of color 9
 *     1D4EE  part = 3*(row/45) + col/30 → [0x8CC]; on change — 0x81F1
 *            (loads a `WORLDMAP.LZW` record with number [0x8CC])
 *            top of the 3×3 window: clamp(blockRow−1, 0, 42), clamp(blockCol−1, 0, 27)
 *            → 0x22EF9(ax = topRow*30 + topCol)
 *            where to read the block from: 0/48 at the edge, 24 in the middle (part edges)
 *     1D5A7  blit 24×24: cell = [0x5F6][(startRow+cy)*0x60 + startCol+cx],
 *            tile = sheet + (cell<<5), 8×8 (0x3CA)
 *   22EF9 (file 0x284F9) 3×3 block window → 96×96 view (step 0x60):
 *     22F07  0x22CAA(arg, large[36×36])     place: read 3×3 blocks + layout
 *     22F49  0x221C0(topBlockRow)           coast: DATA1 10 table (512 B)
 *     22F9F  fixtures: large ≥ 0x13 — 4 tiles from DATA1 18; port 0x10/0x12 and
 *            village 0x11 — from the data (port known: +0x13&0x10; village
 *            spotted: +6&0x40), otherwise — climate land 0x41/0x49/0x51 or 0x59
 *            (if the cell to the left is desert 0x59)
 *   22CAA (file 0x282AA) place:
 *     22CB6  block = topRow*30 + topCol, +0/+0x1E/+0x3C (3×3)
 *     22CBB  offset word from a 1350×2 table (base +0xA8C = 2700)
 *     22CF7  first byte: bit 7 — no edits, low 7 bits = 0x78 + template
 *            template = DS:0x6C94 + v*144 = DS:0xB014 + (v−0x78)*144 (6 templates 12×12)
 *     22D3C  no bit 7 — mask 18 B (MSB — first), then a replacement
 *            byte for each set bit (`0x2833C..0x283A7`)
 *     22D5E  layout into 36×36 large tiles
 *     22E2D  large ≥ 0x10: 4 tiles from the DATA1 18 table (0x34 and above,
 *            the rest — 0); large < 0x10 — bits 8/4/2/1 = 0x41/0/0/0 (TL,TR,BL,BR)
 *   221C0/222AD (file 0x277C0/0x278AD) coast:
 *     block climate: 0/44 → 0x10, 14..30 → 0, otherwise 8 (table DS:0x5FA =
 *     DATA1 10: 512 B; +0x100 — for sea; not 0 → +climate or +0x18 for desert)
 *     bits of 8 neighbors (land = tile ≥ 0x29) from the LAID-OUT map, window edge —
 *     by repeating the nearest cell; updated in place (desert is read already
 *     updated from above/left)
 *   Selector cursor 0x158EB (file 0x1AEEB): grid 90×45 with step 6 from (50,50),
 *     cell [0xA568]; left/right (0x1D/0x1C, 4/6) — along the row with wrap;
 *     up/down (0x1E/0x1F, 8/2) — clamped to 2 rows: up from row 0 → row 43,
 *     down from 43/44 → −43; Enter (0x0D) — accept, Esc/"0" — exit;
 *     1 px border in color 7 XOR over 2×2 cells from the selected one (+ a copy −540 px)
 *     (`0x1E5F:0x3924` = image 0x21F14).
 */
#ifndef UW2_SEAMAP_H_INCLUDED
#define UW2_SEAMAP_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#define UW2_SM_PARTS          3u     /* WORLDMAP.LZW: 000, 001, 002                */
#define UW2_SM_PART_COLS      30u    /* blocks in a part row                     */
#define UW2_SM_PART_ROWS      45u    /* blocks in a part                            */
#define UW2_SM_BLOCK_TILES    24u    /* cells in a block (0x18)                     */
#define UW2_SM_LARGE_TILES    12u    /* large tiles in a block                    */
#define UW2_SM_VIEW_STRIDE    96u    /* `[0x5F6]` row step (0x60)               */
#define UW2_SM_VIEW_SIZE      (UW2_SM_VIEW_STRIDE * UW2_SM_VIEW_STRIDE)
#define UW2_SM_WINDOW_TILES   72u    /* 3×3 blocks (24·3)                          */
#define UW2_SM_LARGE_STRIDE   36u    /* 36×36 large tiles in the 3×3 window           */
#define UW2_SM_LARGE_N        (UW2_SM_LARGE_STRIDE * UW2_SM_LARGE_STRIDE)
#define UW2_SM_LARGE_ROW_BYTES 2u    /* 2 tiles per large tile per row         */
#define UW2_SM_WINDOW_BLOCKS  9u
#define UW2_SM_BLOCK_TABLE    0xA8Cu /* 1350 words ×2 (0x282C0: +0xA8C)            */
#define UW2_SM_BLOCK_RECS     (UW2_SM_PART_ROWS * UW2_SM_PART_COLS) /* 1350          */
#define UW2_SM_TEMPLATE_DS    0xB014u/* DS:0xB014 (6 templates of 144 B each)           */
#define UW2_SM_TEMPLATE_BYTES 144u   /* 12×12                                     */
#define UW2_SM_TEMPLATES      6u
#define UW2_SM_TEMPLATE_BASE  0x78u  /* first byte of the template (`0x28301`)           */
#define UW2_SM_SHEET_ROWS     0x80u  /* Chart: `1D83A: mov ax,0x80` → 128 tiles  */
#define UW2_SM_SMALL_TILES    128u   /* 128 tiles 8×8 from `0x1D61A(0x80)`          */
#define UW2_SM_TILE_BYTES     32u    /* 8 rows × 4 planes                      */
#define UW2_SM_SHEET_REC      11u    /* DATA1.LZW 11 (32768 B)                    */
#define UW2_SM_LARGE_REC      18u    /* DATA1.LZW 18 (1024 B = 256×4)             */
#define UW2_SM_COAST_REC      10u    /* DATA1.LZW 10 (512 B)                      */
#define UW2_SM_HASH_REC       12u    /* DATA1.LZW 12 (512 B)                      */
#define UW2_SM_COAST_SIZE     512u
#define UW2_SM_HASH_SIZE      512u
#define UW2_SM_LARGE_SIZE     1024u
#define UW2_SM_HASH_MOD       255u   /* `0x22BE0: mov cx,0xff`                    */
#define UW2_SM_HASH_STEP      0x13u  /* `0x22C32: lea ax,[si+0x13]`               */
#define UW2_SM_HASH_DISC      0x100u /* `0x22C64: es:[bx+si+0x100]`               */
#define UW2_SM_PORT_RECS      130u
#define UW2_SM_PORT_SIZE      20u
#define UW2_SM_PORT_FLAGS     0x13u
#define UW2_SM_PORT_KNOWN     0x10u  /* `0x2301C: test [bx+0x13],0x10`            */
#define UW2_SM_PORT_X         0u
#define UW2_SM_PORT_Y         2u
#define UW2_SM_DISC_RECS      100u
#define UW2_SM_DISC_SIZE      7u
#define UW2_SM_DISC_FLAGS     6u
#define UW2_SM_DISC_SIGHTED   0x40u  /* `0x2304A: test [bx+6],0x40`               */
#define UW2_SM_DISC_X         0u
#define UW2_SM_DISC_Y         2u
#define UW2_SM_DISC_OFF       0x6E74u /* slot: discoveries records = DS:0x7C9C        */

/* Chart (overview `0x1D709` and close-up `0x1D810`) */
#define UW2_SM_CHART_COLS     90u    /* `1D78A: mov cx,0x5A`                      */
#define UW2_SM_CHART_ROWS     45u    /* `1D79C: cmp [bp-4],0x2D`                  */
#define UW2_SM_CHART_ROW_BYTES 12u   /* `1D732: mov ax,0x0C`                      */
#define UW2_SM_CHART_BYTES    (UW2_SM_CHART_ROWS * UW2_SM_CHART_ROW_BYTES) /* 540  */
#define UW2_SM_CHART_MAPOFF   30u    /* DS:0x8D7 in image                         */
#define UW2_SM_CHART_X0       0x32
#define UW2_SM_CHART_Y0       0x32
#define UW2_SM_CHART_CELL     6
#define UW2_SM_CHART_EXT      0x22Au /* 540 + 14: slot 0x144..0x36D (DS:0xF6C..)  */
#define UW2_SM_CHART_BLOCKS   4u
#define UW2_SM_CHART_FILL     9u     /* color of the box of an undiscovered block (0x22A98)  */
#define UW2_SM_CHART_BLOCK_PX (UW2_SM_BLOCK_TILES * 8u) /* 192                   */
#define UW2_SM_CHART_BX       0x0Cu  /* x in BYTES: 0x0C and 0x24 → 96 and 288 px     */
#define UW2_SM_CHART_BX2      0x24u
#define UW2_SM_CHART_BY1      8u
#define UW2_SM_CHART_BY2      0xC8u

/* Selector cursor `0x158EB` */
#define UW2_SM_PICK_KEY_RIGHT 0x1Cu  /* '6' = 0x36 too                           */
#define UW2_SM_PICK_KEY_LEFT  0x1Du  /* '4' = 0x34 too                           */
#define UW2_SM_PICK_KEY_UP    0x1Eu  /* '8' = 0x38 too                           */
#define UW2_SM_PICK_KEY_DOWN  0x1Fu  /* '2' = 0x32 too                           */
#define UW2_SM_PICK_KEY_ENTER 0x0Du
#define UW2_SM_PICK_KEY_ESC   0x1Bu
#define UW2_SM_PICK_KEY_ZERO  0x30u
#define UW2_SM_PICK_CURSOR_DS 0xA568u /* cursor cell                           */
#define UW2_SM_PICK_PREV_DS   0xA562u
#define UW2_SM_PICK_VALID_DS  0xA558u /* cell taken with the mouse                       */

/* One block of the close-up view: parameters of 0x1D47E (mode 0) after mod 90. */
typedef struct {
    unsigned row;       /* block row (0..45; 45 — reading past the map, see the report) */
    unsigned col;       /* block column = colRaw mod 90                          */
    unsigned part;      /* 3*(row/45) + col/30                                    */
    unsigned block_row; /* row mod 45                                             */
    unsigned block_col; /* col mod 30                                             */
    unsigned top_row;   /* clamp(block_row−1, 0, 42) — top of the 3×3 window             */
    unsigned top_col;   /* clamp(block_col−1, 0, 27)                              */
    unsigned start_row; /* 24, and at the part edge 0/48 — where to take the block from the view   */
    unsigned start_col;
    int charted;        /* `DS:0xF6C` bit at (row, col) — block is mapped           */
    int drawable;       /* part < 3 and row < 45 — the window is assembled                 */
} uw2_sm_cell_info;

/* Block climate: 0 — 0x10, 44 — 0x10, 14..30 — 0, otherwise 8 (`0x221E0`, 0x22F6D). */
unsigned uw2_sm_climate(unsigned block_row);

/* 12×12 block template (`DS:0xB014 + n*144`; 0x22D12). */
int uw2_sm_template(const uint8_t *tmpl_ds, size_t tmpl_size, unsigned n,
                    uint8_t out[UW2_SM_TEMPLATE_BYTES]);

/* One `WORLDMAP` block (`0x22CBB`..`0x22DCB`): header byte, template, 18 B mask
 * (MSB — first), replacements. Returns 1 on success, 0 — skip/error
 * (header < 0x78 or out of data; then out is left untouched). */
int uw2_sm_block(const uint8_t *part, size_t part_size, unsigned block_index,
                 const uint8_t *tmpl_ds, size_t tmpl_size,
                 uint8_t out[UW2_SM_TEMPLATE_BYTES]);

/* Top-left block of the 3×3 window (top_row 0..42, top_col 0..27) → 36×36 large
 * tiles: three blocks per row, step 36 (`0x22CAA`). */
int uw2_sm_read_large(const uint8_t *part, size_t part_size, unsigned top_row,
                      unsigned top_col, const uint8_t *tmpl_ds,
                      size_t tmpl_size, uint8_t out[UW2_SM_LARGE_N]);

/* "Place" (`0x22CAA`): 36×36 large → 72×72 tiles in the 96×96 view (step 0x60).
 * Large ≥ 0x10 — 4 tiles from the DATA1 18 table (≥ 0x34, otherwise 0); < 0x10 —
 * bits 8/4/2/1 → 0x41/0 (TL,TR,BL,BR). The view is zeroed. */
void uw2_sm_place(const uint8_t *large, const uint8_t *tiles,
                  size_t tiles_size, uint8_t view[UW2_SM_VIEW_SIZE]);

/* "Coast" (`0x221C0`/`0x222AD`): 72×72 of the window; land bits (tile ≥ 0x29) — FROM
 * THE LAID-OUT view (not from the updated one), window edge — by repetition; non-0 from
 * DATA1 10 (index of 8 neighbors | 0x100 for sea) → +block climate of the row, and if
 * the side neighbor (already updated) is 0x59, then +0x18. The view is updated in place. */
void uw2_sm_coast(uint8_t view[UW2_SM_VIEW_SIZE], const uint8_t *coast,
                  size_t coast_size, unsigned top_block_row);

/* Look up a record by (X,Y) in the hash table (`0x22BF6`/`0x22C4F`): column
 * (X+Y)%255, chain +0x13 modulo 255 until 0xFF; id < n and X/Y match.
 * Returns id or -1. */
int uw2_sm_lookup(const uint8_t *hash, size_t hash_size, unsigned table_off,
                  unsigned x, unsigned y, const uint8_t *recs,
                  size_t recs_size, unsigned rec_size, unsigned n);

/* "Fixtures" (`0x22EF9`): large ≥ 0x13 — 4 tiles as in the table; port
 * 0x10/0x12 and village 0x11 — known/spotted bits from the slot records,
 * otherwise 2×2 = climate (0x41/0x49/0x51) or 0x59 if the left is desert. */
void uw2_sm_fixed(uint8_t view[UW2_SM_VIEW_SIZE], const uint8_t *large,
                  const uint8_t *tiles, size_t tiles_size, const uint8_t *hash,
                  size_t hash_size, const uint8_t *ports, size_t ports_size,
                  const uint8_t *disc, size_t disc_size, unsigned part_no,
                  unsigned top_row, unsigned top_col);

/* Full 3×3 window assembly: place → coast → fixed into `view` (96×96). Returns 1. */
int uw2_sm_build_window(const uint8_t *part, size_t part_size, unsigned part_no,
                        unsigned top_row, unsigned top_col, const uint8_t *tmpl_ds,
                        size_t tmpl_size, const uint8_t *tiles, size_t tiles_size,
                        const uint8_t *coast, size_t coast_size, const uint8_t *hash,
                        size_t hash_size, const uint8_t *ports, size_t ports_size,
                        const uint8_t *disc, size_t disc_size,
                        uint8_t view[UW2_SM_VIEW_SIZE]);

/* Map bit (`DS:0xF6C` = slot +0x144): byte row*12 + col/8, bit 0x80>>(col&7).
 * row/col are the COLUMN/ROW of the bitmap; row 45 reads the next DS
 * bytes (slot 0x360..), like the game does (`0x1D8AD`). Out of buffer — 0. */
int uw2_sm_bit(const uint8_t *seen, size_t seen_size, unsigned row,
               unsigned col);

/* 2×2 "is the cell open" for (row, bm_col): bits (row..row+1, bm_col..bm_col+1)
 * without column wrap (`0x1D8AD`); row 45 reads past the map. */
int uw2_sm_chart_open(const uint8_t *seen, size_t seen_size, unsigned row,
                      unsigned bm_col);

/* Cell of 0x1D47E: colRaw%90, part, window top, where to take the block from, bit. */
int uw2_sm_chart_cell(const uint8_t *seen, size_t seen_size, unsigned row,
                      unsigned col_raw, uw2_sm_cell_info *out);

/* Selector cursor step (`0x159C4`/`0x159E4`/`0x159FE`/`0x15A17`): key — game
 * code (0x1C/0x36 right, 0x1D/0x34 left, 0x1E/0x38 up, 0x1F/0x32 down);
 * others — unchanged. Returns the new cell number row*cols+col. */
unsigned uw2_sm_pick_step(unsigned cell, unsigned key, unsigned cols,
                          unsigned rows);

/* Cell under the mouse (`0x15787`): col = (mx−50−6)/6 (to -1 → 89), row = (my−50−6)/6;
 * valid when 0≤col<cols and 0≤row<rows−1 (row 44 is not taken by the mouse). */
int uw2_sm_pick_mouse(int mx, int my, unsigned cols, unsigned rows,
                      unsigned *cell);

#endif /* UW2_SEAMAP_H_INCLUDED */

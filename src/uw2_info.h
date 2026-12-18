/* uw2_info.h - Info tab items: **Discovery** (`0x21038` →
 * `0xFC4:0xD839` = `0x1D479` → `call 0x1CDFD`) and **the discovery panel**
 * (`0x2DFF:0x6EA7` → `0x34E97` → `0x34D7D`). Data and models WITHOUT SDL.
 *
 * Report — `notes/findings/port-screen.md` §29. Everything from the CODE (verified
 * by `tools\infocheck.py` section 1):
 *
 * List (`0x1CDFD`):
 *   1CE07  al = 0 ; lcall 0,0x5A22        ; 100 records of 7 B: DS:0x7C9C
 *                                         ; = slot +0x6E74 (discoveries)
 *   1CE15  test byte [si+6],0x80 ; jne → skip
 *   1CE1B  test byte [si+6],0x40 ; je  → skip
 *   1CE21  test byte [si+6],0x20 ; je  → skip
 *   1CE27  word[bx+0x73A] = di ; count++   ; bx = count·2 — numbers for the list
 *   1CE49  ax = 0x92 ; dx = count ; call 0x15544   ; COMMON list, type 18|0x80
 *   1CE56  result != -1 → 1CE3E: si = result·2 ;
 *          ax = word[si+0x73A] ; lcall 0x2DFF:0x6EA7   ; discovery panel
 *          and the list again (`0x1CE49`); -1 — exit
 *
 * Panel (`0x34E97` = `[0x7F56] = al ; call 0x34D7D`):
 *   34DB3  0x721A(ax=0x0F, dx=0x20, bx=0x26, style 0, 0x110)
 *          ; ★ column 15, y 32, 38 columns, 272 → window (120,32) 304×272
 *          ; (argument order `ax`=column, `dx`=y, `bx`=width — as in
 *          ;  `0x756C`; session 21 correction, see below)
 *   34DC8  bl = record[0x19] ; ax = 0x11 ; dx = 0x30 ; call 0x7A6D
 *          ; KAO picture `0x80 + n` (small, 48×48) at (136, 48)
 *   34DD9  lcall 0,0x41C7(DS:0xBD11)      ; ESC C0 ESC B7 — text colors
 *   34DE2  cursor 0x44CE(0x18, 0x30) ; 0x4977(DS:0xBD18 = "ESC C1%s ESC C0",
 *          record+0)                        ; name at (192, 48)
 *   34DFD  cursor 0x44CE(0x18, 0x48) ; message 0x567 (1383) "%s" with
 *          DS:0xAC2[SLOT RECORD[6] & 7]   ; discovery TYPE at (192, 72)
 *   34E1F  cursor 0x44CE(0x18, 0x58) ; message 0x568 (1384)
 *          "Value ESC C2%s ESC C0" with the rating from MENU.DAT record 34, item
 *          (SLOT RECORD[5] / 0x19)        ; «Value D/C/B/A/"^» at (192, 88)
 *   34E47  [0x87FA] = 0x32, [0x87F6] = 0x10, [0x87F8] = 0x11
 *   34E59  cursor 0x44CE(0x11, 0x70) ; 0x4977(DS:0xBD21 = "%s", record+0x1A)
 *                                         ; description from (136, 112), field 17..50,
 *                                         ; step 16
 *   34E71  if record[0x19] == 0x1C → message 0x58A (1418)
 *   34E82  lcall 0xFC4:0x4638 (key wait) ; 0x7690 ; [0x87F6] = 0x12
 *
 * **Two data sources (important):**
 *  * SLOT RECORD (`+0x6E74 + 7·n`, pointer — `0:0x5A22(n)` → `si`): byte `+6`
 *    = discovery flags (0x80 skip, 0x40 visible, 0x20 known, low 3 bits
 *    — TYPE), byte `+5` = rating (index = `value / 25`);
 *  * `COLONY.DAT` record (100 × 0x125 B, read by `0x34D60` = `0x125·n`):
 *    `+0` name (25 B), `+0x19` number of the small KAO picture (`0x80 + n`),
 *    `+0x1A` description.
 *    The other fields of `COLONY.DAT` (`+5`, `+6`, etc.) are NOT read by the panel.
 *  * `+0x19 == 0x1C` — special case: for record 28 «Angkor Wat» the picture number
 *    happened to be 0x1C, and the code appends message 1418 (continuation of the description).
 */
#ifndef UW2_INFO_H_INCLUDED
#define UW2_INFO_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_save.h"
#include "uw2_text.h"
#include "uw2_shipinfo.h"   /* `UW2_DS_OFFSET`, `uw2_si_fmt`, `UW2_SI_STR` */

#define UW2_INF_DISC_N        100u    /* `1CE37: cmp di,0x64`                  */
#define UW2_INF_DISC_SIZE     7u      /* `1CE34: add si,7`                     */
#define UW2_INF_DISC_FLAGS    6u      /* flags byte                            */
#define UW2_INF_DISC_OFF      0x80u   /* `1CE15: test ...,0x80` — skip         */
#define UW2_INF_DISC_VISIBLE  0x40u   /* `1CE1B: test ...,0x40` — required     */
#define UW2_INF_DISC_KNOWN    0x20u   /* `1CE21: test ...,0x20` — required     */
#define UW2_INF_DISC_TYPEMASK 7u      /* `34E0B: and bx,7` — discovery type    */
#define UW2_INF_DISC_LISTTYPE 0x92u   /* `1CE49: mov ax,92h` — type 18 | 0x80  */
#define UW2_INF_DISC_INDEX    0x73Au  /* `1CE2C: word[bx+0x73A]` — numbers     */

/* `COLONY.DAT` record (`0x34D60`: `ax = 0x125; imul n`). */
#define UW2_INF_COLONY_REC    0x125u
#define UW2_INF_COLONY_N      100u
#define UW2_INF_REC_NAME      0u
#define UW2_INF_REC_NAME_MAX  25u     /* name field up to +0x19                */
#define UW2_INF_REC_KAO       0x19u   /* number of the small KAO picture       */
#define UW2_INF_REC_DESC      0x1Au   /* description                           */
#define UW2_INF_REC_SPECIAL   0x1Cu   /* `34E71: cmp byte [bp-217],1Ch`        */
#define UW2_INF_GRADE_DIV     25u     /* `34E2D: mov cl,19h; div cl`           */

/* Discovery record IN THE SLOT (`+0x6E74 + 7·n`; `si` = `0:0x5A22(n)`). */
#define UW2_INF_SLOT_VALUE    5u      /* byte +5 — rating                      */
#define UW2_INF_SLOT_FLAGS    6u      /* byte +6 — flags and type              */

/* --- Info item 2 "Item" (`0x21030` → `call 0x2A31B`) ---------------------
 *   21031  push cs ; call 0x2A31B        ; image 0x2A31B (SEG2, IP 0xBD2B)
 *   2A371  lcall 0xFC4,0x335C            ; image 0x12F9C — BUILDING THE LIST:
 *           di = 0 ; si = 0 ; while si < 0x14 (20):
 *             al = byte [si + 0x2BE9]    ; = slot +0x1DC1 (UW2_SAVE_OFS_ITEMS)
 *             if al == 0xFF → skip
 *             word[0x73A + 2·di] = al ; di++        ; item numbers
 *           ax = di                              ; their count
 *   2A378  0x2DFF:0x5E1A(0x21, &[bp-0x104], &[bp-4])  ; MENU.DAT record 33
 *   2A387  ax = 0x8D ; dx = count ; lcall 0xFC4,0x5904
 *                                        ; COMMON list, type 13 | 0x80 (items)
 *   2A393  -1 — exit ; otherwise 2A326: bx = choice<<1 ;
 *          al = byte [bx+0x73A]          ; item number
 *          2A32E  al, dx = 1, call 0x29D47    ; window (0x30,0x80) 0x0C×0xB0 style 1
 *                                             ; + card `0x29BE4`
 *          2A335  ax = 0x108, dx = 2, bx = &[bp-4], call 0x20CAE
 *                                             ; menu of 2 items (wrapper `0x20CAE`
 *                                             ; → `0xFC4:0x41F1` = normal menu)
 *          2A343  choice 0 → `0x29D85`, 1 → `0x2A2C4`, otherwise 0x7690 → the list again
 * Not ported: the card `0x29D47`/`0x29BE4`, actions `0x29D85` (examine:
 * `[di+0x15] & 0x0F < 7`, otherwise message 0x94 = 148), `0x2A2C4`. */
#define UW2_INF_ITEMS_N       20u     /* `12FB8: cmp si,0x14`                  */
#define UW2_INF_ITEMS_EMPTY   0xFFu   /* `12FA8: cmp al,0FFh` — empty          */
#define UW2_INF_ITEM_LISTTYPE 0x8Du   /* `2A389: mov ax,8Dh` — type 13 | 0x80  */
#define UW2_INF_ITEM_DESC     0x94u   /* `29DA2: mov ax,94h` — «cannot equip» */
#define UW2_INF_ITEM_KIND     0x15u   /* `29D95: [di+0x15] & 0x0F < 7`         */
#define UW2_INF_ITEM_MENU     0x108u  /* `2A335: mov ax,108h`, 2 items         */

/* Discovery types: `DS:0xAC2`, 7 pointer words + an empty 8th. */
#define UW2_INF_DS_TYPES      0x0AC2u
#define UW2_INF_TYPES         7u
#define UW2_INF_DS_NAME       0xBD18u /* «ESC C1 %s ESC C0»                    */
#define UW2_INF_DS_DESC       0xBD21u /* «%s»                                  */
#define UW2_INF_DS_COLORS     0xBD11u /* «ESC C0 ESC B7»                       */
#define UW2_INF_MENU_GRADES   34u     /* MENU.DAT record 34: D, C, B, A, «"^»  */
#define UW2_INF_GRADES        5u      /* `[0xC76A]` — line count of record 34  */

/* Rating: messages 1383 (type) and 1384 (value) — in the second bank. */
#define UW2_INF_E_TYPE        1383u   /* «%s»                                  */
#define UW2_INF_E_VALUE       1384u   /* «Value ESC C2%s ESC C0»               */
#define UW2_INF_E_EXTRA       1418u   /* added when the KAO number is 0x1C     */

/* Panel window: `34DB3: mov ax,0x110; push` (h), `34DBA: mov ax,0x0F; mov dx,0x20;
 * mov bx,0x26; lcall 0,0x721A` — the argument order of `0x721A` is the same as
 * for `0x756C`: **ax = column, dx = y, bx = width in columns**
 * (`0x1F3D6: ax=0x10, dx=0xA0, bx=0x24` → "Scrap" window (128,160) 288×128).
 * ★ SESSION 21 CORRECTION: previously this had col=0x26/w=0x0F — window (304,32)
 * 120×272, and the panel content (KAO at 136..184, name in column 24, description
 * 17..50) did not fit in it. Correct: **column 0x0F (x 120), width 0x26
 * (38 columns = 304 px)** — window (120,32) 304×272, content inside. */
#define UW2_INF_WIN_COL       0x0Fu   /* 15 → x 120  (`34DBA: mov ax,0Fh`)     */
#define UW2_INF_WIN_Y         0x20u   /* 32          (`34DBD: mov dx,20h`)     */
#define UW2_INF_WIN_W         0x26u   /* 38 columns = 304 px (`34DC0: bx=26h`) */
#define UW2_INF_WIN_H         0x110u  /* 272         (`34DB3: mov ax,110h`)    */
#define UW2_INF_WIN_STYLE     0u

/* Panel output points (column, y). */
#define UW2_INF_KAO_COL       0x11    /* `34DCE: mov ax,11h` — picture         */
#define UW2_INF_KAO_Y         0x30
#define UW2_INF_KAO_BASE      0x80u   /* `7A8A: add cx,80h` — small KAO        */
#define UW2_INF_NAME_COL      0x18
#define UW2_INF_NAME_Y        0x30
#define UW2_INF_TYPE_COL      0x18
#define UW2_INF_TYPE_Y        0x48
#define UW2_INF_VALUE_COL     0x18
#define UW2_INF_VALUE_Y       0x58
#define UW2_INF_DESC_COL      0x11
#define UW2_INF_DESC_Y        0x70
#define UW2_INF_DESC_LEFT     0x11u   /* `34E53: [0x87F8] = 11h`               */
#define UW2_INF_DESC_RIGHT    0x32u   /* `34E47: [0x87FA] = 32h`               */
#define UW2_INF_DESC_STEP     0x10u   /* `34E4D: [0x87F6] = 10h`               */
#define UW2_INF_STEP_AFTER    0x12u   /* `34E8C: [0x87F6] = 12h` (exit)        */

/* Discovery list (`0x1CDFD`): `COLONY.DAT` record numbers in the order in which
 * the code puts them (`word[0x73A + 2i]`). Returns the number of records. */
unsigned uw2_inf_disc_list(const uw2_save *s, unsigned slot, unsigned *out,
                           unsigned out_n);

/* Item list (`0xFC4:0x335C` = image `0x12F9C`): 20 bytes of slot
 * `+0x1DC1` (`DS:0x2BE9`), `0xFF` — empty; numbers — in `word[0x73A + 2i]`.
 * Returns the number of items (our slot has 2 — 21 "Sextant" and 24
 * "Telescope"). */
unsigned uw2_inf_item_list(const uw2_save *s, unsigned slot, unsigned *out,
                           unsigned out_n);

/* One discovery record: panel fields from TWO sources (see the header). */
typedef struct {
    unsigned rec;                   /* record number (0..99)                 */
    int      flags;                 /* byte +6 of the SLOT record            */
    unsigned type;                  /* `flags & 7` — discovery type          */
    unsigned value;                 /* byte +5 of the SLOT record            */
    unsigned grade;                 /* `value / 25` — rating index           */
    unsigned kao;                   /* byte +0x19 of the COLONY.DAT record    */
    unsigned kao_rec;               /* `0x80 + kao` — KAO record             */
    int      special;               /* 1 — `kao == 0x1C` (message 1418)       */
    char     name[32];              /* COLONY.DAT `+0`, up to 25 B            */
    char     desc[320];             /* COLONY.DAT `+0x1A`                     */
} uw2_inf_disc;

/* Parse record `rec`: flags and rating — from the SLOT record (`+0x6E74 + 7·rec`),
 * name, picture number and description — from `COLONY.DAT` (100 × 0x125 B). Returns
 * 1 on success. */
int uw2_inf_disc_read(const uw2_save *s, unsigned slot, unsigned rec,
                      const uint8_t *colony, size_t colony_size,
                      uw2_inf_disc *out);

/* Discovery type: `DS:0xAC2[idx]` — 7 names: Cultural Artifact, Monument,
 * Exotic Animal, Plant, Ruins, Monster, Natural Wonder (index 7 is empty, but
 * `and bx,7` allows it). NULL if the image is absent. */
const char *uw2_inf_disc_type(const uint8_t *image, size_t image_size,
                              unsigned idx);

/* Rating: item `idx` of `MENU.DAT` record 34 («D», «C», «B», «A», «"^»). NULL
 * if the bank is absent. */
const char *uw2_inf_disc_grade(const uw2_text_bank *menu, unsigned idx);

/* Ready-made discovery panel: what is printed and where. */
typedef struct {
    unsigned win_col, win_y, win_w, win_h, win_style;
    int      kao_x, kao_y;          /* pixels: `8·0x11`, `0x30`              */
    unsigned kao_rec;
    int      name_x, name_y;
    int      type_x, type_y;
    int      value_x, value_y;
    int      desc_x, desc_y;
    unsigned desc_left, desc_right, desc_step;
    char     name[32];
    char     type[48];
    char     value[64];             /* ready-made «Value …» string           */
    char     desc[320];
    int      extra;                 /* 1 — append message 1418               */
} uw2_inf_panel;

/* Build the panel for record `rec` (messages — from `msg2` = MESSAGE2.DAT,
 * ratings — from `menu` = MENU.DAT, types — from the image, flags/rating — from the slot).
 * Returns 1 on success. */
int uw2_inf_panel_get(const uw2_save *s, unsigned slot, const uint8_t *colony,
                      size_t colony_size, unsigned rec, const uint8_t *image,
                      size_t image_size, const uw2_text_bank *msg2,
                      const uw2_text_bank *menu, uw2_inf_panel *out);

/* --- Info item 5 "Chart" (`0x21048` → `0xFC4:0xDBD0` = `0x1D810`) --------
 *   1D810  world read: 0x1D61A(0x80, buffer 0x1000) — grid unpacking
 *          (4 nibbles → 4 values of 2 bits via the table `DS:0xAC68`,
 *          8 cells per byte), 0x1D709 — map drawing, 0x98B1/0x7F7 — scene
 *   1D711  lcall 0,0x98B1            ; clear the screen
 *   1D716  ax=0 ; dx=0 ; bx=0x19 ; lcall 0,0x58B7   ; GRAPH.DAT frame 25
 *   1D726  si = 0x5A − byte [0x8D7]  ; starting column (map shift)
 *   1D730  di = 0 (column 0..0x59) ; [bp-4] = 0 (row 0..0x2C)
 *   1D732  al = byte [0xF6C + 12·row + (si>>3)]  ; 12 B per row
 *   1D752  cl = si & 7 ; dx = 0x80 >> cl ; test dx, al
 *          bit IS SET → cell open → skip (1D789)
 *          otherwise: 0x1E5F:0x3BB5(x1 = 0x32+6·col, x2 = 0x37+6·col,
 *                               y1 = 0x32+6·row, y2 = 0x37+6·row, color 0x0D)
 *   1D789  si++ ; si %= 90 ; di++ ; while di < 90
 *   1D799  row++ ; while row < 45
 *   1D7A2  SHIP: ax = 0x18·[0x8D7] + word[[0xC76E]] ; idiv 0x870 (2160) → dx ;
 *          x = (dx − 0xC)/4 + 0x32 ; y = (word[[0xC76E]+2] − 0xC)/4 + 0x32
 *   1D7E5  6 lines: 0x1E5F:0x3861(x, y+i, x+5, y+i, color 0x0B)
 *   1D801  lcall 0,0x988D(DS:0xAB3E)
 *
 * All near data (`[0x8D7]`, `DS:0xF6C`, `[0xC76E]`) is BSS: zeros at the start
 * of the game. The port takes them from the image (as is) and provides keys for the checks. */
#define UW2_INF_CHART_COLS     90u    /* `1D78A: mov cx,0x5A`                  */
#define UW2_INF_CHART_ROWS     45u    /* `1D79C: cmp [bp-4],0x2D`              */
#define UW2_INF_CHART_X0       0x32   /* `1D77C: add ax,0x32`                  */
#define UW2_INF_CHART_Y0       0x32   /* `1D766: add ax,0x32`                  */
#define UW2_INF_CHART_CELL     6      /* `1D772: mov bx,6` — cell step         */
#define UW2_INF_CHART_COLOR    0x0Du  /* `1D76C: mov ax,0x0Dh`                 */
#define UW2_INF_CHART_SHIP_N   6u     /* `1D7FC: cmp di,6`                     */
#define UW2_INF_CHART_SHIP_XOR 0x0Bu  /* `1D7E6: mov ax,0x0Bh` — marker color */
#define UW2_INF_CHART_SEEN_ROW 12u    /* `1D732: mov ax,0x0C; imul row`        */
#define UW2_INF_CHART_SEEN_DS  0x0F6Cu/* `1D74C: mov al,[bx+0xF6C]`           */
#define UW2_INF_CHART_PANEL    0x870u /* `1D7A2: mov cx,0x870` = 2160          */
#define UW2_INF_CHART_K        0x18u  /* `1D7A5: mov al,0x18`                  */
#define UW2_INF_CHART_HALF     0x0Cu  /* `1D7B6: sub ax,0x0Ch`                 */
#define UW2_INF_CHART_FRAME    0x19u  /* `1D719: mov bx,0x19` — GRAPH.DAT 25   */
#define UW2_INF_DS_MAPOFF      0x08D7u/* map shift byte `[0x8D7]`             */

/* Map cell (`0x1D709`): rectangle [x1..x2] × [y1..y2] (inclusive);
 * 6×6 pixels, step 6 from (0x32, 0x32). */
void uw2_inf_chart_cell(unsigned col, unsigned row, int r[4]);

/* The "cell open" bit in `DS:0xF6C` (12 B per row, 45 rows): the column is
 * checked WITH THE SHIFT `[0x8D7]` — as in the loop (`si = (col + 0x5A −
 * map_off) % 90`, bit `0x80 >> (si & 7)` of byte `12·row + (si>>3)`). */
int uw2_inf_chart_seen(const uint8_t *seen, size_t seen_size, unsigned col,
                       unsigned row, unsigned map_off);

/* Ship marker (`1D7A2`..`1D7FF`): `fleet_x` = `word[[0xC76E]]`,
 * `fleet_y` = `word[[0xC76E]+2]`; returns the top-left point of the marker. */
void uw2_inf_chart_ship(unsigned fleet_x, unsigned fleet_y, unsigned map_off,
                        int *sx, int *sy);

/* --- Info item 6 "Port Map" (`0x21050` → `0xFC4:0xE08F` = `0x1DCCF`) ------
 *   1DCD8  lcall 0,0x98B1                  ; clear the screen
 *   1DCE4  0x1D61A(0x100, buffer [bp-0x2122])  ; unpack the world tile sheet
 *   1DCE8  di = ([0xE3C] + [0xE38]) / 0x18   ; cell row (div 0x18)
 *   1DCF9  [bp-4] = [0xE3A] + [0xE3E] ; si = /0x18  ; cell column
 *   1DD08  edge corrections (cmp dx,0x0C ; dec di/si)
 *   1DD31  four blits `0x1D47E`:
 *          (bx = di,   [bp+0xA] = si,   ax = 0x0C, dx = 0x08)   ; top left
 *          (bx = di+1, [bp+0xA] = si,   ax = 0x24, dx = 0x08)   ; top right
 *          (bx = di,   [bp+0xA] = si+1, ax = 0x0C, dx = 0xC8)   ; bottom left
 *          (bx = di+1, [bp+0xA] = si+1, ax = 0x24, dx = 0xC8)   ; bottom right
 *  1DD91  0x1E5F:0x3218(x = 0x1DF, y = 8, w = 0x60, h = 0x187)
 *  1DDA3  lcall 0,0x41C7(DS:0xAC98)       ; "ESC C7 ESC B0" — colors
 *  1DDAC  0x2DFF:0x5E1A(0x3A, &[bp-0x122], &[bp-0x22])  ; MENU.DAT 58: 12 houses
 *  1DDCC  loop over houses, `cmp si,7` — item 7 ("NPC") is skipped
 * `0x1D47E(bx = column, dx = y base, ax = x base IN BYTES, [bp+6] = mode
 * 2, [bp+8] = tile sheet, [bp+0xA] = row)`:
 *   1D48B  bx = bx mod 0x5A (90)
 *   1D492  mode 0: cell NOT open (`DS:0xF6C`, 12 B/row) →
 *          `0x906(x, y, 0x18, 0xC0, 9)`  ; fill 24×192 with color 9
 *   1D4E3  mode 2 → 1D596: cells 24×24 (`di = 24·col`, `row` from `[bp+0xA]`):
 *          tile = byte [[0x5F6]:[0x5F8] + 0x60·row + column] (96 cells per
 *          row!) → `tile<<5` + sheet → `0x3CA(x = ax − col0·24 + col,
 *          y = (row − row0)·8 + dx, w = 1 byte, h = 8)` — 8×8 tile
 *   1D617  retf 6
 * Window: 24 cells × 8 px = 192 px; four windows 2×2 = 48×48 cells (384×384 px)
 * at x = 0x0C·8 = 96 and 0x24·8 = 288, y = 8 and 0xC8 = 200.
 *
 * NOT ported: the pixels themselves — the tile sheet is provided by `0x1D61A` from
 * the world handle `[0x5EE]:[0x5F0]`, and the tile map — `[0x5F6]:[0x5F8]`; the port
 * has no such near data (the world/sea are not ported) — the same reason as for the
 * open cells of Chart (§31). */
#define UW2_INF_PMAP_CELLS      24u   /* `1D596: mov ax,0x18; imul di` — 24     */
#define UW2_INF_PMAP_CELL_PX    8u    /* 8×8 tile (`push 8`)                   */
#define UW2_INF_PMAP_ROWSTRIDE  0x60u /* `1D5BF: mov ax,0x60` — 96 cells       */
#define UW2_INF_PMAP_COLS       90u   /* `1D488: mov cx,0x5A` — mod 90         */
#define UW2_INF_PMAP_FILL       9u    /* `1D4C6: mov ax,9` — fill 24×192       */
#define UW2_INF_PMAP_FILL_W     0x18u /* `1D4CE: mov ax,0x18` — width 24 px    */
#define UW2_INF_PMAP_FILL_H     0xC0u /* height 192                            */
#define UW2_INF_PMAP_X_BYTES    0x0Cu /* `1DD3B: mov ax,0x0Ch` — left column */
#define UW2_INF_PMAP_X2_BYTES   0x24u /* `1DD54: mov ax,0x24h` — right         */
#define UW2_INF_PMAP_Y1         0x08u /* `1DD3E` — top                        */
#define UW2_INF_PMAP_Y2         0xC8u /* `1DD71` — bottom                     */
#define UW2_INF_PMAP_DS_TEXT    0xAC98u /* «ESC C7 ESC B0»                     */
#define UW2_INF_PMAP_MENU       58u   /* `1DDAC: mov ax,0x3Ah` — MENU.DAT 58   */
#define UW2_INF_PMAP_MENU_SKIP  7u    /* `1DDCC: cmp si,7` — «NPC» skipped     */

/* Four Port Map windows (`0x1DCCF`): r[k] = {x, y, w, h} in pixels;
 * x = 0x0C·8 and 0x24·8, y = 8 and 0xC8, size 24·8 = 192. */
void uw2_inf_portmap_windows(int r[4][4]);

/* Cell tile (col, row) from the tile map `[0x5F6]:[0x5F8]` (96 cells per
 * row): returns the tile number or −1 if the buffer is too small. */
int uw2_inf_portmap_tile(const uint8_t *tilemap, size_t size, unsigned col,
                         unsigned row);

/* --- WHAT EXACTLY `[0x5EE]`/`[0x5F6]` READ (established in session 19) -------
 * `[0x5F6]:[0x5F8]` — the map, step 0x60 (96): the same bytes as the city map
 *   `PORTMAP.LZW` (96×96), but at sea this is the world map. In the port this is
 *   **`DATA1.LZW` record 7**: 9216 B = 96 × 96 tile indices (min 0, max 255,
 *   233 distinct values) — matches the 256 tiles of the sheet.
 * `[0x5EE]:[0x5F0]` — the tile sheet: `0x1D61A(0x100, …)` consumes EXACTLY
 *   32768 B (128 B per row × 256) = **`DATA1.LZW` record 11**: 32768 B =
 *   256 tiles of 128 B each (16×16, 4 planes, 32 B per plane).
 * `0x1D61A(rows, buffer)` — nibble repacking: 4 nibbles → 4 values of
 *   2 bits via the table `DS:0xAC68` = {0,1,0,1,0,1,0,1,2,3,2,3,2,3,2,3}
 *   (= `(v>>3)<<1 | (v&1)`), writes `out[(row·8 + column)·4 + subrow]`,
 *   consuming 4 input bytes per output byte (reads 2 + skips 2,
 *   `1D6B7: add word [bp-0xA],2`); for `rows != 0x80` the fourth subrow
 *   of each of the 8 tiles of a row is overwritten with `0xFF` (`1D6EE`).
 *   Result for Port Map: 32768 B → 8192 B = 256 tiles 8×8 of 32 B each, byte
 *   = `row·4 + plane` (planes consecutive in a row).
 * `0x1E5F:0x3218(ax, bx, dx, push h)` — setting the CLIP WINDOW
 *   (`[0xB00C]=x1, [0xB00E]=y1, [0xB010]=x2, [0xB012]=y2`, bounds 0..0x27F and
 *   0..0x18F); Port Map sets it to x 96..479, y 8..391 — exactly the area of
 *   the four windows. */
#define UW2_INF_WORLD_MAP_REC    7u    /* DATA1.LZW — the 96×96 map            */
#define UW2_INF_WORLD_SHEET_REC  11u   /* DATA1.LZW — 32768 B sheet            */
#define UW2_INF_WORLD_MAP_BYTES  9216u /* 96 × 96 tile indices                 */
#define UW2_INF_WORLD_SHEET_BYTES 32768u /* 256 tiles of 128 B                  */
#define UW2_INF_WORLD_ROWS       0x100u/* `1DCE1: mov ax,0x100`                */
#define UW2_INF_TILE_SMALL_BYTES 32u   /* `1D5D6: shl ax,5` — 8×8 tile         */
#define UW2_INF_SMALL_TILES      256u  /* 8192 / 32                            */
#define UW2_INF_WORLD_CHART_ROWS 0x80u /* Chart: `1D83A: mov ax,0x80`          */

/* Table `DS:0xAC68` (16 B): 4 bits → 2 bits (`(v>>3)<<1 | (v&1)`). */
void uw2_inf_nibble_map(uint8_t tbl[16]);

/* `0x1D61A(rows, out)` — sheet unpacking: `src` — 128 B per row (256 rows
 * for Port Map, 128 for Chart), result — 32 B per 8×8 tile, byte
 * `row·4 + plane`. Returns the number of input bytes consumed or 0. */
size_t uw2_inf_map_unpack(const uint8_t *src, size_t src_size, unsigned rows,
                          uint8_t *out, size_t out_size);

/* Four Port Map windows for quadrant (qx, qy) — as `0x1DCCF` computes them:
 * windows k are at (96,8), (288,8), (96,200), (288,200), size 192×192, and
 * the base cell of a window is `24·(qx + (k&1))`, `24·(qy + (k>>1))`. */
void uw2_inf_portmap_view(unsigned qx, unsigned qy, int win[4][4],
                          unsigned cell0[4][2]);

/* Quadrant edge correction (`1DD0D`/`1DD22`): `dx = (pixel % 24)`;
 * if `dx < 12` and quadrant ≠ 0 → −1; if `dx >= 12` and quadrant == 3 → −1. */
unsigned uw2_inf_portmap_quarter(unsigned pixel, unsigned quarter);

#endif /* UW2_INFO_H_INCLUDED */

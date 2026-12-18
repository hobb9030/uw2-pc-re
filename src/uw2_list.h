/* uw2_list.h - GENERAL LIST `0xFC4:0x5904` = image `0x15544(type, count)`:
 * data, geometry and interaction WITHOUT SDL.
 *
 * Report — `notes/findings/port-screen.md` §23 (geometry and strings) and §24
 * (frame, scrollbar, key loop, number input). All from CODE:
 *
 *   1554D  [0xC172] = dx (number of entries)
 *   15551  [0xA568] = 0                       ; list cursor
 *   15557  [0xC1D8] = ax & 0x3F               ; type (low 6 bits)
 *   1555C  type == 0x12 → lcall 0x2DFF:0x6D4E  ; special enter/exit hook
 *   15566  lcall 0:0x4CBB ; call 0x1496C ; lcall 0:0x4CA3   ; window + selection
 *   15574  bx = 10 * type                      ; entry of table `DS:0x122C`
 *   1557D  ax = word[bx+0x122C]               ; v0
 *   15581  [bp-2] = (v0 + 1) << 3             ; X1 of rows (pixels)
 *   15589  di = word[bx+0x122E] + 0x20        ; Y1 of rows (pixels)
 *   15590  ax = word[bx+0x1232]               ; v3 — rows on screen
 *   15598  lcall 0:0x4B54(v3, count)          ; -> [0xA560] = min(v3, count)
 *   155A9  ax = word[bx+0x1234] + [0xA560]    ; v4 — first visible row
 *   155B1  if > count → v4 = count − [0xA560]
 *   155CB  rectangles `DS:0xC20C`: [0xA560] items,
 *            x1 = (v0+1)*8, x2 = x1 + word[bx+0x1230]*8,
 *            y1 = v1+0x20 + 16*i, y2 = y1 + 16
 *   15606  si = call 0x1541A(...)             ; selection (index or -1)
 *   1560B  type & 0x80 → 0x4CBB, 0x7690, 0x4CA3  ; redraw the screen
 *   15620  type & 0x40 and si != -1 → si = word[0x73A + si*2]
 *   1563F  ax = si — result
 *
 * Window (`0x1496C`):
 *   v0 = word[+0]; v1 = word[+2]; v2 = word[+4]; v3 = word[+6]
 *   14982  [bp-8] = v0 ; 14989 [bp-4] = v1 ; 14990 [bp-6] = v2 + 4 ;
 *   1499E  [bp-0xA] = d = 16*v3 + 0x28 (field height)
 *   149AD  `0x4E98(v0, v1, v2+4, d)` — SCREENSHOT (0x9EF reads A000:0),
 *          NOT drawing: the frame is drawn by the tiles below (§24.1)
 *   14A3F  `0x906(v0, v1, v2+4, d, 7)` — white field. CORRECTION §24: x = v0,
 *          not v0−1 (`14982 mov ax,[bx+0x122C]` → `14A4F push [bp-8]`)
 *   149B6  `[0x87F8] = v0 + 1` (text column), `[0x87FA] = v0 + v2 + 4`
 *   14A5A  frame — 18 calls `0x3D2` with tiles of record 14 DATA1.LZW
 *          (`0x39A0`..`0x3C20`) — `uw2_lst_frame_draw`
 *   14A29  scrollbar: `[0xC1D2] = (v0+v2+2)<<3`, `[0xC1D4] = v1+0x29`
 *
 * Cross-check with research (`fleet-info.md` §"The Fleet and Crew tabs"): type 0 —
 * x 480, y 64; type 1 — x 440, y 64; type 9 — x 368, y 208, 31 columns,
 * 10 rows. All three matched.
 */
#ifndef UW2_LIST_H_INCLUDED
#define UW2_LIST_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_save.h"
#include "uw2_text.h"

#ifndef UW2_DS_OFFSET
#define UW2_DS_OFFSET 0x36570u
#endif
#define UW2_LST_DS_OFFSET UW2_DS_OFFSET

#define UW2_LST_TYPES        21u      /* entries in `DS:0x122C` (0..20)         */
#define UW2_LST_TYPE_MASK    0x3Fu    /* `and al,0x3F`                         */
#define UW2_LST_FLAG_MAP     0x40u    /* result — index `[0x73A]`          */
#define UW2_LST_FLAG_REDRAW  0x80u    /* redraw the screen after selection     */
#define UW2_LST_DS_TABLE     0x122Cu  /* type table, 10 bytes per entry        */
#define UW2_LST_ENTRY        10u
#define UW2_LST_ROW_H        16u      /* `lea ax,[di+0x10]` — row step         */
#define UW2_LST_Y_ADD        0x20u    /* `add di,0x20`                         */
#define UW2_LST_H_ADD        0x28u    /* `add si,0x28` — field height          */
#define UW2_LST_FIELD_DX     0u       /* field starts at `v0` (§24.1; was 1)   */
#define UW2_LST_FIELD_W_ADD  4u       /* field width = `v2 + 4`                */
#define UW2_LST_TEXT_RIGHT_ADD 4u     /* `[0x87FA] = v0 + v2 + 4`              */
#define UW2_LST_TYPE_SPECIAL 0x12u    /* `cmp ax,0x12` — special hook          */
#define UW2_LST_WINDOW_MAX   10u      /* at most 10 rows on screen             */

/* List geometry for type `type` (low 6 bits) and `count` entries. */
typedef struct {
    unsigned type;                /* 0..19                                  */
    int      map_result;          /* bit 0x40 — result via `[0x73A]`        */
    int      redraw;              /* bit 0x80 — redraw the screen           */
    unsigned v0;                  /* `word[+0]`                              */
    unsigned v1;                  /* `word[+2]`                              */
    unsigned width_cols;          /* `word[+4]` — row width in columns     */
    unsigned max_rows;            /* `word[+6]` — rows on screen            */
    unsigned scroll;              /* `word[+8]` — first visible row         */
    unsigned rows;                /* `min(max_rows, count)` = `[0xA560]`     */
    unsigned col;                 /* `v0 + 1` — column where rows start    */
    unsigned y;                   /* `v1 + 0x20` — y of first row           */
    unsigned first_row;           /* `scroll` after correction (`0x155B1`)  */
    int      field_col;           /* `v0 − 1` — white field column         */
    int      field_y;             /* `v1`                                    */
    int      field_w;             /* `v2 + 4` — field width in columns     */
    int      field_h;             /* `16·v3 + 0x28` — field height          */
    unsigned text_col;            /* `[0x87F8] = v0 + 1`                     */
    unsigned text_right;          /* `[0x87FA] = v0 + v2 + 4`                */
} uw2_lst_geom;

/* Parse the `DS:0x122C` table entry for type `type` (low 6 bits) and
 * compute `rows`, `col`, `y`, the field and text bounds. `image` — image
 * `MAIN.EXE` (without 0x5600); if absent, the table from the code is used (`uw2_lst_table`).
 * Returns 1 on success. */
int uw2_lst_geom_get(unsigned type, unsigned count, const uint8_t *image,
                     size_t image_size, uw2_lst_geom *out);

/* Row hit rectangles (`DS:0xC20C`): `rows` items of 8 bytes each
 * (x1, x2, y1, y2). Returns the number of rectangles written. */
unsigned uw2_lst_hitboxes(const uw2_lst_geom *g, int out[][4]);

/* --- list rows (`0x148B6` + drawer table `DS:0xA5E0`) -------- */
/* `0x148B6` walks rows from `v4` to `min(v3, count)`: sets the cursor
 * `0x44CE(v0 + 1, v1 + 0x20 + 16i)`, takes the drawer from table `DS:0xA5E0` (4 bytes per
 * type — far pointer `0xFC4:NNNN`, i.e. image `0xFC40 + NNNN`),
 * calls it with `al` = record number (`word [0x73A + 2i]`), gets the
 * width in `ax`, and pads the row with spaces (`0x4790`) to `v2` columns. */
#define UW2_LST_DS_DRAWERS   0xA5E0u  /* 20 far pointers, 4 bytes per type     */
#define UW2_LST_DRAWER_SEG   0x0FC4u  /* segment of all drawers                */
#define UW2_LST_DRAWER_IMG   0x0FC40u /* image = 0xFC40 + offset               */
#define UW2_LST_DS_GOODS     0x092Au  /* goods names (word pointers)           */
#define UW2_LST_DS_DUTY      0x0A1Eu  /* duty names (word pointers)            */
#define UW2_LST_DS_FMT_SHIP  0xA586u  /* "%s" — ship name (type 0)             */
#define UW2_LST_DS_FMT_GOODS 0xA59Cu  /* "%6d" — quantity (type 1)             */
#define UW2_LST_DS_SPACE     0xA59Au  /* " " — goods padding to 15 columns     */
#define UW2_LST_DS_FMT_MATE  0xA5AAu  /* "%s %s" — first and last name (type 6) */
#define UW2_LST_DS_COL_CAP   0xA5B0u  /* "C6" — captain (type 9)               */
#define UW2_LST_DS_COL_PLAIN 0xA5B4u  /* "C0" — other (type 9)                 */
#define UW2_LST_DS_SPACE1    0xA5B8u  /* " " — sailor padding to 9 columns     */
#define UW2_LST_GOODS_PAD    15u      /* `cmp si,0xF` — goods name width       */
#define UW2_LST_GOODS_LEN    0x15u    /* type 1 drawer returns 21              */
#define UW2_LST_MATE_PAD     9u       /* `cmp si,9` — sailor name width        */
#define UW2_LST_GOODS_TOTAL  50u      /* `DS:0x79E` = `[0x73A] + 100` — totals */
#define UW2_LST_SAILOR_LEN   9u       /* sailor name 9 bytes, surname at +9    */

/* Other drawers (§25.3): image string tables and formats.
 *   type 4  `0x144C9`: `DS:0xA5A0` "%-17s %5d" — instance name and remaining
 *          space (`inst+0x16` − `0x5A8A`, ship load), width 0x17;
 *   type 7  `0x14631`: instance name + spaces up to 17 (`DS:0xA5BE`) +
 *          `DS:0xA5C0` "%4d/%4d" (crew `word[slot]`, bunks `inst+0x14`),
 *          width 0x1A;
 *   type 11 `0x14696`: name + spaces up to 17 (`DS:0xA5C8`) + `DS:0xA5CA`
 *          "%4d/%4d" (water/10, water/10 + free space), width 0x1A;
 *   type 10 `0x1438E`: "C2" (`DS:0xA589`) on wear + "%s" (`DS:0xA58D`) +
 *          "C0" (`DS:0xA590`), width = len + 2;
 *   type 13 `0x14737`: "C2*C0" (`DS:0xA5D2`) if `item+0x15 & 0x10`, else
 *          " " (`DS:0xA5DA`), then item name, width = len + 1;
 *   type 19 `0x147E7`: `DS:0xA5DC` "%4d" — fleet number, width 4. */
#define UW2_LST_DS_FMT_SPACE 0xA5A0u  /* "%-17s %5d" (type 4)                   */
#define UW2_LST_DS_MARK_WEAR 0xA589u  /* "C2" — wear marker (type 10)          */
#define UW2_LST_DS_FMT_INST  0xA58Du  /* "%s" — instance name (type 10)        */
#define UW2_LST_DS_COL_RESET 0xA590u  /* "C0" (type 10)                         */
#define UW2_LST_DS_FMT_MATE2 0xA594u  /* "%s %s" — sailor (types 3 and 12)     */
#define UW2_LST_DS_PAD17_A   0xA5BEu  /* " " — padding to 17 (type 7)          */
#define UW2_LST_DS_FMT_CREW  0xA5C0u  /* "%4d/%4d" — crew/bunks (type 7)       */
#define UW2_LST_DS_PAD17_B   0xA5C8u  /* " " — padding to 17 (type 11)         */
#define UW2_LST_DS_FMT_WATER 0xA5CAu  /* "%4d/%4d" — water (type 11)           */
#define UW2_LST_DS_MARK_ITEM 0xA5D2u  /* "C2*C0" — item marker (type 13)       */
#define UW2_LST_DS_MARK_PLAIN 0xA5DAu /* " " (type 13)                         */
#define UW2_LST_DS_FMT_FLEET 0xA5DCu  /* "%4d" — fleet number (type 19)        */
#define UW2_LST_PAD17        17u      /* `cmp [bp-2],0x11`                     */
#define UW2_LST_TYPE4_LEN    0x17u    /* type 4 drawer returns 23              */
#define UW2_LST_TYPE7_LEN    0x1Au    /* types 7 and 11 return 26              */
#define UW2_LST_TYPE19_LEN   4u       /* type 19 returns 4                     */

/* Tables of word pointers in the image (word = DS offset of the string):
 *   type 8  `DS:0x990` (goods type: Spice…), type 17 `DS:0x9CE` (guns),
 *   type 15 `DS:0xAA0` (hull material), type 16 `DS:0xAAC` (figure). */
#define UW2_LST_DS_TBL_GOODSTYPE 0x0990u
#define UW2_LST_DS_TBL_GUNS       0x09CEu
#define UW2_LST_DS_TBL_MATERIAL   0x0AA0u
#define UW2_LST_DS_TBL_FIGURE     0x0AACu
#define UW2_LST_TBL_MAX      32u      /* maximum number of entries we read     */

/* Type 13 (`0x5A32` = `DS:0x7F58 + 0x16·n`): item records in the SLOT;
 * `0x7F58 − 0xE28` = slot `+0x7130`, counter — byte `DS:0x7F56` = slot
 * `+0x712E`. "Equipped/in use" flag — bit 0x10 of byte `+0x15`. */
#define UW2_LST_ITEMS_OFS    0x7130u
#define UW2_LST_ITEMS_SIZE   0x16u
#define UW2_LST_ITEMS_MAX    30u
#define UW2_LST_ITEMS_FLAG   0x15u
#define UW2_LST_ITEMS_USED   0x10u
#define UW2_LST_ITEM_NAME    0u

/* Type 5 (`0x59EE` = `DS:0x5D68 + 0x14·n`, name shifted by +4): port name —
 * same as in the port panel (slot `+0x4F40`). */
#define UW2_LST_PORTS_OFS    0x4F40u
#define UW2_LST_PORT_SIZE    0x14u
#define UW2_LST_PORT_NAME    4u

/* Type 18 (`0x2DFF:0x6D70(record, buffer)`): reads a record of `0x125` bytes from
 * `COLONY.DAT` (100 records, name at the start of the record) — "Discovery Item". */
#define UW2_LST_COLONY_REC   0x125u
#define UW2_LST_COLONY_N     100u

/* Type 20 (`0x147F7`: `lcall 0x2DFF:0x5D46(record + 0x1D1)`): text
 * of `MESSAGE.DAT` message with number `465 + record` (0x1D1 = 465; reader
 * `0x33D36` itself selects the bank by "number ≥ 1000"), width 0x0E. */
#define UW2_LST_TYPE20_MSG   0x1D1u
#define UW2_LST_TYPE20_LEN   0x0Eu

/* Table `0x59DE(al)` = `DS:0x5C3C + 0x0C·n` = slot `+0x4E14` (12 B):
 * needed by the type 10 drawer (wear marker) — taken from `inst+0x11`. */
#define UW2_LST_TYPES_OFS    0x4E14u
#define UW2_LST_TYPES_SIZE   0x0Cu

/* Window header (`0x14E29`..`0x14E6D`): the string is `MENU.DAT` record 47,
 * item numbered by the list TYPE; printed with format `DS:0xA634`
 * = "ESC C0 ESC B7 %s" (black on white field) at column
 * `v0 + (c2 − width + 2)/2`, y = v1 + 4. */
#define UW2_LST_MENU_TITLES  47u      /* MENU.DAT record with headers           */
#define UW2_LST_DS_FMT_TITLE 0xA634u  /* "\x1bC0\x1bB7%s"                      */
#define UW2_LST_TITLE_Y_ADD  4u       /* `0x14E58: add dx,4`                   */

/* Header line of list type `type` from record 47 of `MENU.DAT` (bank
 * `UW2_TEXT_MENU`); NULL — if the bank or the item is missing. */
const char *uw2_lst_title(const uw2_text_bank *menu, unsigned type,
                          char *buf, size_t buf_n);

/* Header column: `v0 + (c2 − width + 2)/2` (`0x14E44`..`0x14E53`). */
int uw2_lst_title_col(const uw2_lst_geom *g, const char *title);

/* --- cursor row highlight (`0x13104`) --------------------------------
 * `0x13104(ax = 0)` with `[0xA56A] == 0` calls `0x63E(x, y, w, h, mode 0x107,
 * segment of the tile buffer, 0)`: blitter `0x572` with `ah = 1` is XOR (`0x1D6`
 * sets Data Rotate 0x18 = XOR), and data is read from the START of record 14
 * `DATA1.LZW` — there `0xFF` (first 512 B of the record are zero? no, all 0xFF):
 * XOR with 0xFF = color inversion (7 → 8, 0 → 15). The rectangle is the hit of the
 * cursor row (`DS:0xC20C + 8·[0xA568]`): (v0+1)·8, width v2·8,
 * height 16. Order in `0x1541A`: bar → highlight → rows, so the text
 * lies ON TOP of the inverted bar. */
#define UW2_LST_CURSOR_XOR   0xFFu    /* byte mask: start of record 14 = 0xFF   */

/* Invert the cursor-row rectangle (see above). */
int uw2_lst_cursor_draw(uint8_t *canvas, int canvas_w, int canvas_h,
                        const uw2_lst_geom *g, unsigned cursor);

/* List row: text (with color codes `ESC Cx`, as the game prints them) and
 * width in columns — exactly what the drawer returns in `ax`. */
typedef struct {
    char     text[96];
    unsigned len;
} uw2_lst_row;

/* --- Log of Goods (`Fleet 5`, `0x20E5F` → `0xFC4:0xD834` = `0x1D474` ----- */
/* Body of `0x1CC4E`: gather fleet goods → list of type `0x81` → for the chosen
 * good `0x1CB91` looks for the "best known port": scans 100 ports, only
 * VISITED (`display+0x13 & 0x40`), price = `(R + 50) * B / 100`, and for
 * the port that is the good's home (`meta+0x1A == good`) — `(R + 50) * Bspecialty / 200`
 * (same formula as in research `buildings.md` §Supply/§Market: "ordinary price
 * = floor((R + 50) * B / 100)", "selling a port its own specialty yields half
 * the ordinary value"). R — rate of the good's CATEGORY (`meta+0x0E + cat`), cat —
 * the first category whose threshold `DS:0x986[cat]` is greater than the good number
 * (`0x1E5F:0x62A4`); B — base sale price word from the region market record
 * (`0x5A0E(meta+0x21)` = `DS:0x7604 + 0x80 * market` = slot `+0x67DC`).
 * Messages: 848 (protagonist has Accounting `[+0x28] & 2` — port and
 * good name), 849 (bookkeeper in the roster with Accounting), 850 (bookkeeper without it —
 * good only), **1412** (`0x584` → `MESSAGE2.DAT` **412** "Where should I
 * sell %s…? I wish I had a reliable bookkeeper." — no bookkeeper). */
#define UW2_LG_META_OFS     0x5968u   /* `0x59FE` = `DS:0x6790` = slot +0x5968  */
#define UW2_LG_META_SIZE    0x25u     /* 37 bytes per port                      */
#define UW2_LG_PORTS        100u      /* `cmp byte [bp-1], 0x64`               */
#define UW2_LG_PORTS_OFS    0x4F40u   /* `0x59EE` = `DS:0x5D68` = slot +0x4F40  */
#define UW2_LG_PORT_SIZE    0x14u     /* 20 bytes: name, flags…                 */
#define UW2_LG_PORT_FLAGS   0x13u     /* flags byte                            */
#define UW2_LG_VISITED      0x40u     /* `test byte [bx+0x13], 0x40` — visited  */
#define UW2_LG_META_RATES   0x0Eu     /* 10 category rates (`DS` frame)        */
#define UW2_LG_META_SPECID  0x1Au     /* port's "home" good (0xFF — none)      */
#define UW2_LG_META_SPECB   0x18u     /* word: its base price                  */
#define UW2_LG_META_MARKET  0x21u     /* region market number                  */
#define UW2_LG_MARKET_OFS   0x67DCu   /* `0x5A0E` = `DS:0x7604` = slot +0x67DC  */
#define UW2_LG_MARKET_SIZE  0x80u     /* market record                         */
#define UW2_LG_MARKETS      13u       /* regional markets                      */
#define UW2_LG_BASEPRICES   46u       /* base sale price words (per good)      */
#define UW2_LG_CAT_N        10u       /* rate categories                       */
#define UW2_LG_DS_CAT       0x986u    /* 10 category THRESHOLD bytes           */
#define UW2_LG_DIV          100       /* `(R + 50) * B / 100`                  */
#define UW2_LG_DIV_SPEC     200       /* `(R + 50) * Bs / 200` — good's home   */
#define UW2_LG_E_PROTAGONIST 848u     /* protagonist has Accounting             */
#define UW2_LG_E_BOOKKEEPER  849u      /* bookkeeper with Accounting             */
#define UW2_LG_E_NO_SKILL    850u      /* bookkeeper without Accounting          */
#define UW2_LG_E_NO_CLERK    1412u     /* `0x584` → `MESSAGE2.DAT` 412         */
#define UW2_LG_DUTY_CLERK    4u        /* `cmp byte [di+0x26], 4` — Bookkeeper  */
#define UW2_LG_SKILL_ACCT    0x02u     /* `test byte [bx+0x28], 2`             */

/* --- Wages (`Crew 4`, `0x20F10` → `0x20C80` → `0x20AC9(al` = sailor) ------ */
/* Handler `0x20C80` — loop: sailor list `0x1D3A9` (type `0x86`) →
 * `0x20AC9`. Body: the sailor is looked up in the roster (`DS:0x2BAD`, 30 records) →
 * index; `0x5952(al)` — sailor record; **loyalty `+0x23` >= 0x50 (80)**
 * → message **220** and that's all (wage unchanged). Otherwise current wage =
 * **10 × roster salary** (`DS:0x2BCB` = slot `+0x1DA3`), question **221**
 * (if the sailor is the herald himself `0x8F3F`) or **222** (with the sailor's name),
 * offer limit **0x7D0 = 2000** (`0x5742`); wage BELOW current → **224** and
 * the question again; otherwise **223**, loyalty += `(new − old) / 5`
 * (not above 100, `0x4B54`), roster salary = `new / 10`.
 * (Rules matched research `fleet-info.md` §"Crew commands".) */
#define UW2_WG_E_NO_WORRY    220u     /* «…I like working for you!»            */
#define UW2_WG_E_OWN         221u     /* «How much will my new wages be…»      */
#define UW2_WG_E_OTHER       222u     /* «What are %s's new wages?…»           */
#define UW2_WG_E_THANKS      223u     /* «Thank you very much.»                */
#define UW2_WG_E_LOW         224u     /* «I'm not very happy with such low…»   */
#define UW2_WG_LOYALTY       0x23u    /* sailor loyalty byte                    */
#define UW2_WG_LOYALTY_MIN   0x50u    /* 80 — "don't worry about wages"        */
#define UW2_WG_MAX           2000u    /* `mov ax,0x7D0` — offer limit          */
#define UW2_WG_WAGE_SCALE    10u      /* wage = 10 × roster salary             */
#define UW2_WG_RAISE_DIV     5u       /* `mov bx,5; div bx` — one fifth        */
#define UW2_WG_CAP           100u     /* `mov ax,0x64` — loyalty limit         */
#define UW2_WG_OFS_ROSTER    0x1D85u  /* `DS:0x2BAD` — roster (30 B)           */
#define UW2_WG_OFS_WAGES     0x1DA3u  /* `DS:0x2BCB` — salaries (30 B)         */

/* What `0x20AC9` says about the sailor: 220 (content, wage unchanged) or
 * 221/222 (will ask for a new one). `wage` — current wage (10 × salary). Returns 0
 * if the sailor is missing. */
unsigned uw2_wg_ask(const uw2_save *s, unsigned slot, unsigned sailor,
                    unsigned spokesman, unsigned *wage);

/* `0x20AC9`: offer a new wage. Below current → 224 (nothing changes);
 * otherwise 223, loyalty += (new − old)/5 (≤ 100), salary = new/10. */
unsigned uw2_wg_offer(uw2_save *s, unsigned slot, unsigned sailor,
                      unsigned new_wage);

/* Good category (`0x1E5F:0x62A4` = image 0x24894): first i from 0..9 for
 * which threshold `DS:0x986[i]` is GREATER than the good number; otherwise 0. */
unsigned uw2_lg_category(unsigned good, const uint8_t *image,
                         size_t image_size);

/* `0x1CB91`: best known port for good `good`. Returns the port number
 * or 0xFF; in `value_out` (if not NULL) — its price. */
int uw2_lg_best_port(const uw2_save *s, unsigned slot, unsigned good,
                     const uint8_t *image, size_t image_size,
                     unsigned *value_out);

/* Which message is shown for the best port: 848 / 849 / 850 / 1412 (by the protagonist's skill
 * and whether the roster has a bookkeeper). */
unsigned uw2_lg_message(const uw2_save *s, unsigned slot, unsigned hero);

/* Fleet goods totals (`DS:0x79E`, 50 words) and list of DISTINCT goods
 * (`[0x73A]` starting at index 50) — what Log of Goods (`0x1CC5B`) collects.
 * Returns the number of distinct goods (0 — the fleet carries no goods). */
unsigned uw2_lg_collect(const uw2_save *s, unsigned slot, unsigned hero,
                        unsigned totals[UW2_LST_GOODS_TOTAL],
                        uint8_t ids[UW2_LST_GOODS_TOTAL]);

/* Text of a list row for type `type` (low 6 bits) and record `record`
 * (slot/good/sailor number — what is in `[0x73A]`).
 * `totals` — goods totals (needed for type 1, otherwise can be NULL);
 * `colony`/`colony_size` — `COLONY.DAT` file (100 records of 0x125 B) for
 * type 18; `msg` — `MESSAGE.DAT` bank for type 20. Both can be NULL (then
 * the row for that type is not built).
 * Returns 1 if the type is known (all 21 types have bodies, see `DS:0xA5E0`). */
int uw2_lst_row_get(unsigned type, unsigned record, const uw2_save *s,
                    unsigned slot, unsigned hero, const uint8_t *image,
                    size_t image_size, const unsigned *totals,
                    const uint8_t *colony, size_t colony_size,
                    const uw2_text_bank *msg, uw2_lst_row *out);

/* Same from a BARE slot (without `uw2_save`): types 3, 6, 9, 12 (sailors). Needed
 * by building actions where only slot bytes are available (Fortune Mates, Gossip). */
int uw2_lst_row_get_slot(unsigned type, unsigned record, const uint8_t *slot,
                         unsigned hero, const uint8_t *image,
                         size_t image_size, uw2_lst_row *out);

/* --- list window frame (`0x1496C`): tiles of record 14 DATA1.LZW ------------
 * Tile buffer — `[0xE0A]`: `SEG1 0x16D42` loads `C:DATA1.LZW` record 14
 * (`mov ax,3EA0h`), 16 032 B. Tile 32 B = 8×8, 4 bytes per row (planes
 * 0..3, high bit = left pixel); blitter `0x2A7` mode 0 OVERWRITES
 * all four planes (source zero = black pixel, not transparency).
 * `0x3D2(xcol, y, w, h, mode, offset, segment)`: xcol — 8-pixel
 * column, y — scan row, w — bytes per row, h — rows; source
 * is read sequentially at w·4 bytes per row (w=2, h=16 — block 128 B). */
#define UW2_LST_RECORD        14u      /* archive record (`mov ax,0Eh`)          */
#define UW2_LST_RECORD_SIZE   0x3EA0u  /* `mov ax,3EA0h`                        */
#define UW2_LST_OFS_TL        0x39A0u  /* top-left corner (v0, v1)               */
#define UW2_LST_OFS_TOP       0x39C0u  /* top edge (v0+1+i, v1)                  */
#define UW2_LST_OFS_TR        0x39E0u  /* top-right (v0+c2+1, v1)                */
#define UW2_LST_OFS_LEFT      0x3A00u  /* left edge (v0, v1+8+8i)                */
#define UW2_LST_OFS_RIGHT1    0x3A20u  /* right end of row y = v1+8              */
#define UW2_LST_OFS_SEP_L     0x3A40u  /* left end of separator (v1+0x10)        */
#define UW2_LST_OFS_SEP       0x3A60u  /* separator and bottom of inner frame    */
#define UW2_LST_OFS_SEP_R     0x3A80u  /* right end of separator                 */
#define UW2_LST_OFS_IN_TL     0x3AA0u  /* top-left of inner frame                */
#define UW2_LST_OFS_IN_TOP    0x3AC0u  /* top of inner frame (v1+0x18)           */
#define UW2_LST_OFS_IN_TR     0x3AE0u  /* top-right of inner frame               */
#define UW2_LST_OFS_IN_R      0x3B00u  /* right edge (v0+c2-1, v1+0x20+8i)       */
#define UW2_LST_OFS_BL        0x3B20u  /* bottom-left (v0, v1+d-8)               */
#define UW2_LST_OFS_BR        0x3B40u  /* bottom-right (v0+c2-1, v1+d-8)         */
#define UW2_LST_OFS_WELL_L    0x3B60u  /* scrollbar groove, left half            */
#define UW2_LST_OFS_WELL_R    0x3B80u  /* scrollbar groove, right half           */
#define UW2_LST_OFS_WELL_T    0x3BA0u  /* groove top: 2 bytes × 16 rows          */
#define UW2_LST_OFS_WELL_B    0x3C20u  /* groove bottom: 2 bytes × 16 rows       */
#define UW2_LST_C2_ADD        2u       /* `sub [bp-6],2` — c2 = v2 before the frame */

/* Draw the list window frame (18 calls `0x3D2` from `0x1496C` in code
 * order). `record` — unpacked record 14 DATA1.LZW. Returns 1 if the
 * frame was drawn; canvas palette is indices (colors 0..7, like `0x906`). */
int uw2_lst_frame_draw(uint8_t *canvas, int canvas_w, int canvas_h,
                       const uint8_t *record, size_t record_size,
                       const uw2_lst_geom *g);

/* --- scrollbar (`0x14805`, drawing `0x1E5F:0x3B9A`) --------------
 * `0x1496C` computes: `[0xC1E8]` = d − 0x3A (track length), `[0xC1CA]` =
 * thumb size (v3 >= count → whole track, otherwise max(1, v3·track/count)),
 * `[0xC1DC]` = max(0, count − v3) — scroll limit. `0x14805` sets
 * `[0xC1E2]` = v4·(track − thumb)/[0xC1DC] and draws THREE rectangles
 * (colors 0/7/0) `0x1E5F:0x3B9A(x1, x2, y1, y2, color)`:
 *   x = `[0xC1D2]`+5 .. `[0xC1D2]`+0xA (6 pixels), y from `[0xC1D4]` (v1+0x29);
 *   track above (0) — up to the thumb, thumb (7), tail (0) — to the end. */
#define UW2_LST_SCROLL_TRACK 0x3Au     /* `sub ax,0x3A` — length = d − 58        */
#define UW2_LST_SCROLL_Y_ADD 0x29u     /* `add ax,0x29` — track y                */
#define UW2_LST_SCROLL_DX1   5         /* `add ax,5`                            */
#define UW2_LST_SCROLL_DX2   0x0A     /* `add bx,0xA`                          */
#define UW2_LST_SCROLL_TRACK_COLOR 0u
#define UW2_LST_SCROLL_THUMB_COLOR 7u

typedef struct {
    unsigned track;                    /* `[0xC1E8]`                            */
    unsigned thumb;                    /* `[0xC1CA]`                            */
    unsigned max_scroll;               /* `[0xC1DC]`                            */
    unsigned off;                      /* `[0xC1E2]`                            */
    int      x1;                       /* `[0xC1D2]` + 5                        */
    int      x2;                       /* `[0xC1D2]` + 0xA                      */
    int      y;                        /* `[0xC1D4]` = v1 + 0x29                */
} uw2_lst_scroll;

/* Compute the bar (formulas `0x1496C` + `0x14805`). Returns the number
 * of rectangles (0..3) that `0x14805` draws; in `rects` — the rectangles:
 * { x1, x2, y1, y2, color } (coordinates inclusive). */
unsigned uw2_lst_scroll_get(const uw2_lst_geom *g, unsigned count,
                            unsigned scroll, uw2_lst_scroll *s,
                            int rects[3][5]);

/* Draw the bar (three rectangles `0x14805`). */
int uw2_lst_scroll_draw(uint8_t *canvas, int canvas_w, int canvas_h,
                        const uw2_lst_scroll *s, const int rects[3][5],
                        unsigned nrects);

/* --- list interaction: key loop `0x1541A` -----------------------------
 * Codes are those returned by `0x4087` (ASCII as is, extended — via
 * `kbd_dispatch_scancode`): 0x1E↑ 0x1F↓ 0x1C→ 0x1D← (and keypad digits
 * 0x38/0x32/0x36/0x34 — NumLock gives ASCII). State — window cursor
 * `[0xA568]` and first visible row v4 (`word[bx+0x1234]`). */
#define UW2_LST_KEY_UP       0x1Eu     /* `sub al,0x1E`                         */
#define UW2_LST_KEY_UP_NUM   0x38u     /* '8' — keypad                           */
#define UW2_LST_KEY_DOWN     0x1Fu
#define UW2_LST_KEY_DOWN_NUM 0x32u     /* '2'                                   */
#define UW2_LST_KEY_LEFT     0x1Du     /* page up (−v3)                         */
#define UW2_LST_KEY_LEFT_NUM 0x34u     /* '4'                                   */
#define UW2_LST_KEY_RIGHT    0x1Cu     /* page down (+v3)                       */
#define UW2_LST_KEY_RIGHT_NUM 0x36u    /* '6'                                   */
#define UW2_LST_KEY_ESC      0x1Bu     /* `cmp si,0x1B` — cancel (→ 0xFFFF)     */
#define UW2_LST_KEY_ESC0     0x30u     /* `sub al,0x13` after 0x1D → Esc too    */
#define UW2_LST_KEY_ENTER    0x0Du

/* What step `0x1541A` did. */
#define UW2_LST_STEP_NONE    0u        /* nothing                                */
#define UW2_LST_STEP_CURSOR  1u        /* window cursor (`0x13280` — redraw)      */
#define UW2_LST_STEP_SCROLL  2u        /* scroll (`0x14805` + `0x148B6`)          */
#define UW2_LST_STEP_SELECT  3u        /* Enter: index = v4 + cursor            */
#define UW2_LST_STEP_CANCEL  4u        /* Esc: `0x1541A` returns 0xFFFF         */

typedef struct {
    unsigned cursor;                   /* `[0xA568]` — window row                */
    unsigned scroll;                   /* v4 — first visible row                 */
} uw2_lst_sel;

/* One step of the key loop. Returns UW2_LST_STEP_*; on SELECT, in `index_out`
 * (if not NULL) — record index = v4 + cursor. */
unsigned uw2_lst_step(unsigned key, const uw2_lst_geom *g, unsigned count,
                      uw2_lst_sel *sel, unsigned *index_out);

/* --- List MOUSE: window dragging (`0x14EC3`) and clicks (`0x150C4`) ------
 * The mouse works only when `[0xA556] != 0` — this flag is set by `0x13098`
 * when INT 33h (`0x1303e` → `0x4D49`/`0x4D80`) returned a button:
 *   130AC  [0xA556] = 1 ; lcall 0,0x4E66 → 0x81 (LMB) → 0x0D, 0x82 (RMB) → 0x1B
 *   130CC  [0xA556] = 0 ; lcall 0,0x4087 (keyboard)
 * List input-wait sequence (`0x15398`):
 *   153C0  0x14EC3(key)   — title-bar dragging (LMB 0x0D only)
 *   153C6  0x150C4(result) — click: Esc / Enter / scroll / thumb
 *   153D9  while the button is held (`0x4E52` != 0) — `0x13200`: cursor `[0xA568]`
 *          moves to the row under the mouse (`DS:0xC20C`), `[0xA558] = 1`; no
 *          row is covered — `[0xA558] = 0`
 *   1540D  `[0xA556] && ![0xA558] && 0x0D` → wait for input again (a click
 *          outside a row does NOT yield Enter)
 * Coordinates are virtual-screen pixels: `0x4CCE` = INT 33h function 3
 * (`mov word [bp-0xE],3`, `mov ax,0x33`), the drag clamp treats
 * 0x50 = 80 columns and 0x190 = 400 rows.
 *
 * Dragging by the title bar (`0x14EC3` = file `0x1A4C3`):
 *   14EC3  si = key; `[0xA556] == 0` or si != 0x0D → exit (ax = si)
 *   14EE5  not the title bar if mx < (v0+2)·8, or mx >= [0xC1D2]+0x10, or
 *          my < v1, or my >= v1 + 16·v3 + 0x28   ([0xC1D2] = (v0+v2+2)·8)
 *   14F3B  grab offset: [bp-6] = v0 − mx/8 (columns), [bp-4] = v1 − my
 *   14F65  `0x13104([0xA56A])` — clear the cursor highlight
 *   14F6F  loop while `0x13098` returns 0x0D (button held):
 *            column = mx/8 + [bp-6]; < 0 → 0; v2 + column + 4 > 0x50 →
 *                     0x4C − v2   (`14F9B`..`14FC3`)
 *            y = my + [bp-4]; < 0 → 0; 16·v3 + y + 0x28 > 0x190 →
 *                     0x168 − 16·v3   (`14FD3`..`15003`)
 *            moved (`15006`) — erase the outline at the old position and
 *            draw at the new one (`0x14E7A`)
 *   14E7A  outline: `0x1E5F:0x3924(ax = column·8, bx = (v2+column)·8+0x1F,
 *          dx = y, color 15 (`mov ax,0xF`), h = 16·v3 + y + 0x27)` — four
 *          lines (`0x21A4E` → `0x1E5F:0x344F` → `lcall 0,0xB33`), and `0x0B33`
 *          writes `xor byte ptr es:[di], dh` — i.e. XOR with color 15:
 *          rectangle (v2+4)·8 × (16·v3+40) at (column·8, y)
 *   1503C  release: offset = (column − v0, y − v1); if not 0 —
 *          `0x4CBB`, `0x7690`, `0x1496C` (window redrawn), `0x4CA3`, the offset
 *          IS ADDED TO THE RECORD `DS:0x122C` (+0 and +2, `15066`) and to
 *          rectangles `DS:0xC20C` (+8i: x += offset·8, y += offset),
 *          then `0x13104`/`0x14805`/`0x148B6`; return 0
 *
 * Click `0x150C4(key)` (LMB 0x0D only):
 *   150E4  outside the window — mx/8 < v0, or mx >= [0xC1D2]+0x10, or my < v1, or
 *          my >= v1 + 16·v3 + 0x28 → 0x1B (Esc: the list closes)
 *   1513F  cx — in the scrollbar column ([0xC1D2] .. +15); bx — on the track
 *          ([0xC1D2]+5 .. +0xA); dx — on the thumb ([0xC1DC] >= 1, bx,
 *          [0xC1D4]+[0xC1E2] <= my < … + [0xC1CA])
 *   151A8  dx: thumb grab, si = [0xC1D4] − my + [0xC1E2]; while the button is
 *          held: y = my + si clamped to [[0xC1D4], [0xC1D4] − [0xC1CA] +
 *          [0xC1E8]], scroll = (y − [0xC1D4])·[0xC1DC] / ([0xC1E8] −
 *          [0xC1CA]); if changed — `0x14805` + `0x148B6`; return 0
 *   15250  cx == 0 → 0x0D (Enter); otherwise in the scrollbar column: my in
 *          [v1+0x18, [0xC1D4]−1] → 0x38 (up), my >= [0xC1D4]+[0xC1E8]+1 →
 *          0x32 (down), otherwise it stays 0x0D; on the track: above the thumb →
 *          0x34, below → 0x36
 *   152C4  0x0D — return as is; anything else — `0x152D2` (keyboard scroll),
 *          return 0
 *
 * Live table `DS:0x122C` — the in-memory game record of a TYPE: `+0` window
 * column, `+2` its y, `+8` first visible row. Dragging edits +0/+2,
 * scrolling — +8, so the window of the next opening of the same type sits
 * where it was left. */
#define UW2_LST_DRAG_TITLE_H 0x10u    /* title bar: y = v1 .. v1+15            */
#define UW2_LST_DRAG_X_ADD   2u       /* `(v0+2)<<3` — left edge of the title    */
#define UW2_LST_DRAG_COLS    0x50u    /* `cmp ax,0x50` — 80 screen columns     */
#define UW2_LST_DRAG_MAX_COL 0x4Cu    /* `mov ax,0x4C` — window column limit   */
#define UW2_LST_DRAG_ROWS    0x190u   /* `cmp ax,0x190` — 400 screen rows      */
#define UW2_LST_DRAG_MAX_Y   0x168u   /* `mov ax,0x168` — window y limit        */
#define UW2_LST_DRAG_W_ADD   4u       /* `add ax,4` — field 4 wider than v2     */
#define UW2_LST_DRAG_COLOR   15u      /* `mov ax,0xF` — outline color           */
#define UW2_LST_DRAG_H_ADD   0x27u    /* `add ax,0x27` — outline bottom − 1    */
#define UW2_LST_DRAG_X_END   0x1Fu    /* `add bx,0x1F` — outline right edge    */
#define UW2_LST_CLICK_X_ADD  0x10u    /* `add ax,0x10` — window right edge     */
#define UW2_LST_CLICK_UP_Y   0x18u    /* `add ax,0x18` — top of the "up" arrow  */
#define UW2_LST_CLICK_DN_Y   0x18u    /* `+ 0x18` — bottom of the "down" arrow  */
#define UW2_LST_THUMB_DX1    5u       /* `add ax,5` — left edge of the track    */
#define UW2_LST_THUMB_DX2    0x0Bu    /* `add ax,0xB` — right edge of the track */

/* Live type table `DS:0x122C` (21 entries of 10 B = 5 words). */
typedef struct {
    uint16_t v[UW2_LST_TYPES][5];
} uw2_lst_live;

/* Take the table from the image (or from the backup copy `uw2_lst_table` if
 * there is no image) — the initial state of the game's near data. */
void uw2_lst_live_init(uw2_lst_live *t, const uint8_t *image,
                       size_t image_size);

/* Geometry from the LIVE entry (not the image): the same as `uw2_lst_geom_get`,
 * but v0/v1/v4 are taken from the table — this way dragging is visible to the
 * next opening of the list. */
int uw2_lst_live_geom(const uw2_lst_live *t, unsigned type, unsigned count,
                      uw2_lst_geom *out);

/* Write the new window position into the live entry (`+0` column, `+2` y) —
 * the result of dragging (`0x15066`). Returns 1 if the entry changed. */
int uw2_lst_live_move(uw2_lst_live *t, unsigned type, unsigned col, unsigned y);

/* Write the first visible row into the live entry (`+8`, `[bx+0x1234]`). */
int uw2_lst_live_scroll(uw2_lst_live *t, unsigned type, unsigned scroll);

/* `0x14EC3`: hit on the title bar — the window can be dragged. */
int uw2_lst_drag_hit(const uw2_lst_geom *g, int mx, int my);

/* Window offset from the grab point (`0x14F3B`..`0x14F62`). */
typedef struct {
    int dcol;                          /* `[bp-6]` = v0 − mx/8                 */
    int dy;                            /* `[bp-4]` = v1 − my                   */
} uw2_lst_drag;

/* Grab by the title bar: compute the offset from the point (mx, my). */
void uw2_lst_drag_begin(const uw2_lst_geom *g, int mx, int my,
                        uw2_lst_drag *d);

/* New window position from the mouse with clamping (`0x14F6F`..`0x15003`). */
void uw2_lst_drag_move(const uw2_lst_geom *g, const uw2_lst_drag *d, int mx,
                       int my, int *col, int *y);

/* Drag outline (`0x14E7A`): rectangle `(v2+4)·8` × `(16·v3+40)` at (`col·8`, `y`)
 * in color 15 via XOR (like `0x0B33`). The four lines `0x1E5F:0x3924` pass
 * through the corners twice, so the CORNERS do not change under XOR (in other
 * words, all edge pixels change except the four corners). Returns 1 if drawn. */
int uw2_lst_drag_outline(uint8_t *canvas, int canvas_w, int canvas_h,
                         const uw2_lst_geom *g, int col, int y);

/* Corners of the same outline (inclusive): x1 = col·8, x2 = (v2+col)·8 + 0x1F,
 * y1 = y, y2 = 16·v3 + y + 0x27 — exactly what `0x14E7A` passes to
 * `0x1E5F:0x3924`. */
void uw2_lst_drag_rect(const uw2_lst_geom *g, int col, int y, int r[4]);

/* Result of dragging (`0x15045`..`0x150A8`): offset (columns, pixels).
 * In `dcol`/`dy` (if not NULL) — the offset itself; returns 1 if it is nonzero
 * (then the window is redrawn and the entry is edited). */
int uw2_lst_drag_commit(const uw2_lst_geom *g, int col, int y, int *dcol,
                        int *dy);

/* Left mouse click in the list window (`0x150C4`): returns the key the loop
 * would have received (`UW2_LST_KEY_*`) or 0 — "nothing". `sel->scroll` is
 * edited immediately on scrolling (then `*step` = UW2_LST_STEP_SCROLL). `*grab`
 * >= 0 — the thumb was pressed: this is the grab gap `si`, which
 * `uw2_lst_thumb_move` then tracks. */
unsigned uw2_lst_click(const uw2_lst_geom *g, unsigned count, int mx, int my,
                       uw2_lst_sel *sel, unsigned *step, int *grab);

/* Thumb dragging (`0x151B9`..`0x1523C`): scroll from the mouse and the grab
 * gap. Returns 1 if the scroll changed (scrollbar and rows redrawn). */
int uw2_lst_thumb_move(const uw2_lst_geom *g, unsigned count, int grab, int my,
                       unsigned *scroll);

/* `0x13200`: cursor `[0xA568]` moves to the row covered by the mouse (rectangle
 * `DS:0xC20C + 8i`: x1 <= mx < x2, y1 <= my < y2). Returns 1 and the row number
 * in `*cursor`; 0 — the mouse is not over a row (`[0xA558] = 0`). */
int uw2_lst_hover(const uw2_lst_geom *g, int mx, int my, unsigned *cursor);

/* --- number input `0x5742(current, maximum)` ------------------------------
 * The `0x5742` wrapper repeats input `0x5379` while the value is outside
 * [current, maximum] (both 32-bit, signed comparison); cancel (`[0x8E9E]`) —
 * exit; a negative result is zeroed. */
#define UW2_NUM_CANCEL 1               /* "cancelled" outcome                     */
#define UW2_NUM_RETRY  0               /* "outside [current, maximum]" outcome    */
#define UW2_NUM_OK     2               /* "accepted" outcome                      */

typedef struct {
    unsigned long cur;                 /* `[bp+6]` — current                     */
    unsigned long max;                 /* `[bp+8]` — maximum                     */
} uw2_num_range;

/* Parse an input attempt: `value` — what the player typed (0x5379), `cancelled` —
 * whether the cancel flag `[0x8E9E]` is set. Returns UW2_NUM_OK / _CANCEL /
 * _RETRY and (on OK) stores the accepted value in `*out`. */
unsigned uw2_num_accept(unsigned long cur, unsigned long max, unsigned long value,
                        int cancelled, unsigned long *out);

#endif /* UW2_LIST_H_INCLUDED */

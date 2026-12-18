/* uw2_transfer.h - four Fleet/Crew tab forms that reuse
 * the ship list (`0x1E5F6`, `port/uw2_crewlist.{h,c}`):
 *
 *   Transfer Cargo  (Fleet 6, handler `0x20E66` → list + `0x1FCFE`)
 *   Change Captain  (Crew 0,  `0x20EE0` → list + `0x1EA0D`)
 *   Change Job Duty (Crew 1,  `0x20EEC` → list + `0x1ED01`)
 *   Transfer Crew   (Crew 2,  `0x20EF8` → list + `0x1EF73`)
 *
 * Everything is derived from the CODE (addresses are IMAGE offsets; file = image + 0x5600;
 * JohanLi's research `game-details/fleet-info.md` §«Transfer Cargo»/«Crew
 * commands» — the research addresses are FILE addresses). Report — `notes/findings/port-screen.md`
 * §22. Data and geometry are WITHOUT SDL.
 *
 * Windows of all four forms — `0:0x756C(col, y, w, style, h)`: it also sets
 * `[0x87F8] = col + 2` (left text margin) and the cursor `0x44CE(col + 2, y + 0x10)`.
 *
 * --- Transfer Cargo (`0x1FCFE`) ------------------------------------------
 *   1FCF3  `0x4A0E(9, 0xFF, ids)` / counters = 0 — the unload area is EMPTY
 *   1FD19  `0x1F59E(0x37, 0x40)` — «Remaining Cargo» window:
 *            `0x756C(0x37, 0x40, 0x16, style 1, 0xD0)` → (440, 64) 176 x 208
 *   1FD24  `0x1F5B9(counters, ids)` — field and rows of the area
 *   1FD99  `0x1FC29(slot, ...)` — SHIP window (only after a ship is selected):
 *            `0x1F59E(0x16, 0x40)` → (176, 64) 176 x 208
 *   Both windows (0x1F5B9/0x1F6B9): field `0x906(col+2, y+0x30, 0x12, 0x90, color 7)`
 *   = (x0+16, 112) 144 x 144 (9 rows of 16); `[0x87F8] = col + 2`,
 *   `[0x87FA] = col + 0x14` (75 for the area, 42 for the ship).
 *   Row r: y = `0x70 + 16 r`, name/title in column `col + 2`, number
 *   `%4d` in column `col + 2 + 0x0E` (area — 568, ship — 304).
 *   Item name: an id with bit `0x80` — the `DS:0xAE66` tables (Water/Food/
 *   Lumber/Shot), otherwise the commodity `DS:0x92A` by number.
 *   Ship (`0x1F6B9`): instance name `DS:0xAE72` «C1%s C0» in column
 *   `32 - len/2`, y `0x50` (80); then 4 supply rows — water and food are DIVIDED
 *   by 10, lumber and shot as they are (id 0x80..0x83), then commodities (id 0..0x2D,
 *   empty — 0xFF), from y 176.
 *   `0x1F8F4`: write-back into the slot — water/food = 10 x shown (remainder
 *   below 10 is lost), commodities are repacked, `provisions+0x0A` = `0x5B05`
 *   = cargo + guns + guns*factor(DS:0x9DE)/10 + crew.
 *   Exit: sum of area counters > 0 → message 1373 (that is `MESSAGE2.DAT`
 *   373: 1000+ = second bank), otherwise 219 «Is this OK?»; window `0x1ED89`
 *   = `0x756C(0x1E, 0x120, 0x1C, style 1, 0x68)` → (240, 288) 224 x 104.
 *
 * --- Change Captain (`0x1EA0D`) -----------------------------------------
 *   Sailor list — `0xFC4:0x2F92` = `0x12BD2`: `[0x73A]` = PROTAGONIST
 *   (`[0x1439]`) first, then the roster `DS:0x2BAD` (30 B = slot `+0x1D85`),
 *   empty entries (0xFF) are skipped; the count is in ax.
 *   `0x1E8F5(slot, dl = sailor)`: the sailor becomes the captain of the slot;
 *   if he already was a captain/commodore (duty 1 or 2) — the ship he
 *   commanded is found and the FORMER captain goes there; otherwise
 *   the former captain gets duty 6 (`Navigator`), the new one gets 2 (`Captain`)
 *   if he is not a commodore.
 *   Exit (`0x1E9AA`): while the protagonist does not command any ship —
 *   `0x1E872` `0x756C(0x10, 0xA0, 0x24, style 1, 0x48)` → (128, 160) 288 x 72
 *   and message 226 «You haven't selected the ship you'll command.».
 *
 * --- Change Job Duty (`0x1ED01`) ----------------------------------------
 *   `0x1EA6D` window `0x756C(0x12, 0x60, 0x23, style 1, 0x60)` → (144, 96)
 *   280 x 96: labels `DS:0xAD84` (First Mate), `0xAD9B` (Bookkeeper),
 *   `0xADB2` (Chief Navigator) in column 20 (x 160), y 112/136/160.
 *   `0x1E773`: holders of duties 3/4/5 from the roster (`DS:0x2BAD`) —
 *   `DS:0xADC9/0xADCA/0xADCB`; printed in column 39 (x 312) at the same y,
 *   the name is padded with spaces (`DS:0xADCC`) to 12 columns.
 *   `0xFC4:0x2FC1` = `0x12C01`: sailors = non-empty roster entries; 0 →
 *   message 229 «You have no mates.».
 *   `0x1EBFF(index 0..2)`: if the sailor is a captain (`+0x26` = 1 or 2), refusal — 227
 *   «%s is a captain. You can't appoint him as %s.»; otherwise 228
 *   «%s was appointed as %s.» and duty = 3 + index, the former
 *   holder gets 6.
 *   Selection rectangles (`DS:0xC20C`): three rows x 160..384,
 *   y 112/136/160 .. +16, and the whole window 144..424 x 96..192.
 *
 * --- Transfer Crew (`0x1EF73`) ------------------------------------------
 *   Pool: `[0xADEE]` = 0 (men), `[0xADF0]` = 0 (health).
 *   `0x1ED60` window `0x756C(0x3C, 0x10, 0x0E, style 1, 0x60)` → (480, 16)
 *   112 x 96, `DS:0xADD2` (background 7) + `DS:0xADD9` «C1Remaining Crew C0»;
 *   `0x1EDA0`: `[0x87F8] = 0x3E` (62), `[0x87FA] = 0x47`, cursor (62, 72),
 *   `DS:0xADF1` (background 7) + `DS:0xADF8` «%5d» — pool count at (496, 72).
 *   `0x1EDCD(slot)`: maximum = INTEGER minimum(`crew + pool`, `bunks`
 *   of the instance `+0x14`); 0 → message 777 «You have no men.»; otherwise window
 *   `0x1ED89` (240, 288) 224 x 104 and question 230 «How many men will you
 *   assign to %s ship?\n(0-%d)» («your» if the captain is the protagonist, otherwise
 *   «my»); input `0:0x5742` (numeric entry, 0..maximum); cancel
 *   (`[0x8E9E]`) — exit. Then crew averages: the health of the ship
 *   (`provisions+0x1C`) and of the pool (`[0xADF0]`) are blended proportionally.
 *   Exit (`0x1EF2E`): pool is not empty → window `0x1ED89` and question 231 «We will
 *   dismiss %d %s. Is this OK?» (`DS:0xAE04` «man» for 1, otherwise `0xAE08`
 *   «men»).
 */
#ifndef UW2_TRANSFER_H_INCLUDED
#define UW2_TRANSFER_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_save.h"

/* DS base in the image (same as in `uw2_crewlist.h`). */
#ifndef UW2_DS_OFFSET
#define UW2_DS_OFFSET 0x36570u
#endif
#define UW2_XF_DS_OFFSET UW2_DS_OFFSET

/* --- common: roster and sailor list ------------------------------------- */
#define UW2_XF_OFS_ROSTER   0x1D85u  /* `DS:0x2BAD` = slot `+0x1D85`, 30 B    */
#define UW2_XF_OFS_WAGES    0x1DA3u  /* `DS:0x2BCB` = slot `+0x1DA3`          */
#define UW2_XF_ROSTER_N     30u      /* `cmp bx, 0x1E` in `0x12BD2`/`0x12C01`  */
#define UW2_XF_ROSTER_EMPTY 0xFFu
#define UW2_XF_MATES_MAX    31u      /* protagonist + 30 roster entries      */

/* --- Transfer Cargo (`0x1FCFE`) ------------------------------------------ */
#define UW2_TC_WIN_W        0x16u    /* `mov bx,0x16` — 22 columns = 176 px   */
#define UW2_TC_WIN_H        0xD0u    /* `mov ax,0xD0` — push 0xD0             */
#define UW2_TC_WIN_STYLE    1u       /* `mov ax,1; push ax`                   */
#define UW2_TC_AREA_COL     0x37u    /* `mov ax,0x37` → x 440                 */
#define UW2_TC_AREA_Y       0x40u    /* `mov dx,0x40` → y 64                  */
#define UW2_TC_SHIP_COL     0x16u    /* `mov ax,0x16` → x 176                 */
#define UW2_TC_SHIP_Y       0x40u
#define UW2_TC_FIELD_DX     2u       /* `0x906(col + 2, ...)`                 */
#define UW2_TC_FIELD_DY     0x30u    /* field y = y + 0x30 = 112              */
#define UW2_TC_FIELD_W      0x12u    /* 18 columns = 144 px                   */
#define UW2_TC_FIELD_H      0x90u    /* 144 px = 9 rows of 16                 */
#define UW2_TC_FIELD_COLOR  7u
#define UW2_TC_ROW_H        16u
#define UW2_TC_ROW_Y0       0x70u    /* (r + 7) << 4, r = 0 → 112             */
#define UW2_TC_NUM_DX       0x0Eu    /* number column = name column + 14      */
#define UW2_TC_ROWS         9u       /* 4 supplies + 5 commodities            */
#define UW2_TC_SUPPLY_ROWS  4u
#define UW2_TC_TITLE_DX     3u       /* `0x44CE(0x3A, 0x50)` → (58, 80)       */
#define UW2_TC_TITLE_DY     0x10u
#define UW2_TC_NAME_Y       0x50u    /* ship name: y 80                       */
#define UW2_TC_NAME_CENTER  32u      /* `32 - len/2` (`neg; add ax,8`)        */
#define UW2_TC_RIGHT_AREA   0x4Bu    /* `[0x87FA] = 0x4B` (75)                */
#define UW2_TC_RIGHT_SHIP   0x2Au    /* `[0x87FA] = 0x2A` (42)                */
#define UW2_TC_DS_TITLE     0x2ECu   /* message number 748 «Remaining Cargo»  */
#define UW2_TC_DS_FMT_NUM   0xAE6Eu  /* "%4d" — area numbers                  */
#define UW2_TC_DS_FMT_NAME  0xAE72u  /* "C1%s C0" — ship name                 */
#define UW2_TC_DS_FMT_SUP   0xAE7Bu  /* "%4d" x4 (water/food/lumber/shot)     */
#define UW2_TC_DS_FMT_GOODS 0xAE8Bu  /* "%4d" — commodity quantity            */
#define UW2_TC_DS_SUP_NAMES 0xAE66u  /* 4 pointer words: Water..Shot          */
#define UW2_TC_DS_GOODS     0x092Au  /* pointer words of commodity names      */
#define UW2_TC_ID_WATER     0x80u    /* bit 0x80 — supply, not commodity      */
#define UW2_TC_ID_FOOD      0x81u
#define UW2_TC_ID_LUMBER    0x82u
#define UW2_TC_ID_SHOT      0x83u
#define UW2_TC_GOODS_MAX    0x2Eu    /* `cmp byte,0x2E; jae` — not a commodity  */
#define UW2_TC_EMPTY        0xFFu
/* exit from the form (`0x1FD44`..`0x1FD5A`) */
#define UW2_TC_WINLEAVE_COL  0x1Eu    /* window `0x1ED89`: col 30 → x 240       */
#define UW2_TC_WINLEAVE_Y    0x120u   /* y 288                                 */
#define UW2_TC_WINLEAVE_W    0x1Cu    /* 28 columns = 224 px                   */
#define UW2_TC_WINLEAVE_H    0x68u    /* 104 px                                */
#define UW2_TC_E_LEFT_ITEMS  1373u    /* 0x55D → MESSAGE2.DAT 373              */
#define UW2_TC_E_OK          219u     /* 0xDB → «Is this OK?»                  */

/* --- Change Captain (`0x1EA0D`) ------------------------------------------ */
#define UW2_CC_WIN_COL      0x10u    /* `0x1E872`: col 16 → x 128             */
#define UW2_CC_WIN_Y        0xA0u    /* y 160                                 */
#define UW2_CC_WIN_W        0x24u    /* 36 columns = 288 px                   */
#define UW2_CC_WIN_H        0x48u    /* 72 px                                 */
#define UW2_CC_WIN_STYLE    1u
#define UW2_CC_E_NO_SHIP    226u     /* 0xE2                                  */
#define UW2_XF_DUTY_COMMODORE 1u     /* `DS:0xA1E[1]` = Commodore             */
#define UW2_XF_DUTY_CAPTAIN   2u     /* `DS:0xA1E[2]` = Captain               */
#define UW2_XF_DUTY_NONE      6u     /* `DS:0xA1E[6]` = Navigator (relieved)   */

/* --- Change Job Duty (`0x1ED01`) ---------------------------------------- */
#define UW2_JD_WIN_COL      0x12u    /* `0x756C(0x12, 0x60, ...)` → x 144     */
#define UW2_JD_WIN_Y        0x60u    /* y 96                                  */
#define UW2_JD_WIN_W        0x23u    /* 35 columns = 280 px                   */
#define UW2_JD_WIN_H        0x60u    /* 96 px                                 */
#define UW2_JD_WIN_STYLE    1u
#define UW2_JD_LABEL_COL    0x14u    /* `[0x87F8] = 0x14` — column 20 (x 160)  */
#define UW2_JD_HOLDER_COL   0x27u    /* `mov ax,0x27` — column 39 (x 312)      */
#define UW2_JD_ROW_Y0       0x70u    /* y 112 (`dx = 0x70`)                   */
#define UW2_JD_ROW_DY       0x18u    /* 136 / 160 — step 24                   */
#define UW2_JD_RIGHT        0x32u    /* `[0x87FA] = 0x32`                     */
#define UW2_JD_PAD_COLS     12u      /* `cmp si,0xC` — padding to 12 columns   */
#define UW2_JD_ROWS         3u       /* First Mate, Bookkeeper, Chief Nav.    */
#define UW2_JD_DUTY_BASE    3u       /* duties 3, 4, 5                        */
#define UW2_JD_DS_LABELS    0xAD84u  /* 0xAD9B, 0xADB2 — labels              */
#define UW2_JD_LABEL_STEP   0x17u    /* 0xAD84 → 0xAD9B = +0x17               */
#define UW2_JD_DS_SPACE     0xADCCu  /* " " — padding                         */
#define UW2_JD_DS_DUTY      0x0A1Eu  /* pointer words: duty → name            */
#define UW2_JD_DS_HELD      0xADC9u  /* three bytes of holders (3, 4, 5)      */
#define UW2_JD_E_NO_MATES   229u     /* 0xE5                                  */
#define UW2_JD_E_CAPTAIN    227u     /* 0xE3 «%s is a captain…»               */
#define UW2_JD_E_APPOINTED  228u     /* 0xE4 «%s was appointed as %s.»        */
#define UW2_JD_HIT_X1       0x0A0u   /* 160                                   */
#define UW2_JD_HIT_WIN_X1   0x090u   /* 144                                   */
#define UW2_JD_HIT_WIN_X2   0x1A8u   /* 424                                   */
#define UW2_JD_HIT_WIN_Y1   0x60u    /* 96                                    */
#define UW2_JD_HIT_WIN_Y2   0xC0u    /* 192                                   */
#define UW2_JD_HIT_W_ADD    0x1C     /* x2 = (col + 0x1C) * 8 = 384           */
#define UW2_JD_HIT_H        16

/* --- Transfer Crew (`0x1EF73`) ------------------------------------------ */
#define UW2_TW_WIN_COL      0x3Cu    /* `0x1ED60`: col 60 → x 480             */
#define UW2_TW_WIN_Y        0x10u    /* y 16                                  */
#define UW2_TW_WIN_W        0x0Eu    /* 14 columns = 112 px                   */
#define UW2_TW_WIN_H        0x60u    /* 96 px                                 */
#define UW2_TW_WIN_STYLE    1u
#define UW2_TW_DS_OPAQUE   0xADD2u   /* "C0 B7" — background 7                */
#define UW2_TW_DS_TITLE    0xADD9u   /* "C1Remaining Crew C0"                 */
#define UW2_TW_TITLE_COL    0x3Eu    /* [0x87F8] = col + 2 = 62 (x 496)       */
#define UW2_TW_RIGHT        0x47u    /* [0x87FA] = 0x47                       */
#define UW2_TW_COUNT_Y      0x48u    /* `0x44CE(0x3E, 0x48)` → (496, 72)      */
#define UW2_TW_COUNT_DX     0x0Eu    /* 62 − 48 = 14 — offset from the window column */
#define UW2_TW_DS_COUNT     0xADF8u  /* "%5d"                                 */
#define UW2_TW_DS_YOUR      0xADFCu  /* "your"                                */
#define UW2_TW_DS_MY        0xAE01u  /* "my"                                  */
#define UW2_TW_DS_MAN       0xAE04u  /* "man"                                 */
#define UW2_TW_DS_MEN       0xAE08u  /* "men"                                 */
#define UW2_TW_E_NO_MEN     777u     /* 0x309 «You have no men.»              */
#define UW2_TW_E_ASSIGN     230u     /* 0xE6 «How many men…»                  */
#define UW2_TW_E_DISMISS    231u     /* 0xE7 «We will dismiss %d %s…»         */

/* --- Rations (Crew 5, `0x20F17` → `0x20C7B` → `0x20A45`) ------------------ */
/* `0x20875` window `0x721A(0x39, 0xE0, 0x16, style 1, 0x60)` → (456, 224)
 * 176 × 96; `[0x87F8] = 0x3B` (59 → x 472), `[0x87FA] = 0x4B`;
 * labels `DS:0xAEEB` (Water) and `DS:0xAEF1` (Food) at y 240/272;
 * bars `0x90DF`+`0x91C0` in column 66 (x 528), y 244/276;
 * values `%3d%%` (`DS:0xAEF6`/`0xAEFC`) in column 70 (x 560), y 256/288;
 * arrows `DATA1.014` `0x390`/`0x410` (2 × 16, `0x3D2`) in columns 64 and 75,
 * y 240 + 32r; hit boxes `DS:0xC20C`: 4 cells 16 × 16
 * (x 512/600, y 240+32r) + window 200..632 × 224..320;
 * editing (`0x20A63`): 0 — water−1, 1 — water+1, 2 — food−1, 3 — food+1,
 * within bounds 0..100 (`[0x2BAB]`, `[0x2BAC]` = slot `+0x1D83`, `+0x1D84`). */
#define UW2_RT_WIN_COL      0x39u    /* `mov ax,0x39` → x 456                 */
#define UW2_RT_WIN_Y        0xE0u    /* `mov dx,0xE0` → y 224                 */
#define UW2_RT_WIN_W        0x16u    /* 22 columns = 176 px                   */
#define UW2_RT_WIN_H        0x60u    /* 96 px                                 */
#define UW2_RT_WIN_STYLE    1u
#define UW2_RT_TEXT_COL     0x3Bu    /* `[0x87F8] = 0x3B` → x 472             */
#define UW2_RT_RIGHT        0x4Bu    /* `[0x87FA] = 0x4B`                     */
#define UW2_RT_LABEL_Y0     0xF0u    /* `dx = 0xF0` → 240                     */
#define UW2_RT_ROW_DY       0x20u    /* 272 / 288 / 276                       */
#define UW2_RT_BAR_DX       7u       /* `add ax,7` → column 66 (x 528)        */
#define UW2_RT_BAR_DY       4u       /* bar y = 244 + 32r                     */
#define UW2_RT_VALUE_DX     0x0Bu    /* `add ax,0xB` → column 70 (x 560)       */
#define UW2_RT_VALUE_DY     0x10u    /* value y = 256 + 32r                   */
#define UW2_RT_ARROW_L_DX   5u       /* `add cx,5` → column 64 (x 512)        */
#define UW2_RT_ARROW_R_DX   0x10u    /* `add ax,0x10` → column 75 (x 600)      */
#define UW2_RT_ARROW_W      2u
#define UW2_RT_ARROW_H      16u
#define UW2_RT_ARROW_BYTES  (2 * 16 * 4)
#define UW2_RT_ARROW_L_OFS  0x390u
#define UW2_RT_ARROW_R_OFS  0x410u
#define UW2_RT_ROWS         2u       /* water, food                           */
#define UW2_RT_CELLS        4u       /* 2 rows × 2 arrows                     */
#define UW2_RT_DS_OPAQUE    0xAEE4u  /* "C0 B7"                               */
#define UW2_RT_DS_LABELS    0xAEEBu  /* Water, then +6 = Food (0xAEF1)        */
#define UW2_RT_LABEL_STEP   6u
#define UW2_RT_DS_VALUE     0xAEF6u  /* "%3d%%" (0xAEFC — the same)           */
#define UW2_RT_OFS_WATER    0x1D83u  /* `DS:0x2BAB` = slot +0x1D83            */
#define UW2_RT_OFS_FOOD     0x1D84u  /* `DS:0x2BAC` = slot +0x1D84            */
#define UW2_RT_MAX          100u
#define UW2_RT_CELL_W       16       /* x2 − x1 = (59+11i+7 − 59−11i−5) * 8   */
#define UW2_RT_CELL_X1_L    512      /* (59 + 5) * 8                          */
#define UW2_RT_CELL_X1_R    600      /* (59 + 16) * 8                         */
#define UW2_RT_CELL_Y0      240      /* (r << 5) + 0xF0                       */
#define UW2_RT_HIT_X1       0xC8     /* 200 — window hit frame                */
#define UW2_RT_HIT_X2       0x278    /* 632                                   */
#define UW2_RT_HIT_Y1       0xE0     /* 224                                   */
#define UW2_RT_HIT_Y2       0x140    /* 320                                   */

/* --- Rearrange (Fleet 2, `0x20E21` → `0x20C76` → `0x206F5`) -------------- */
/* With one ship (`0x20732`): `0x756C(0x14, 0x80, 0x1E, style 0, 0x60)` →
 * (160, 128) 240 × 96 and message 217 «We only have one ship.».
 * Otherwise the new-order panel `0x20412(n)`: `0x756C(0x16, 0x90, 0x18,
 * style 0, (n + 2) << 4)` → (176, 144) 192 × (n+2)·16, numbers `%2d:`
 * (`DS:0xAEC1`) in column 24, y 160 + 16i; filling `0x20463` — background
 * `DS:0xAEC6` (C0 B7), `[0x87F8] = 0x18`, `[0x87FA] = 0x2B`, name in column 28
 * (`%-10s`, `DS:0xAECD`), empty row — `DS:0xAED3` (spaces).
 * Question `0x756C(0x14, 0x40, 0x1E, style 0, 0x48)` → (160, 64) 240 × 72,
 * text from y 88 (`0x44C6(0x58)`): 218 «Which ship will be the ship #%d?»
 * (argument — n − si, i.e. the number FROM ZERO); confirmation in the same window:
 * 219 «Is this OK.», and if nothing is selected — 1414
 * («Is it OK to cancel rearranging?» = `MESSAGE2.DAT` 414). */
#define UW2_RG_ONE_COL      0x14u    /* `mov ax,0x14` → x 160                 */
#define UW2_RG_ONE_Y        0x80u    /* `mov dx,0x80` → y 128                 */
#define UW2_RG_ONE_W        0x1Eu    /* 30 columns = 240 px                   */
#define UW2_RG_ONE_H        0x60u    /* 96 px                                 */
#define UW2_RG_ONE_STYLE    0u       /* `sub ax,ax; push ax`                  */
#define UW2_RG_PANEL_COL    0x16u    /* `mov ax,0x16` → x 176                 */
#define UW2_RG_PANEL_Y      0x90u    /* `mov dx,0x90` → y 144                 */
#define UW2_RG_PANEL_W      0x18u    /* 24 columns = 192 px                   */
#define UW2_RG_PANEL_STYLE  0u
#define UW2_RG_PANEL_H_ADD  2u       /* `lea ax,[di+2]; shl ax,4`             */
#define UW2_RG_PANEL_ROW_H  16u
#define UW2_RG_NUM_COL      0x18u    /* `[0x87F8] = 0x18` → x 192              */
#define UW2_RG_NUM_Y0       0xA0u    /* `(i + 0xA) << 4` → 160                */
#define UW2_RG_NAME_DX      4u       /* `add ax,4` → column 28 (x 224)        */
#define UW2_RG_RIGHT        0x2Bu    /* `[0x87FA] = 0x2B`                     */
#define UW2_RG_ASK_COL      0x14u    /* `0x756C(0x14, 0x40, 0x1E, 0, 0x48)`   */
#define UW2_RG_ASK_Y        0x40u    /* y 64                                  */
#define UW2_RG_ASK_W        0x1Eu    /* 240 px                                */
#define UW2_RG_ASK_H        0x48u    /* 72 px                                 */
#define UW2_RG_ASK_STYLE    0u
#define UW2_RG_ASK_TEXT_Y   0x58u    /* `0x44C6(0x58)` → 88                   */
#define UW2_RG_DS_NUMBER    0xAEC1u  /* "%2d:"                                */
#define UW2_RG_DS_OPAQUE    0xAEC6u  /* "C0 B7"                               */
#define UW2_RG_DS_NAME      0xAECDu  /* "%-10s"                               */
#define UW2_RG_DS_BLANK     0xAED3u  /* spaces                                */
#define UW2_RG_E_ONE_SHIP   217u     /* 0xD9                                  */
#define UW2_RG_E_QUESTION   218u     /* 0xDA «…ship #%d?»                     */
#define UW2_RG_E_OK         219u     /* 0xDB «Is this OK?»                    */
#define UW2_RG_E_CANCEL     1414u    /* 0x586 → `MESSAGE2.DAT` 414            */
#define UW2_RG_SHIPS        10u      /* arrays `[bp-0x10]`/`[bp-0x1a]`, 10 each */

/* --- Cargo Info (Fleet 4, `0x20E58` → `0xFC4:0xD816` = `0x1D456`) -------- */
/* Handler `0x1D456` — loop: ship list `0x1D375` (type `0x80`, NOT
 * ported) → card `0x1CAB4(al` = slot): commodities ONLY (without supplies);
 * if there is not a single commodity (`provisions+0x16+i == 0xFF` for all five) — the card is
 * not drawn at all (`0x1CAE4`). Window `0x721A(0x0F, 0x20, 0x19, style 0, 0x90)`
 * → (120, 32) 200 × 144; instance name (884, `DS:` — "C1%s C0") at (24, 40)
 * (`0x44CE(0x18, 0x28)`); commodity rows: `0x44CE(0x11, 0x50 + 0x10 i)` →
 * column 17 (x 136), y 80 + 16i, message 917 «%-14s %5d» with (commodity name
 * `DS:0x92A`, quantity `provisions+0x0C+2i`); at the end waiting for `0x24278` and
 * `0x7690`. */
#define UW2_CI_WIN_COL      0x0Fu    /* `mov ax,0x0F` → x 120                 */
#define UW2_CI_WIN_Y        0x20u    /* `mov dx,0x20` → y 32                  */
#define UW2_CI_WIN_W        0x19u    /* 25 columns = 200 px                   */
#define UW2_CI_WIN_H        0x90u    /* 144 px                                */
#define UW2_CI_WIN_STYLE    0u       /* `sub al,al; push ax`                  */
#define UW2_CI_NAME_COL     0x18u    /* `mov ax,0x18` → x 192                 */
#define UW2_CI_NAME_Y       0x28u    /* `mov dx,0x28` → y 40                  */
#define UW2_CI_ROW_COL      0x11u    /* `mov ax,0x11` → x 136                 */
#define UW2_CI_ROW_Y0       0x50u    /* `lea dx,[di+0x50]` → y 80             */
#define UW2_CI_ROW_DY       0x10u    /* `add di,0x10`                         */
#define UW2_CI_E_NAME       884u     /* "C1%s C0"                             */
#define UW2_CI_E_ROW        917u     /* "%-14s %5d"                           */
#define UW2_CI_GOODS        5u       /* commodities in the slot's provisions  */

/* --- supplies in the slot's provisions record --------------------------- */
#define UW2_TC_PROV_WATER   0x00u    /* word: water (divided by 10 in the card) */
#define UW2_TC_PROV_FOOD    0x02u
#define UW2_TC_PROV_LUMBER  0x04u
#define UW2_TC_PROV_SHOT    0x06u
#define UW2_TC_PROV_LOAD    0x0Au    /* word: `0x5B05` (speed cache)           */
#define UW2_TC_PROV_GOODQ   0x0Cu    /* 5 quantity words                      */
#define UW2_TC_PROV_GOODI   0x16u    /* 5 number bytes (0xFF — empty)         */
#define UW2_TC_PROV_HEALTH  0x1Cu    /* byte: health (0..100)                 */
#define UW2_TC_PROV_CAPTAIN 0x1Bu    /* byte: sailor-captain (0xFF — none)    */
#define UW2_TC_INST_BUNKS   0x14u    /* word: instance bunks                  */
#define UW2_TC_INST_CAP     0x16u    /* word: instance capacity               */
#define UW2_TC_SLOT_CREW    0x00u    /* word: ship crew                       */
#define UW2_TC_SLOT_GUNS    0x06u    /* byte: guns                            */
#define UW2_TC_SLOT_STATUS  0x08u    /* byte: `& 7` — gun type                 */
#define UW2_TC_DS_GUNFACT   0x09DEu  /* 8 words: gun factor                   */

/* Cargo row: supply id (0x80..0x83) or commodity id (0..0x2D); 0xFF — empty. */
typedef struct {
    uint8_t  id;
    unsigned amount;              /* in the units that are VISIBLE (water/food — /10) */
} uw2_tc_item;

typedef struct {
    unsigned   rows;               /* significant rows (the ship has 4 + commodities) */
    uw2_tc_item item[UW2_TC_ROWS];
} uw2_tc_list;

/* «Remaining Crew» pool (`[0xADEE]`/`[0xADF0]`). */
typedef struct {
    unsigned count;
    unsigned health;
} uw2_tw_pool;

/* Sailors from the slot's roster (`DS:0x2BAD` = slot `+0x1D85`, 30 B).
 * `with_hero` — `0x12BD2` (protagonist FIRST, then the roster),
 * otherwise `0x12C01` (roster only). Returns the number written. */
unsigned uw2_xf_mates(const uw2_save *s, unsigned slot, unsigned hero,
                      int with_hero, uint8_t out[UW2_XF_MATES_MAX]);

/* --- Transfer Cargo ------------------------------------------------------- */
/* The unload area at the start of the form is EMPTY (`0x4A0E(9, 0xFF)`). */
void uw2_tc_area_clear(uw2_tc_list *out);

/* Ship rows (`0x1F6B9`): 4 supplies + commodities, visible values. */
int uw2_tc_ship_read(const uw2_save *s, unsigned slot, unsigned ship,
                     uw2_tc_list *out);

/* Sum of quantities (`0x1FD29`): sum over 9 entries. */
unsigned uw2_tc_total(const uw2_tc_list *l);

/* Message number on exit (`0x1FD48`): 1373 (remainder present) or 219. */
unsigned uw2_tc_leave_msg(const uw2_tc_list *area);

/* `0x1F8F4`: write the ship rows back into the slot (water/food = 10 x
 * shown, `provisions+0x0A` = `0x5B05`). Returns 1 on success. */
int uw2_tc_write_back(uw2_save *s, unsigned slot, unsigned ship,
                      const uw2_tc_list *in);

/* `0x5B05(slot)`: cargo + guns + guns*factor(`DS:0x9DE`)/10 + crew. */
unsigned uw2_tc_load_5b05(const uw2_save *s, unsigned slot, unsigned ship,
                          const uint8_t *image, size_t image_size);

/* --- Change Captain ------------------------------------------------------ */
/* `0x1E9AA`: 1 if the protagonist commands at least one ship. */
int uw2_cc_can_leave(const uw2_save *s, unsigned slot, unsigned hero);

/* `0x1E8F5`: sailor `sailor` becomes the captain of ship `ship`. */
int uw2_cc_set_captain(uw2_save *s, unsigned slot, unsigned ship,
                       unsigned sailor);

/* --- Change Job Duty ----------------------------------------------------- */
/* `0x1E773`: holders of duties 3/4/5 from the roster (0xFF — nobody). */
int uw2_jd_holders(const uw2_save *s, unsigned slot, uint8_t out[UW2_JD_ROWS]);

/* `0x1EBFF`: appoint sailor `sailor` to duty `duty_idx` (0..2).
 * Returns the message number: 227 (captain), 228 (appointed), 0 — no match. */
unsigned uw2_jd_assign(uw2_save *s, unsigned slot, unsigned sailor,
                       unsigned duty_idx, uint8_t holders[UW2_JD_ROWS]);

/* Selection rectangles (`DS:0xC20C`): 3 rows + the whole window. */
unsigned uw2_jd_hitboxes(int out[][4]);

/* --- Transfer Crew ------------------------------------------------------- */
/* `0x1ED60`+`0x1EDA0`: the pool at the start of the form is EMPTY. */
void uw2_tw_pool_clear(uw2_tw_pool *p);

/* `0x1EDCD`: maximum = min(crew + pool, instance bunks `+0x14`). */
unsigned uw2_tw_max(const uw2_save *s, unsigned slot, unsigned ship,
                    const uw2_tw_pool *p);

/* `0x1EDCD`: give `count` men to the ship (health averages). */
int uw2_tw_assign(uw2_save *s, unsigned slot, unsigned ship, unsigned count,
                  uw2_tw_pool *p);

/* `0x1EF2E`: 0 — can leave without a question, otherwise message number 231. */
unsigned uw2_tw_leave_msg(const uw2_tw_pool *p);

/* --- Rations (Crew 5) ---------------------------------------------------- */
/* Slot's «Water»/«Food» shares (`[0x2BAB]`, `[0x2BAC]` = slot `+0x1D83`,
 * `+0x1D84`), 0..100. Returns 1 on success. */
int uw2_rt_shares(const uw2_save *s, unsigned slot, uint8_t out[2]);

/* Share edit (`0x20A63`): cell 0 — water−1, 1 — water+1, 2 — food−1,
 * 3 — food+1; outside 0..100 it does not change. */
void uw2_rt_adjust(uint8_t shares[2], int cell);

/* Hit rectangles (`DS:0xC20C`): 4 cells + window frame. */
unsigned uw2_rt_hitboxes(int out[][4]);

/* --- Rearrange (Fleet 2) -------------------------------------------------- */
#define UW2_RG_MODE_EMPTY 0     /* 0 ships — the body returns immediately            */
#define UW2_RG_MODE_ONE   1     /* one ship: message 217                */
#define UW2_RG_MODE_ORDER 2     /* 2 or more ships: new-order panel     */

typedef struct {
    int      mode;               /* UW2_RG_MODE_*                              */
    unsigned rows;               /* occupied slots (`0x12ACA`)                     */
    unsigned slot[UW2_RG_SHIPS]; /* `[0x73A]` — slots in list order         */
    unsigned question_msg;       /* 217 (one ship) or 218                 */
    unsigned confirm_msg;        /* 219, or 1414 if nothing is selected   */
} uw2_rg_state;

/* Read the «Rearrange» form state (`0x206F5`). Returns 1 on success. */
int uw2_rg_read(const uw2_save *s, unsigned slot, unsigned hero,
                uw2_rg_state *out);

/* Confirmation message (`0x20807`): 219 if at least one ship is selected
 * (`neworder` without 0xFF), otherwise 1414. */
unsigned uw2_rg_confirm_msg(const uint8_t neworder[UW2_RG_SHIPS]);

/* --- Cargo Info (Fleet 4) ------------------------------------------------- */
/* «Cargo Info» card (`0x1CAB4`): instance name and up to 5 commodity rows. */
typedef struct {
    int      valid;
    int      has_goods;          /* at least one commodity present — otherwise NOT drawn  */
    char     name[UW2_SAVE_SHIP_NAME_LEN];
    unsigned rows;
    unsigned good[UW2_CI_GOODS];          /* commodity number (`DS:0x92A`)         */
    unsigned qty[UW2_CI_GOODS];           /* quantity (`provisions+0x0C+2i`)   */
} uw2_ci_card;

/* Read the card for the ship slot `ship`. Returns 1 on success. */
int uw2_ci_read(const uw2_save *s, unsigned slot, unsigned ship,
                uw2_ci_card *out);

#endif /* UW2_TRANSFER_H_INCLUDED */

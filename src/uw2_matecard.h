/* uw2_matecard.h - "Mate Info" form (sailor card `0x21B15`).
 *
 * Analysis — from the card CODE (image `0x1C515` = file `0x21B15`; the handler
 * of the Info tab item `0x22A2D` = image `0x1D42D` calls list `0x1D3A9` and, for
 * the selected sailor, draws the card with `dx = 0xF`, `bx = 1`) and from the
 * research `JohanLi/.../game-details/fleet-info.md` (§"The Mate Info card").
 * Report with commands — `notes/findings/port-screen.md` §18.
 *
 * ARGUMENTS (`0x1C515`): `al` = sailor number, `dx` = text column `c`,
 * `bx` = mode (1 — port/mate card, 0 — battle and sea).
 *
 * WHAT IT DRAWS:
 *   1. window `0x707B(c, 32, 43, style 0, h=352)` → (8c, 32) 344×352;
 *   2. portrait `0x7A5A(c+2, 48, sailor)` — `KAO` 64×80 (number — word
 *      `sailor+0x12`), without transparency;
 *   3. bar `0x906(c+18, 144, 1, 224, color 2)`;
 *   4. name (897 "%8s %-8s", color 1) at column `c+15`, y 48 — `DS:0xAC11`
 *      ("ESC C0 ESC B7" — background 7) before it;
 *   5. duty line at column `c+11`, y 80 — only in mode 1 and if the sailor (or
 *      the protagonist) commands a ship: "%s of " (`DS:0xAC18`, name from
 *      `DS:0xA1E`) + ship name (925 "%s"); then "\n" (`DS:0xAC1F`);
 *   6. "Loyal to %s" (906, nation `DS:0xA2C` from `sailor+0x29 & 0x0F`), then
 *      cursor +3 columns and "Age %3d" (898) — on the same line;
 *   7. seven attributes from `c+2`, y 144+32i: "%-12s%3d" (`DS:0xAC21`, names from
 *      `DS:0xA52`, values — bytes `sailor+0x14+i`) and a SHORT bar
 *      `0x90DF`+`0x91C0` at `(c+2, 164+32i)`;
 *   8. right column from `c+20`, y 144 (line step `DS:0x87F6` = 18): in mode 1
 *      "Rank  " (899) + title name in color 5 (`DS:0xC710 + 9*rank`, rank —
 *      byte `+0x0D` of the notoriety record `0x5942(protagonist)`) or "None" (900);
 *      for a SAILOR (not the protagonist) — "Wages %3d" (901) = `10 * wage` from
 *      the roster `DS:0x2BAD`/`DS:0x2BCB` (30 records: sailor number and wage);
 *      then "Navigation Level %3d" (902, `+0x1C`), "Experience  %5d" (903,
 *      word `+0x1E`), "Battle Level     %3d" (904, `+0x1D`),
 *      "Experience  %5d" (905, word `+0x20`) — experience lines 3 columns
 *      further right (`c+23`), then `y += 10` and "Skills " (907), and from
 *      `c+21` five skills (896 "%s"): name in color 6 (908), and if bit
 *      `0x10 >> i` of byte `sailor+0x28` is set — color 0 (909).
 *
 * NUMBERS (all from the slot): sailor record `0x5952` (`DS:0x143A + 0x2A*n` =
 * slot `+0x0612 + 0x2A*n`): `+0` first name 9 B, `+9` last name 9 B, `+0x12` portrait
 * u16, `+0x14..+0x1A` seven attributes, `+0x1C` Navigation Level, `+0x1D` Battle
 * Level, `+0x1E`/`+0x20` experience (u16), `+0x22` age, `+0x24` fleet, `+0x26`
 * duty, `+0x28` skills (bits), `+0x29 & 0x0F` nation; notoriety —
 * `0x5942(n)` = `DS:0x13DE + 0x0E*n` = slot `+0x05B6 + 0x0E*n`, rank `+0x0D`.
 */
#ifndef UW2_MATECARD_H_INCLUDED
#define UW2_MATECARD_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_save.h"

#ifndef UW2_DS_OFFSET
#define UW2_DS_OFFSET 0x36570u
#endif
#define UW2_MC_DS_OFFSET UW2_DS_OFFSET

/* --- card window: `0x707B(c, 32, 43, style 0, h=0x160)` ----------------- */
#define UW2_MC_PANEL_COL     15u
#define UW2_MC_PANEL_Y       32u
#define UW2_MC_PANEL_W       43u
#define UW2_MC_PANEL_H       352u
#define UW2_MC_LINE_STEP     18u     /* DS:0x87F6 defaults to 0x12 */

/* --- images and bar ------------------------------------------------------ */
#define UW2_MC_PORTRAIT_ADD  2u      /* portrait: `0x7A5A(c+2, 48)` */
#define UW2_MC_PORTRAIT_Y    48
#define UW2_MC_STRIP_ADD     0x12u   /* `0x906(c+18, 0x90, 1, 0xE0, color 2)` */
#define UW2_MC_STRIP_Y       0x90
#define UW2_MC_STRIP_H       0xE0
#define UW2_MC_NAME_ADD      0x0Bu   /* DS:0x87F8 = c+11; name — c+15 */
#define UW2_MC_NAME_ADD2     0x0Fu
#define UW2_MC_NAME_Y        0x30
#define UW2_MC_DUTY_Y        0x50
#define UW2_MC_ATTR_ADD      2u      /* attributes: `0x44CE(c+2, 144+32i)` */
#define UW2_MC_ATTR_Y        0x90
#define UW2_MC_ATTR_DY       0x20
#define UW2_MC_BAR_Y_ADD     0xA4    /* bar: y = 164+32i (abs. ordinate) */
#define UW2_MC_ATTRS         7u
#define UW2_MC_SKILLS        5u
#define UW2_MC_RIGHT_ADD     0x14u   /* right column: DS:0x87F8 = c+20 */
#define UW2_MC_RIGHT_Y       0x90
#define UW2_MC_EXP_ADD       3u      /* experience lines 3 columns to the right */
#define UW2_MC_SKILL_X_ADD   1u      /* skills 1 column to the right */
#define UW2_MC_SKILLS_DY     10      /* `add word [0x87F4], 0xA` before "Skills" */

/* --- short bar `0x90DF` + `0x91C0` -------------------------------------- */
#define UW2_MC_BAR_W         62      /* x0..x0+61 */
#define UW2_MC_BAR_H         8
#define UW2_MC_BAR_TRACK     7u      /* 0x906(col+1, y, 7, 8, color 5) */
#define UW2_MC_BAR_INK       5u
#define UW2_MC_BAR_ENDS      6       /* 6 px ends: x0..x0+5 and x0+56..x0+61 */
#define UW2_MC_BAR_INNER_ADD 5       /* inner frame x0+5..x0+56 */
#define UW2_MC_BAR_INNER_W   56
#define UW2_MC_BAR_VALUE_X   10      /* value: 8*col+10, 2 values per px */
#define UW2_MC_BAR_VALUE_W   50      /* 50 pixels = 100 */
#define UW2_MC_BAR_RED       2u      /* `0x923F(2, 1)` */
#define UW2_MC_BAR_BLUE      1u

/* --- `MESSAGE.DAT` messages ---------------------------------------------- */
#define UW2_MC_E_SKILLNAME   896u    /* "%s"                             */
#define UW2_MC_E_NAME        897u    /* "%8s %-8s"                       */
#define UW2_MC_E_AGE         898u    /* "Age %3d"                        */
#define UW2_MC_E_RANK        899u    /* "Rank  "                         */
#define UW2_MC_E_NONE        900u    /* "None"                           */
#define UW2_MC_E_WAGES       901u    /* "Wages %3d"                      */
#define UW2_MC_E_NAVLVL      902u    /* "Navigation Level %3d"           */
#define UW2_MC_E_NAVEXP      903u    /* "Experience  %5d"                */
#define UW2_MC_E_BATLVL      904u    /* "Battle Level     %3d"           */
#define UW2_MC_E_BATEXP      905u    /* "Experience  %5d"                */
#define UW2_MC_E_LOYAL       906u    /* "Loyal to %s"                    */
#define UW2_MC_E_SKILLS      907u    /* "Skills "                        */
#define UW2_MC_E_COLOR6      908u    /* "ESC C6"                         */
#define UW2_MC_E_COLOR0      909u    /* "ESC C0"                         */
#define UW2_MC_E_SHIP        925u    /* "%s" — ship name                  */

/* --- image strings and tables -------------------------------------------- */
#define UW2_MC_DS_OPAQUE     0xAC11u /* "ESC C0 ESC B7"                  */
#define UW2_MC_DS_OF         0xAC18u /* "%s of "                         */
#define UW2_MC_DS_NL         0xAC1Fu /* "\n"                             */
#define UW2_MC_DS_ATTRFMT    0xAC21u /* "%-12s%3d"                       */
#define UW2_MC_DS_RANKFMT    0xAC2Au /* "ESC C5 %s ESC C0 \n"            */
#define UW2_MC_DS_DUTIES     0x0A1Eu /* 7 words: duties (0 — empty)      */
#define UW2_MC_DS_NATIONS    0x0A2Cu /* 8 words: nations                 */
#define UW2_MC_DS_ATTRNAMES  0x0A52u /* 7 words: Leadership … Charm      */
#define UW2_MC_DS_SKILLNAMES 0x0A48u /* 5 words: Celestial Navigation …   */
#define UW2_MC_DS_RANKNAMES  0xC710u /* 9 B per title (BSS: zeros in the image) */

/* --- sailor and notoriety record ---------------------------------------- */
#define UW2_MC_SAILOR_BYTES  0x2Au
#define UW2_MC_S_NAME        0x00u
#define UW2_MC_S_LAST        0x09u
#define UW2_MC_S_PORTRAIT    0x12u
#define UW2_MC_S_ATTR        0x14u   /* 7 bytes */
#define UW2_MC_S_NAVLVL      0x1Cu
#define UW2_MC_S_BATLVL      0x1Du
#define UW2_MC_S_NAVEXP      0x1Eu   /* u16 */
#define UW2_MC_S_BATEXP      0x20u   /* u16 */
#define UW2_MC_S_AGE         0x22u
#define UW2_MC_S_FLEET       0x24u
#define UW2_MC_S_DUTY        0x26u
#define UW2_MC_S_SKILLS      0x28u
#define UW2_MC_S_NATION      0x29u   /* low 4 bits */

/* notoriety: `0x5942(n)` = `DS:0x13DE + 0x0E*n` = slot `+0x05B6 + 0x0E*n` */
#define UW2_MC_FAME_OF_PR    0x0Du    /* protagonist rank; 0 — "None"      */
/* crew roster (30 records): `DS:0x2BAD + i` — sailor, `DS:0x2BCB + i` —
 * wage (in tens); 0x2BAD − 0xE28 = slot `+0x1D85`, 0x2BCB → `+0x1DA3` */
#define UW2_MC_OFS_ROSTER    0x1D85u
#define UW2_MC_OFS_WAGES     0x1DA3u
#define UW2_MC_ROSTER_N      30u
#define UW2_MC_ROSTER_EMPTY  0xFFu
#define UW2_MC_WAGE_SCALE    10u

/* The card state that was read. */
typedef struct {
    int      valid;
    unsigned sailor;            /* sailor number 0..119 */
    unsigned mode;              /* bx: 1 — port card, 0 — battle/sea */
    char     first[10];
    char     last[10];
    unsigned age;
    unsigned portrait;          /* word `+0x12` — KAO record number */
    unsigned portrait_special;  /* (`+0x13` & 0xC0) != 0 → path 0x79B6 */
    unsigned nation;            /* `+0x29 & 0x0F` */
    unsigned duty;              /* `+0x26` */
    int      is_protagonist;    /* `al == [0x1439]` (slot hero) */
    int      has_ship;          /* ship under command found */
    unsigned ship_slot;         /* 0..9 */
    char     ship_name[UW2_SAVE_SHIP_NAME_LEN];
    unsigned rank;              /* protagonist rank (`+0x0D`), 0 — "None" */
    unsigned wages;             /* 10 * wage from the roster (0 — not in the roster) */
    unsigned attr[UW2_MC_ATTRS];/* attributes `+0x14+i` */
    unsigned nav_level;         /* `+0x1C` */
    unsigned nav_exp;           /* word `+0x1E` */
    unsigned battle_level;      /* `+0x1D` */
    unsigned battle_exp;        /* word `+0x20` */
    unsigned skills;            /* byte `+0x28` (bits 0x10 >> i) */
} uw2_mc_card;

/* All card points relative to its column. */
typedef struct {
    int panel_x, panel_y, panel_w, panel_h;
    int portrait_x, portrait_y;
    int strip_x, strip_y, strip_w, strip_h;
    int name_x, name_y;             /* column c+15, y 48 */
    int duty_x, duty_y;             /* column c+11, y 80 */
    int loyal_x, loyal_y;           /* column c+11, y 98 (after "\n") */
    int age_extra_cols;             /* +3 columns after "Loyal to %s" */
    int attr_x[UW2_MC_ATTRS], attr_y[UW2_MC_ATTRS];
    int bar_col[UW2_MC_ATTRS], bar_y[UW2_MC_ATTRS];   /* bar column and y */
    int right_x, right_x_exp, right_x_skill;
    int right_y[7];                 /* right-column lines: 0 — Rank/Wages,
                                       1 — NavLevel, 2 — NavExp, 3 — BatLevel,
                                       4 — BatExp, 5 — Skills, 6 — first skill */
} uw2_mc_layout;

/* Read sailor `sailor`'s card from the slot. `mode` — 1 (port) or 0.
 * `image` — MAIN.EXE image (name tables); 1 — read. */
int uw2_mc_read(const uw2_save *s, unsigned slot, unsigned sailor, unsigned mode,
                const uint8_t *image, size_t image_size, uw2_mc_card *out);

/* First sailor of the protagonist's crew (fleet = `protagonist[0x24]`, duty
 * `+0x26 != 0`) — for a key without a number; −1 if there is no crew. */
int uw2_mc_first_sailor(const uw2_save *s, unsigned slot, unsigned hero);

/* String from the image word table (`DS:0x0A1E`/`0x0A2C`/`0x0A52`/`0x0A48`):
 * `index` — pointer number. NULL if the image is too small or the pointer is 0. */
const char *uw2_mc_table(const uint8_t *image, size_t image_size, uint16_t table_ds,
                         unsigned index);

void uw2_mc_layout_get(unsigned col, unsigned mode, uw2_mc_layout *out);

/* Short bar `0x90DF` + `0x91C0`: x0 = 8*col+4, 62 × 8; value —
 * `value/2` pixels of color `red` from x0+6 (50 pixels = 100), the rest —
 * color `blue` up to x0+55. */
void uw2_mc_draw_short_bar(uint8_t *canvas, int w, int h, int col, int y,
                           unsigned value, uint8_t red, uint8_t blue);

#endif /* UW2_MATECARD_H_INCLUDED */

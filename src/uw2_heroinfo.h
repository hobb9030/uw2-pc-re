/* uw2_heroinfo.h - the "Hero Info" form (hero card `0x21EE3`).
 *
 * Analysis is based on the card's CODE (image `0x1C8E3` = file `0x21EE3`; the
 * handler for the Info tab item `0x22A35`/`0x1D451` calls `0x1C8E3`) and on the research
 * `JohanLi/.../game-details/fleet-info.md` (§"Hero Info"). Report with commands —
 * `notes/findings/port-screen.md` §19.
 *
 * WHAT IT DRAWS (`0x1C8E3`):
 *   1. `MENU.DAT` record 42 (`lcall 0x2DFF:0x5E1A`, ax = 0x2a) — three fame
 *      labels: Trade, Piracy, Adventure;
 *   2. window `0x707B(0x0F, 0x20, 0x27, style 0, h = 0xA8)` → column 15, y 32,
 *      **39 × 168**;
 *   3. from column 0x11 (17):
 *        910 "Gold               Friendship" (color 1) — y 0x30 (48);
 *        911 "Gold Coins  %5d" — y 0x48 (72), value = **gold % 10000**;
 *        912 "Gold Ingots %5u" — y 0x58 (88), value = **gold / 10000**;
 *        913 "Fame" (color 1) — y 0x70 (112);
 *        three lines 914 "%-11s %5u" — (17, 136+16i): name from record 42 and the
 *        fame word `+2*i` of the fame record (`0x5942(protagonist)`);
 *   4. from column 0x24 (36), y = 0x48 + 16i (72, 88, …):
 *        915 "%-12s" — nation name (`DS:0x0A2C`, 8 words), then the friendship
 *        line from column 48 (after 12 characters): if byte `fame+6+i` < 100 —
 *        first 916 (color 2), then `|f−100|` with format `DS:0xAC34` "  -%d"
 *        when < 10, `DS:0xAC3A` "-%3d" when exactly 100, `DS:0xAC3F` " -%2d" otherwise;
 *        if >= 100 — `f−100` with format `DS:0xAC45` " %3d" (the color does not change);
 *   5. at the end — waiting for a message (`FC4:0x4638`), cursor 24 px below
 *      the last nation line.
 *
 * NUMBERS: gold — `u32` at `DS:0x1432` = slot `+0x060A`; fame record —
 * `0x5942(n)` = `DS:0x13DE + 0x0E*n` = slot `+0x05B6 + 0x0E*n`: three fame
 * words `+0..+5` (Trade, Piracy, Adventure), six friendship bytes `+6..+0x0B`,
 * `+0x0C`, `+0x0D` — rank (shown by the sailor card, §18).
 */
#ifndef UW2_HEROINFO_H_INCLUDED
#define UW2_HEROINFO_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_save.h"

#ifndef UW2_DS_OFFSET
#define UW2_DS_OFFSET 0x36570u
#endif
#define UW2_HI_DS_OFFSET UW2_DS_OFFSET

/* Window `0x707B(15, 32, 39, style 0, 168)`. */
#define UW2_HI_PANEL_COL   15u
#define UW2_HI_PANEL_Y     32u
#define UW2_HI_PANEL_W     39u
#define UW2_HI_PANEL_H     168u
#define UW2_HI_TEXT_COL    0x11u     /* 17 — the left-hand column */
#define UW2_HI_Y_TITLE     0x30      /* 48 — 910 */
#define UW2_HI_Y_COINS     0x48      /* 72 — 911 */
#define UW2_HI_Y_INGOTS    0x58      /* 88 — 912 */
#define UW2_HI_Y_FAME      0x70      /* 112 — 913 */
#define UW2_HI_FAME_Y0     0x88      /* 136 — three 914 lines, step 16 */
#define UW2_HI_FAME_DY     0x10
#define UW2_HI_FAME_N      3u
#define UW2_HI_NATION_COL  0x24u     /* 36 — nation column */
#define UW2_HI_NATION_Y0   0x48      /* 72 — 915, step 16 */
#define UW2_HI_NATION_DY   0x10
#define UW2_HI_NATIONS     6u        /* six nations (without Piracy) */
#define UW2_HI_FRIEND_DX   12u       /* friendship line — after «%-12s» */

/* Messages and image strings. */
#define UW2_HI_E_TITLE     910u      /* "Gold               Friendship" */
#define UW2_HI_E_COINS     911u      /* "Gold Coins  %5d"                */
#define UW2_HI_E_INGOTS    912u      /* "Gold Ingots %5u"                */
#define UW2_HI_E_FAME      913u      /* "Fame"                           */
#define UW2_HI_E_FAMEROW   914u      /* "%-11s %5u"                      */
#define UW2_HI_E_NATION    915u      /* "%-12s"                          */
#define UW2_HI_E_COLOR2    916u      /* "ESC C2" — negative friendship   */
#define UW2_HI_DS_F_LT10   0xAC34u   /* "  -%d"                          */
#define UW2_HI_DS_F_100    0xAC3Au   /* "-%3d"                           */
#define UW2_HI_DS_F_LT100  0xAC3Fu   /* " -%2d"                          */
#define UW2_HI_DS_F_GE100  0xAC45u   /* " %3d"                           */
#define UW2_HI_DS_NATIONS  0x0A2Cu   /* 8 words: nation names (first 6)  */

/* Fame record in the slot. */
#define UW2_HI_FAME_OFS    0x05B6u   /* `0x5942(n)` = `DS:0x13DE + 0x0E*n` */
#define UW2_HI_FAME_SIZE   0x0Eu
#define UW2_HI_FAME_FRIEND 0x06u     /* six friendship bytes */
#define UW2_HI_FAME_RANK   0x0Du
#define UW2_HI_GOLD_MOD    10000u

/* The card state that was read. */
typedef struct {
    int      valid;
    uint32_t gold;                   /* `u32` slot `+0x060A` */
    unsigned coins;                  /* gold % 10000 */
    unsigned ingots;                 /* gold / 10000 */
    unsigned fame[UW2_HI_FAME_N];    /* three fame words */
    unsigned friendship[UW2_HI_NATIONS];
    unsigned rank;
} uw2_hi_card;

/* All card points relative to its column. */
typedef struct {
    int panel_x, panel_y, panel_w, panel_h;
    int text_x, title_y, coins_y, ingots_y, fame_title_y;
    int fame_x[UW2_HI_FAME_N], fame_row_y[UW2_HI_FAME_N];
    int nation_x, nation_y[UW2_HI_NATIONS];
    int friend_col[UW2_HI_NATIONS];  /* column of the friendship line (nation + 12) */
} uw2_hi_layout;

/* Read the card (gold, fame, friendship) from the slot. */
int uw2_hi_read(const uw2_save *s, unsigned slot, unsigned hero,
                uw2_hi_card *out);

void uw2_hi_layout_get(unsigned col, uw2_hi_layout *out);

/* Friendship line: `|f − 100|` with the format from the image. `*neg` = 1 if 916
 * (color 2) is printed before it, i.e. f < 100. `image` — the MAIN.EXE image. */
int uw2_hi_friend_text(const uint8_t *image, size_t image_size, unsigned f,
                       char *out, size_t n, int *neg);

/* String from the image's word table (nations `DS:0x0A2C`). */
const char *uw2_hi_nation(const uint8_t *image, size_t image_size, unsigned i);

#endif /* UW2_HEROINFO_H_INCLUDED */

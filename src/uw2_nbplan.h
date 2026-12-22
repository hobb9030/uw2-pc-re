/* uw2_nbplan.h — layout of the naval battle Plan window.
 *
 * Behavior and geometry: `naval-battle.md` §Plan and Order,
 * `MAIN.EXE 0x1077B` (file offset; code SEG0 0xB17B) and the strings
 * `DS:0x918C`/`0x9194`/`0x919C`/`0x91A4`/`0x91AC`/`0x91B4`.
 *
 * Top line (as on entry) — (432, 336), color 7; arrows —
 * a row of three glyphs 0x60 ("down") at (456, 352), color 7; bottom
 * line (current orders) — (432, 368), color 6. Each line is three
 * fields of 7 characters; labels keep the original's leading/trailing spaces.
 * Selection boxes: 48x16 with step 56 from x 440, y 368. The cursor starts at
 * the first box and is drawn in color 7 via XOR over the whole box.
 */
#ifndef UW2_NBPLAN_H_INCLUDED
#define UW2_NBPLAN_H_INCLUDED

#include <stddef.h>

#define UW2_NBPLAN_BOXES      3u
#define UW2_NBPLAN_TEXT_X     432
#define UW2_NBPLAN_TOP_Y      336
#define UW2_NBPLAN_BOTTOM_Y   368
#define UW2_NBPLAN_BOX_X      440
#define UW2_NBPLAN_BOX_Y      368
#define UW2_NBPLAN_BOX_W      48
#define UW2_NBPLAN_BOX_H      16
#define UW2_NBPLAN_BOX_STEP   56
#define UW2_NBPLAN_ARROW_X    456
#define UW2_NBPLAN_ARROW_Y    352
#define UW2_NBPLAN_ARROW_STR  "`      `      `"
#define UW2_NBPLAN_CELL_CHARS 7u
#define UW2_NBPLAN_TEXT_CHARS (UW2_NBPLAN_BOXES * UW2_NBPLAN_CELL_CHARS)

#define UW2_NBPLAN_BIT_FLEE   0x08u
#define UW2_NBPLAN_BIT_PACK   0x04u
#define UW2_NBPLAN_BIT_CHASE  0x01u

/* Label for one setting (7 characters, with spaces as in DS:0x918C). */
const char *uw2_nbplan_label(unsigned orders, unsigned index);

/* Whole line of three labels (21 characters + NUL). */
void uw2_nbplan_text(unsigned orders, char *out, size_t cap);

/* Rectangle of box index (0..2); returns 0 for an invalid index. */
int uw2_nbplan_box(unsigned index, int *x, int *y, int *w, int *h);

/* Box under a screen point, or -1. */
int uw2_nbplan_hit(int x, int y);

/* Move the cursor left/right within a single line (edges do not wrap). */
unsigned uw2_nbplan_move(unsigned cursor, int dx);

/* Order bit for box index (0 — 0x08 Flee, 1 — 0x04 Pack, 2 — 0x01). */
unsigned uw2_nbplan_bit(unsigned index);

#endif /* UW2_NBPLAN_H_INCLUDED */

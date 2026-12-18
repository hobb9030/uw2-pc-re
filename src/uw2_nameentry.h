/* uw2_nameentry.h - first and last name input: the game's keyboard window.
 *
 * Reconstructed from the MAIN.EXE code (addresses are IMAGE offsets):
 *
 *   0x15FF4  frame (0x28,0x30,0x28,0x60) style 1 + message 940
 *            ("Enter a new name. Select ESC to use the default name."),
 *            then `lcall 0x2DFF:0x2FDE` = image 0x30FCE — NAME INPUT
 *   0x30FCE  `si = [0x1439] -> lcall 0:5952` (hero record);
 *            `ax=0; dx=8; call 0x30F30` (hint window "First name?"),
 *            `bx=si; al=8; call 0x30DDA` (input into the record's FIRST NAME field, up to 8 characters);
 *            Esc (al==2) -> exit with cancel; then the same for the LAST NAME field
 *            (`bx = si+9`, hint "Last name? ").
 *   0x30DDA  the input itself: window `0x756C(0, 0, 29 columns, 160, style 1)` — this is
 *            `uw2_ne_window`; key labels from MENU.DAT 31 and 32; 66 picker
 *            elements (`0x30BD5`), waiting for a key `lcall 0xFC4:0x365E`,
 *            applying the choice `0x30D5D`, adding a character `0x30D11`.
 *   0x30F30  hint window: `0x756C(29-n-3, 256, max(n+6,17) columns, 80, style 0)`,
 *            hint text at (29-n-3, 272) and `_` at each of n positions at
 *            (29-n-3+i, 312); input line — DS:0xBAF9 (buffer), counter DS:0xBF88.
 *
 * Picker element geometry (0x30BD5, 4 words per element in DS:0xA80C+8*i):
 *   0..3   Esc, Enter, Del, Space: (16 + 48*i, 16), 40 x 16
 *   4..65  `0-9 A-Z a-z`: column (i-4) % 12, line (i-4) / 12:
 *          (16 + 16*column, 48 + 16*line), 8 x 16
 * Element counter — DS:0xA560 = 0x42 (66).
 *
 * Labels: MENU.DAT 31 = `Esc   Enter  Del  Space` (one line, output
 * entirely at (2,16) — that is how keys are labeled with a 48 px step), MENU.DAT 32 —
 * six lines via TAB: `0 1 … B`, `C … N`, `O … Z`, `a … l`, `m … x`, `y z`,
 * each at (2, 48+16*line).
 *
 * Keys: digit/letter — add a character, Space — space, Del (Backspace) —
 * remove the last one, Enter — accept, Esc — cancel (for a new name Esc =
 * default name, see 0x30FCE: 0 is returned -> the name does not change).
 */
#ifndef UW2_NAMEENTRY_H_INCLUDED
#define UW2_NAMEENTRY_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_dialog.h"
#include "uw2_font.h"
#include "uw2_newgame.h"
#include "uw2_panel.h"
#include "uw2_text.h"

/* Keyboard window (0x30DDA: `push 0A0h; push 1; ax=0; dx=0; bx=1Dh`). */
#define UW2_NE_WINDOW_X8    0
#define UW2_NE_WINDOW_Y     0
#define UW2_NE_WINDOW_W8    0x1Du
#define UW2_NE_WINDOW_H     0xA0u
#define UW2_NE_WINDOW_STYLE 1u

/* Hint window (0x30F30). */
#define UW2_NE_PROMPT_MARGIN 3      /* column = 29 - n - 3 */
#define UW2_NE_PROMPT_Y      0x100u /* 256 */
#define UW2_NE_PROMPT_H      0x50u  /* 80 */
#define UW2_NE_PROMPT_STYLE  0u
#define UW2_NE_PROMPT_MIN_W  17u    /* `max(n+6, 17)` — lcall 0:4B5Bh */
#define UW2_NE_PROMPT_BIAS   6u
#define UW2_NE_PROMPT_TEXT_DY 0x20u /* 304 - 32 = 272 */
#define UW2_NE_INPUT_DY      8u     /* input line: y_window + 8 = 312 */

/* Key geometry (0x30BD5). */
#define UW2_NE_ITEMS        0x42u   /* DS:0xA560 */
#define UW2_NE_SPECIAL      4u      /* Esc, Enter, Del, Space */
#define UW2_NE_SPECIAL_X0   16
#define UW2_NE_SPECIAL_STEP 0x30    /* 48 */
#define UW2_NE_SPECIAL_W    0x28    /* 40 */
#define UW2_NE_SPECIAL_Y    16
#define UW2_NE_SPECIAL_H    16
#define UW2_NE_CHAR_X0      16
#define UW2_NE_CHAR_Y0      48
#define UW2_NE_CHAR_W       8
#define UW2_NE_CHAR_H       16
#define UW2_NE_CHAR_COLS    12
#define UW2_NE_CHAR_STEP    16

/* Key labels — MENU.DAT records. */
#define UW2_NE_MENU_SPECIAL_ROW 31u
#define UW2_NE_MENU_CHAR_ROWS   32u

/* Indices of special elements in the picker. */
#define UW2_NE_ITEM_ESC     0u
#define UW2_NE_ITEM_ENTER   1u
#define UW2_NE_ITEM_DEL     2u
#define UW2_NE_ITEM_SPACE   3u
#define UW2_NE_ITEM_FIRST_CHAR 4u

/* What the input returned (0x30D5D and 0x30FCE: 0 — accepted, 2 — Esc). */
typedef enum {
    UW2_NE_RESULT_NONE = 0,
    UW2_NE_RESULT_EDITED,      /* text changed */
    UW2_NE_RESULT_ACCEPT,      /* Enter: accept */
    UW2_NE_RESULT_CANCEL       /* Esc: keep the default name */
} uw2_ne_result;

typedef enum {
    UW2_NE_KEY_NONE = 0,
    UW2_NE_KEY_ESC,
    UW2_NE_KEY_ENTER,
    UW2_NE_KEY_DEL,
    UW2_NE_KEY_SPACE,
    UW2_NE_KEY_CHAR            /* ch = '0'..'9','A'..'Z','a'..'z' */
} uw2_ne_key_kind;

typedef struct {
    uw2_ne_key_kind kind;
    int             ch;
} uw2_ne_key;

typedef struct {
    char text[UW2_NG_NAME_MAX + 1];   /* typed text (DS:0xBF7E, no longer than 8) */
    int  len;                         /* DS:0xBF88 */
    int  max_len;                     /* argument `al` of call 0x30DDA (8) */
    int  done;                        /* 1 — input finished (Enter or Esc) */
    int  cancelled;                   /* 1 — Esc (default name) */
} uw2_ne_entry;

/* Picker element rectangle (indices 0..65). */
void uw2_ne_item_rect(unsigned item, int *x, int *y, int *w, int *h);

/* Picker element for a character and back: 4..13 — `0`..`9`, 14..39 — `A`..`Z`,
 * 40..65 — `a`..`z`; outside the set -1 / 0. */
int uw2_ne_item_for_char(int ch);
int uw2_ne_char_for_item(unsigned item);

/* Start input: max_len characters (always 8 in the game). */
void uw2_ne_init(uw2_ne_entry *e, int max_len);

/* Apply a key press: like 0x30D5D (special keys) and 0x30D11 (character). */
uw2_ne_result uw2_ne_apply(uw2_ne_entry *e, const uw2_ne_key *key);

/* Hint window for length n: column 29-n-3, y 256, width max(n+6,17), h 80. */
void uw2_ne_prompt_rect(int n, uw2_dlg_rect *box);

/* Column of the hint text and input lines — `[0xBF8C] = 29 - n` (window 3 to the left). */
int uw2_ne_prompt_col(int n);

/* Hint text by field number: 0 — "First name?", 1 — "Last name? "
 * (DS:0xBAFA / DS:0xBB06; in the code they are selected by `ax` = 0..3, 2/3 — ship/port). */
const char *uw2_ne_prompt_text(unsigned field);

/* Draw the entire input window into the index canvas: keyboard frame, key labels,
 * hint window, hint and typed characters (the current position
 * is underlined in color 5 — DS:0xBAEC `ESC C5_`, the rest in color 0). */
int uw2_ne_draw(uint8_t *canvas, int canvas_w, int canvas_h,
                const uw2_panel_tiles *tiles, const uw2_font *font,
                const uw2_text_bank *menu, const uw2_ne_entry *e, unsigned field);

#endif /* UW2_NAMEENTRY_H_INCLUDED */

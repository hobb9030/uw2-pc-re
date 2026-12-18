/* uw2_loadsave.h - "Load Game": slot selection screen and confirmation.
 *
 * All taken from the code of the "Load Game" menu item handler `0x16A6E` (image)
 * and its helpers; report with commands — `notes/findings/load-save.md`.
 *
 *   0x16A6E  `lcall 0:1Ch` — open the file `DS:0C1Ch` (save slots)
 *            `call 0x16661` — slot selection screen (shared by Load and Save)
 *            `lcall 0:30h`  — close the file; return AX = result
 *
 *   0x16661  clear 150 B at `[bp-98h]`
 *            `call 0x16553` — read 150 B from the file = HEADER
 *                             (10 slots × 15 B), `lcall 0:0AAh` with 0x96
 *            `call 0x16508` — build 12 hit rectangles
 *            `call 0x13FF1` with al=0x0A, dl=1, bl=1 — picker for 10 positions
 *            if the slot is empty (`[bp+idx*15-98h] == 0`):
 *                 window `0x721A` (column 0x19, y 0x100, 0x1E columns, 0x30, style 1)
 *                 text (0x1B, 0x110) — message 953 "There are no saved games."
 *            otherwise:
 *                 window `0x721A` (column 0x18, y 0x100, 0x20 columns, 0x30, style 1)
 *                 text (0x1A, 0x110) — message 952 "Is it OK to load this game?"
 *                 `call 0x14169` — YES/NO box; "no" -> close the window and repeat
 *            `lcall 0:378Ch` with offset `idx*0x7CC8 + 0x97` — read the slot
 *
 *   0x16508  hit rectangles (stride 8 B per slot):
 *              x1 = 0xA8 (168), x2 = 0x1D8 (472)
 *              y1 = (idx + 6) * 16, y2 = y1 + 16          -> 10 rows with y=96
 *            twelfth rectangle (idx=10): x 168..472, y 0x30..0x150 —
 *            drag/scroll strip for the whole list
 */
#ifndef UW2_LOADSAVE_H_INCLUDED
#define UW2_LOADSAVE_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_font.h"
#include "uw2_panel.h"
#include "uw2_save.h"

#define UW2_LS_SLOTS        10u
#define UW2_LS_HEADER_BYTES 0x96u      /* `mov ax,0x96` before reading the header */
#define UW2_LS_PICKER_COUNT 0x0Au      /* `mov al,0x0A` before 0x13FF1 */

/* List rows: `0x16508`, stride 8 B per slot. */
#define UW2_LS_ROW_X1       0xA8u      /* 168 = column 21 */
#define UW2_LS_ROW_X2       0x1D8u     /* 472 */
#define UW2_LS_ROW_TOP      6u         /* y1 = (idx + 6) * 16 */
#define UW2_LS_ROW_STEP     16u
#define UW2_LS_STRIP_Y1     0x30u      /* strip for the whole list */
#define UW2_LS_STRIP_Y2     0x150u

/* Confirmation window (`0x721A` from the stack: height 0x30, style 1). */
#define UW2_LS_CONF_COL      0x18u     /* 24 */
#define UW2_LS_CONF_Y        0x100u    /* 256 */
#define UW2_LS_CONF_W        0x20u     /* 32 columns */
#define UW2_LS_CONF_H        0x30u     /* 48 rows */
#define UW2_LS_CONF_TEXT_COL 0x1Au     /* 26 */
#define UW2_LS_CONF_TEXT_Y   0x110u    /* 272 */

/* "No saved games" window. */
#define UW2_LS_EMPTY_COL      0x19u    /* 25 */
#define UW2_LS_EMPTY_W        0x1Eu    /* 30 columns */
#define UW2_LS_EMPTY_TEXT_COL 0x1Bu    /* 27 */

/* Messages (`MESSAGE.DAT`). */
#define UW2_LS_MSG_LIST  951u          /* «Select a game slot.» */
#define UW2_LS_MSG_LOAD  952u          /* «Is it OK to load this game?» */
#define UW2_LS_MSG_EMPTY 953u          /* «There are no saved games.» */
#define UW2_LS_MSG_SAVE  954u          /* «Is it OK to save this game?» */

/* What the screen does: the same code `0x16661` serves both menu items. */
typedef enum {
    UW2_LS_MODE_LOAD = 0,
    UW2_LS_MODE_SAVE = 1
} uw2_ls_mode;

typedef struct {
    unsigned index;        /* 0..9 */
    unsigned occupied;     /* header: first byte of the 15-byte record != 0 */
    char     label[16];    /* 12 characters "Mon/DD/YYYY" + NUL */
    unsigned hdr_port;     /* +12 of the header record (matched the slot's port) */
    unsigned hero;         /* +13 of the header record */
    unsigned port;         /* from the slot: +0x0A */
    unsigned year, month, day, tick;
    unsigned hour, minute;
    uint32_t gold;
} uw2_ls_entry;

/* Read 10 header records and slot fields. Unoccupied slots remain with
 * occupied = 0 (the other fields are zero). Returns the number of occupied slots. */
unsigned uw2_ls_read(const uw2_save *save, uw2_ls_entry out[UW2_LS_SLOTS]);

/* List row under point y (the caller checks x in 0xA8..0x1D8);
 * -1 — outside the rows. */
int uw2_ls_row_at(int y);

/* Confirmation message text for the slot (952 for Load, 954 for Save) or
 * 953 if the slot is empty. */
unsigned uw2_ls_message(const uw2_ls_entry *e, uw2_ls_mode mode);

/* Draw the 10-slot list in the game font: occupied rows show the label and
 * "Mon/DD/YYYY  port N  gold", empty rows a dash. `cursor` is highlighted
 * (color-0 bar + color-7 text, like a selected menu item).
 * Returns the number of rows drawn. */
unsigned uw2_ls_draw(const uw2_font *font, const uw2_panel_tiles *tiles,
                     uint8_t *canvas, int w, int h, const uw2_ls_entry *entries,
                     int cursor, int have_font);

/* Confirmation window for the selected slot (`0x721A` frame + message text).
 * `text` — the prepared message text (or NULL). */
void uw2_ls_draw_confirm(const uw2_font *font, const uw2_panel_tiles *tiles,
                         uint8_t *canvas, int w, int h, const uw2_ls_entry *e,
                         uw2_ls_mode mode, const char *text);

#endif /* UW2_LOADSAVE_H_INCLUDED */

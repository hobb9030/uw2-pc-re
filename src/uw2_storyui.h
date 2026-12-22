/* uw2_storyui.h - headless story UI primitives (T-STORY-01b).
 *
 * The story host calls application code for panels, text pages, waits,
 * yes/no and forced menus.  This module keeps that presentation state in a
 * testable form and dispatches keyboard/mouse input without SDL.
 *
 * Existing proven pieces are reused:
 *   - uw2_dialog: panel stack, text buffer, 6/8-line pages, wait/caret;
 *   - uw2_yesno : GRAPH.DAT record 0 prompt, drag and keyboard/mouse choice.
 * Added here:
 *   - forced C9 menu from an MES record (up to 8 lines, zero-based result);
 *   - unified event dispatch for wait, yes/no and menu modes.
 *
 * Menu geometry from the original C9 path: column 60, y 80, step 24 px
 * (notes/findings/port-screen.md section 14.2 and dialog-layer.md).
 * New documentation is in English.
 */
#ifndef UW2_STORYUI_H
#define UW2_STORYUI_H

#include <stddef.h>
#include <stdint.h>

#include "uw2_dialog.h"
#include "uw2_kbd.h"
#include "uw2_yesno.h"

#define UW2_SUI_MENU_MAX   8u
#define UW2_SUI_MENU_COL   60u
#define UW2_SUI_MENU_Y     80u
#define UW2_SUI_MENU_STEP  24u

typedef enum {
    UW2_SUI_IDLE = 0,
    UW2_SUI_WAIT,      /* C7 / page-break wait */
    UW2_SUI_PAGER,     /* paged C8 text */
    UW2_SUI_YESNO,     /* E9 prompt */
    UW2_SUI_MENU       /* C9 forced menu */
} uw2_sui_mode;

typedef enum {
    UW2_SUI_EV_NONE = 0,
    UW2_SUI_EV_IGNORED,
    UW2_SUI_EV_WAIT_DISMISS,
    UW2_SUI_EV_WAIT_ABORT,
    UW2_SUI_EV_YES,
    UW2_SUI_EV_NO,
    UW2_SUI_EV_MENU_MOVE,
    UW2_SUI_EV_MENU_SELECT
} uw2_sui_event;

typedef struct {
    uw2_dlg_state dlg;
    uw2_yesno yn;
    uw2_sui_mode mode;
    unsigned menu_count;
    unsigned menu_cursor;
    int menu_selected;
} uw2_storyui;

void uw2_sui_init(uw2_storyui *ui);

/* Panel wrappers (C0/C3/C4/C5). */
uw2_dlg_action uw2_sui_panel_open(uw2_storyui *ui, uint8_t n);
uw2_dlg_action uw2_sui_panel_close(uw2_storyui *ui);
uint16_t uw2_sui_panel_close_all(uw2_storyui *ui);
uw2_dlg_action uw2_sui_panel_select(uw2_storyui *ui, uint8_t n);

/* C8 message: load/split, begin paging, show the first page.  Returns the
 * number of pages (0 if the text is empty). */
unsigned uw2_sui_show_text(uw2_storyui *ui, const char *text);
/* CC/CD line: load/split one message without starting a pager. */
int uw2_sui_show_line(uw2_storyui *ui, const char *text);
/* Current page lines/advance.  advance=1 starts the page-break wait. */
unsigned uw2_sui_page_lines(const uw2_storyui *ui, uint16_t *out, uint16_t cap);
int uw2_sui_text_next_page(uw2_storyui *ui);

/* C7 wait. */
void uw2_sui_wait_begin(uw2_storyui *ui);

/* E9 yes/no.  choice is 0=YES, 1=NO at init (as uw2_yesno). */
void uw2_sui_yesno_begin(uw2_storyui *ui, int left, int right, int y);

/* C9 forced menu from a newline-separated text.  Returns the item count
 * (capped at UW2_SUI_MENU_MAX). */
unsigned uw2_sui_menu_begin(uw2_storyui *ui, const char *text);

/* Input dispatch.  Returns the semantic event and, for menu/yes-no, the
 * selected value through *value (0/1 for yes/no, 0..count-1 for menu). */
uw2_sui_event uw2_sui_key(uw2_storyui *ui, uint8_t key, unsigned *value);
uw2_sui_event uw2_sui_mouse_press(uw2_storyui *ui, int x, int y);
void uw2_sui_mouse_move(uw2_storyui *ui, int x, int y);
uw2_sui_event uw2_sui_mouse_release(uw2_storyui *ui, int x, int y,
                                    unsigned *value);

uw2_sui_mode uw2_sui_mode_of(const uw2_storyui *ui);
const uw2_dlg_state *uw2_sui_dialog(const uw2_storyui *ui);
const uw2_yesno *uw2_sui_yesno(const uw2_storyui *ui);
unsigned uw2_sui_menu_count(const uw2_storyui *ui);
unsigned uw2_sui_menu_cursor(const uw2_storyui *ui);
int uw2_sui_menu_selected(const uw2_storyui *ui);
const char *uw2_sui_menu_line(const uw2_storyui *ui, unsigned index);

#endif /* UW2_STORYUI_H */

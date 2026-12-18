/* uw2_dialog.h - UW2 dialog layer: panels, text pages, key waiting.
 *
 * Reconstructed from the MAIN.EXE disassembly (src/main/asm/seg0..3_mono.asm).
 * Coordinate systems in this file are the same as in the original:
 *   x, w  - "byte columns": 8-pixel units, 0..79 (loc_0012E checks
 *           x <= 0x4F and x + w <= 0x50);
 *   y, h  - scanlines, 0..399 (loc_0012E: y <= 0x18F, y + h <= 0x190).
 * Unit check - loc_0012E (image 0x12E), see notes/findings/dialog-layer.md.
 *
 * What is modeled (addresses = offsets in the image, Ghidra = image + 0x10000):
 *
 *   panels            DS:0xBC18 + 24*n     - 4 records of 24 B each (loc_321F4: n < 4)
 *                     DS:0xBC78           - current record (0 = none)
 *                     DS:0xBC7B           - number of open panels, no more than 2
 *                     DS:0xBC7C/0xBC7D    - stack of open panels (0xFF = empty)
 *                     DS:0xBC7E           - current VM opcode
 *      C0 loc_321F4   C3 loc_32250   C4 loc_322AD   C5 loc_322F5   C8 loc_32320
 *
 *   text              DS:0x620           - MES record buffer (0x118 B up to DS:0x738)
 *                     DS:0xBC80 + 2*k    - line pointers, up to 8 (f_32EC9)
 *                     DS:0x87F2..0x8812  - output cursor and field bounds
 *                     DS:0x880A/0x880C   - top/bottom of the text field (pagination)
 *                     DS:0x880E          - 1 = pagination enabled (C8 only)
 *                     DS:0x87F6          - line step, 0x12 = 18 in the image
 *
 *   key waiting       C7 loc_336E4 -> SEG1:0x4638 (image 0x14278) ->
 *                     SEG0 0x5841/0x57FD (polling), keys Enter/ESC/'0'
 *                     (0x0D/0x1B/0x30) or a mouse button (0x4D49/0x4D80).
 *
 * File without SDL and without platform dependencies: data and logic only,
 * so that behavior is tested natively (port/uw2_dlgtest.c).
 */
#ifndef UW2_DIALOG_H
#define UW2_DIALOG_H

#include <stdint.h>

/* ---------------------------------------------------------------- constants */

/* C0 and C5 reject n >= 4 (loc_321F4: cmp al,4 / jae; loc_322F5 likewise). */
#define UW2_DLG_PANEL_COUNT      4u

/* Panel record size: loc_321F4: mov al,0x18 / mul n / add ax,0xBC18. */
#define UW2_DLG_PANEL_REC_SIZE   24u
#define UW2_DLG_PANEL_DS_BASE    0xBC18u

/* More than two panels cannot be opened: loc_321F4: cmp byte [0xBC7B],2 / jae. */
#define UW2_DLG_PANEL_STACK      2u
#define UW2_DLG_SLOT_EMPTY       0xFFu
#define UW2_DLG_NO_PANEL         0x0000u

/* MES record buffer: DS:0x620, followed by the variable DS:0x738 -> capacity 0x118 B
   (the same in the expander's local buffer f_32DA5: sub sp,0x118). */
#define UW2_DLG_TEXT_CAPACITY    0x118u

/* Line pointers DS:0xBC80..0xBC8F = 8 words (after that DS:0xBC90/0xBC92 are
   VM loop counters, which the dispatcher zeroes at each step). */
#define UW2_DLG_MENU_LINES       8u
#define UW2_DLG_MAX_TEXT_LINES   48u

/* loc_0464D: the pagination check adds 0x10 - the glyph height. */
#define UW2_DLG_GLYPH_HEIGHT     16u

/* DS:0x87F6 in the image (file 0x44366) = 0x0012; all restores after
   temporary 0x10 also set 0x12. */
#define UW2_DLG_LINE_STEP        18u

/* Key codes are what kbd_dispatch_scancode returns (port/uw2_kbd.h).
   f_057FD checks exactly these three (0x5809..0x582B). */
#define UW2_DLG_KEY_ENTER        0x0Du
#define UW2_DLG_KEY_ESC          0x1Bu
#define UW2_DLG_KEY_ZERO         0x30u
#define UW2_DLG_KEY_NONE         0xFFu

/* ---------------------------------------------------------------- structures */

/* Rectangle in original coordinates (see the file header). */
typedef struct {
    uint16_t x;
    uint16_t y;
    uint16_t w;
    uint16_t h;
} uw2_dlg_rect;

/* Panel record, 24 B = 12 words (DS:0xBC18 + 24*n). Offsets are as in the original.
 *   +0x00..+0x07  group 1: PANEL RECTANGLE ON SCREEN (x, y, w, h):
 *                 x,w - 8-pixel columns, y,h - scanlines.
 *                 Goes to SEG0 0x4E98 (save the screen under the panel) and SEG0
 *                 0x707B (draw the frame) from loc_321A1: ax=[0], dx=[2],
 *                 bx=[4], onto the stack [6]. Proven in session 7: f_0707B draws the
 *                 frame exactly along this rectangle, and 0x4E98 advances
 *                 the offset in the save buffer by h*w*4 - the byte size of the
 *                 four-plane snapshot of the same rectangle
 *                 (notes/findings/dialog-layer.md §9).
 *   +0x08..+0x0F  group 2: (x,y) of the KAO portrait, which opcodes CC/CD print
 *                 (f_323EA -> SEG0 0x79FE, ax=[8], dx=[0xA]); the w,h fields are
 *                 not read in the analyzed paths [G].
 *   +0x10..+0x17  text field: x=[0x10], y=[0x12], w=[0x14], h=[0x16].
 *                 Proven twice: (1) loc_3215B puts them into SEG0 0x00906 in the
 *                 order (x,y,w,h,color=7); (2) loc_0012E is a clipping check
 *                 exactly x<=0x4F, x+w<=0x50, y<=0x18F, y+h<=0x190.
 *                 Position 3 is the "event frame": its field is real
 *                 (14,24,24,144), but loc_321F4 compares DS:0xBC78 with 0xBC60
 *                 and does not erase its text, while loc_321A1 does not call 0x32178 and does not
 *                 reset the bounds. Group 2 is zero for it - the portrait
 *                 (formatted value strings CC/CD/D9) is not printed. */
typedef struct {
    uw2_dlg_rect src;   /* +0x00 */
    uw2_dlg_rect value; /* +0x08 */
    uw2_dlg_rect box;   /* +0x10 */
} uw2_dlg_panel;

/* Text field: what loc_0464D calls DS:0x880A/0x880C (+ step and height). */
typedef struct {
    uint16_t top;       /* DS:0x880A: the scanline where the text starts */
    uint16_t bottom;    /* DS:0x880C: bound (exclusive), usually top + h */
    uint16_t step;      /* DS:0x87F6: line step */
    uint16_t glyph;     /* glyph height 0x10 from the loc_0464D check */
    uint16_t enabled;   /* DS:0x880E: 1 - pagination with key wait (C8) */
} uw2_dlg_area;

/* Text split into lines: buffer DS:0x620 and pointers DS:0xBC80. */
typedef struct {
    char     buf[UW2_DLG_TEXT_CAPACITY];             /* DS:0x620 */
    uint16_t ofs[UW2_DLG_MAX_TEXT_LINES];            /* DS:0xBC80+2k: offset in buf */
    uint16_t count;                                  /* al from f_32EC9 (1 = no lines without '\n') */
    uint16_t truncated;                              /* 1 - there are more lines than slots in ofs[] */
} uw2_dlg_text;

/* Paging state (loc_0464D ported as is). */
typedef struct {
    uint16_t line;        /* index of the next line to print */
    uint16_t page;        /* page number, starting at 1 */
    uint16_t page_first;  /* first line of the current page */
    uint16_t y;           /* DS:0x87F4 at print time */
    uint16_t finished;    /* 1 - lines are exhausted */
} uw2_dlg_pager;

/* Key wait (f_14278 + f_057FD). */
typedef struct {
    uint16_t active;      /* 1 - inside f_14278 */
    uint16_t frames;      /* iteration count: the indicator is drawn every other iteration */
    uint16_t ignored;     /* how many keypresses were swallowed (not Enter/ESC/'0') */
    uint16_t result;      /* return code of the last uw2_dlg_wait_* */
    uint16_t page_break;  /* 1 - waiting was started by pagination (loc_0464D) */
} uw2_dlg_wait;

/* Full dialog state = the set of original variables. */
typedef struct {
    uw2_dlg_panel panel[UW2_DLG_PANEL_COUNT];
    uint16_t      cur;                        /* DS:0xBC78 */
    uint8_t       count;                      /* DS:0xBC7B */
    uint8_t       stack[UW2_DLG_PANEL_STACK]; /* DS:0xBC7C, DS:0xBC7D */
    uint8_t       opcode;                     /* DS:0xBC7E (for tracing) */

    uw2_dlg_area  area;      /* DS:0x880A/0x880C/0x87F6/0x880E */
    uint16_t      left;      /* DS:0x87F8: left text bound */
    uint16_t      right;     /* DS:0x87FA: right bound (loc_32178: x + w - 2) */
    uint16_t      color;     /* DS:0x87FF: current color 0..7 */
    uint16_t      at_line_start; /* 1 - cursor at line start (f_14278: y vs y+0x18) */

    uw2_dlg_text  text;      /* DS:0x620 + DS:0xBC80 */
    uw2_dlg_pager pager;
    uw2_dlg_wait  wait;
} uw2_dlg_state;

/* Action results (in the original some paths simply do nothing). */
typedef enum {
    UW2_DLG_NONE     = 0,  /* nothing happened */
    UW2_DLG_OPENED   = 1,  /* panel opened (C0: position added to the stack) */
    UW2_DLG_SWITCHED = 2,  /* panel was already open: text erased, bounds reset */
    UW2_DLG_CLOSED   = 3,  /* last panel closed (C3) */
    UW2_DLG_REJECTED = 4   /* rejected: n >= 4 or 2 panels already open */
} uw2_dlg_action;

/* Result of one keypress in wait mode (f_057FD: 0 = exit without a key,
 * 1 = Enter/ESC/'0' or a mouse button). */
typedef enum {
    UW2_DLG_WAIT_NONE    = 0, /* not in wait state */
    UW2_DLG_WAIT_IGNORED = 1, /* key swallowed, keep waiting */
    UW2_DLG_WAIT_DISMISS = 2, /* waiting finished */
    UW2_DLG_WAIT_ABORT   = 3  /* driver reported 0 (int 66h AX=F100) - exit without a key */
} uw2_dlg_wait_result;

/* ---------------------------------------------------------------- functions */

/* Initial state - exactly what is in the image:
 *   panel records 0..3 from file 0x47788 (DS:0xBC18), cur = 0, count = 0,
 *   stack = {0xFF,0xFF}, area = {top 0, bottom 400(0x190), step 18, glyph 16,
 *   enabled 0}, left = 0, right = 0x4F, color = 7, text empty. */
void uw2_dlg_state_init(uw2_dlg_state *st);

/* Index of the current panel (0..3) or 0xFFFF if DS:0xBC78 = 0. */
uint16_t uw2_dlg_cur_index(const uw2_dlg_state *st);

/* DS offset of panel record n: 0xBC18 + 24*n (as in loc_321F4). */
uint16_t uw2_dlg_panel_addr(uint8_t n);

/* Text field from the panel record (loc_32320: top = box.y, bottom = box.y + box.h;
 * loc_32178 sets left = box.x, right = box.x + box.w - 2). */
uw2_dlg_area uw2_dlg_area_from_box(const uw2_dlg_rect *box);

/* How many lines fit on a page (loc_0464D, closed form):
 *   lines are printed at y = top + k*step, and before line k+1 it checks
 *   (y + step + glyph) <= bottom. Hence L = (bottom - top - glyph) / step + 1. */
uint16_t uw2_dlg_lines_per_page(const uw2_dlg_area *a);

/* How many more lines fit, starting at y (same condition, without division). */
uint16_t uw2_dlg_lines_left(const uw2_dlg_area *a, uint16_t y);

/* ---- panels ---------------------------------------------------------- */

/* C0 <n> (loc_321F4): erase the text of the current panel (if it is not 0 and not
 * the event frame), make n current; if n is already on the stack - only erase
 * the text and reset the bounds, otherwise if count < 2 push it onto the stack and draw. */
uw2_dlg_action uw2_dlg_panel_open(uw2_dlg_state *st, uint8_t n);

/* C3 (loc_32250): pop the last panel and make the remaining one (or 0) current. */
uw2_dlg_action uw2_dlg_panel_close(uw2_dlg_state *st);

/* C4 (loc_322AD -> loc_322E7): close while count != 0; cur = 0.
 * Returns the number of closed panels. */
uint16_t uw2_dlg_panel_close_all(uw2_dlg_state *st);

/* C5 <n> (loc_322F5): make n current only if it is open
 * (compare with DS:0xBC7C/DS:0xBC7D); the text is erased. */
uw2_dlg_action uw2_dlg_panel_select(uw2_dlg_state *st, uint8_t n);

/* "Erase panel text" = redraw its background (loc_3215B: fill the field
 * with color 7 in SEG0 0x00906). In the port there is no data - reset the cursor and
 * remember that the field is clean. */
void uw2_dlg_panel_clear_text(uw2_dlg_state *st);

/* ---- text and pagination ----------------------------------------------- */

/* Put a string into buffer DS:0x620 (as f_32DA5 does after substitutions).
 * Returns the length; the excess is discarded (in the original the buffer is 0x118 B and
 * overflow is not checked). */
uint16_t uw2_dlg_text_load(uw2_dlg_text *tx, const char *src);

/* f_32EC9: split the buffer at '\n' (0x0A), replacing it with 0; line pointers
 * are put into ofs[]. Returns the line count (>=1). In the original the array
 * DS:0xBC80 is not checked for overflow - here extra lines
 * are discarded and truncated is raised. */
uint16_t uw2_dlg_text_split(uw2_dlg_text *tx);

/* How many lines C9 will see: min(count, 8) - that many pointers fit in
 * DS:0xBC80..DS:0xBC8F before the VM loop counters. That is exactly the number loc_32351
 * passes to SEG1:0x41F1 as the menu item count. */
uint16_t uw2_dlg_menu_lines(const uw2_dlg_text *tx);

/* Line k (0..count-1) - a pointer into buf. */
const char *uw2_dlg_text_line(const uw2_dlg_text *tx, uint16_t k);

/* C8 prologue (loc_32320): DS:0x880E = 1, text field from the current panel.
 * 0 - no panel (in the original it would read memory at DS:0x10 - garbage). */
uint16_t uw2_dlg_text_begin(uw2_dlg_state *st);

/* C8 epilogue: DS:0x880E = 0, DS:0x880A = 0, DS:0x880A = 0x190.
 * The second assignment is like that in the original (bytes 0x32347: A3 0A 88, then
 * C7 06 0A 88 90 01), although by meaning it is DS:0x880C (which is where 0x190
 * lies in the image too). The bug is harmless: with 880E = 0 the upper bound is not read.
 * Reproduce as is - see notes/findings/dialog-layer.md. */
void uw2_dlg_text_end(uw2_dlg_state *st);

/* Start paging from the first line: page = 1, y = top. */
void uw2_dlg_pager_begin(uw2_dlg_state *st);

/* How many lines fit on the current page (loc_0464D check:
 * y + step + glyph <= bottom, otherwise pagination). */
uint16_t uw2_dlg_pager_fill(const uw2_dlg_state *st);

/* Line k of the current page is printed at y = area.top + k*step (DS:0x87F4
 * in the original is maintained by the print loop itself). */
uint16_t uw2_dlg_pager_line_y(const uw2_dlg_state *st, uint16_t k);

/* uw2_dialog_page_lines: indices of the current page's lines in out_line[0..cap-1].
 * Returns the line count (0 - no text). */
uint16_t uw2_dialog_page_lines(const uw2_dlg_state *st, uint16_t *out_line, uint16_t cap);

/* uw2_dialog_advance: advance to the next page.
 * 1 - page flipped and key waiting enabled (in the original f_14278 was called here:
 *     the "more" indicator and waiting), 0 - text exhausted.
 * After returning 1, poll keys through uw2_dlg_wait_* until
 * UW2_DLG_WAIT_DISMISS arrives; only then is the new page drawn. */
uint16_t uw2_dialog_advance(uw2_dlg_state *st);

/* Total pages for the current text (for tests and debugging). */
uint16_t uw2_dialog_page_count(const uw2_dlg_state *st);

/* Pointer DS:0xBC80+2*k, i.e. 0x620 + ofs[k] (that is exactly how f_32EC9 stores it).
 * For k >= UW2_DLG_MENU_LINES there is no room in the original (VM counters are there) -
 * returns 0. */
uint16_t uw2_dlg_line_pointer(const uw2_dlg_text *tx, uint16_t k);

/* ---- key waiting (C7 / f_14278) --------------------------------- */

/* Start waiting (f_14278). At this moment the original discards accumulated
 * input (0x1306F: while 0x1303E != 0, clear the keyboard 0x3FEE) - a key
 * pressed before the indicator does not end the wait; the platform input queue
 * must be cleared the same way. The "more" indicator is drawn in the center of the field. */
void uw2_dlg_wait_begin(uw2_dlg_state *st);

/* Where the original draws the blinking indicator (0x14278: di = left + (right-left)/2,
 * clamp di <= 0x4E; si = y (or y + 0x18 if the line is not fully printed),
 * clamp si <= 0x180; size 0x10). */
uw2_dlg_rect uw2_dlg_wait_cursor(const uw2_dlg_state *st);

/* One keypress in kbd_dispatch_scancode encoding.
 * Enter/ESC/'0' end waiting, other keys are swallowed
 * (f_057FD reads the key and clears the buffer: 0x4087 -> 0x4005 + 0x3FEE). */
uw2_dlg_wait_result uw2_dlg_wait_key(uw2_dlg_state *st, uint8_t game_key);

/* Mouse button (f_14278 -> 0x4E52 -> 0x4D49 left / 0x4D80 right):
 * pressing ends waiting just like Enter. */
uw2_dlg_wait_result uw2_dlg_wait_mouse(uw2_dlg_state *st, int button_down);

/* Driver message (int 66h AX=F100, SEG0 0x1685): 0 - exit waiting
 * without a key (that is exactly how loop 0x580F behaves). */
uw2_dlg_wait_result uw2_dlg_wait_driver(uw2_dlg_state *st, int driver_alive);

/* 1 - the key is one of the "swallowed" ones (everything except 0x0D/0x1B/0x30). */
int uw2_dlg_wait_key_ignored(uint8_t game_key);

#endif /* UW2_DIALOG_H */

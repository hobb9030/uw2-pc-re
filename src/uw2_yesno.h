/* uw2_yesno.h - YES/NO frame (GRAPH.DAT entry 0): logic WITHOUT SDL.
 *
 * Where everything comes from (notes/findings/new-game.md, §3; JohanLi research
 * `game-details/ports.md` §"A yes/no question" + our disassemblers):
 *
 *   image      GRAPH.DAT entry 0, 144x56 (`imgdump.exe uw2_orig\GRAPH.DAT --list`)
 *   call       `FC4:0x4529` = image `0x19769`; in our build — `0x14169` (wrapper that sets
 *              picker style 2 and YES selection) + `lcall 0:0x721A` for the question frame
 *   buttons    YES: x+16..x+64, NO: x+80..x+128, y+22..y+42  (`0x18F10–0x18F37`)
 *   YES is selected by default (`DS:0xA568` = 0, `0x1978E`)
 *   keys       left/right (and `4`/`6`) change the selection; Enter answers with the selection;
 *              Esc, `0` and the RIGHT mouse button answer NO (`0x186BA–0x186C8`)
 *   mouse      selection follows the pointer only while LMB is HELD and only over
 *              the buttons (`0x18800`, `0x1924A–0x1927F`); releasing over a button
 *              answers with it, releasing elsewhere — nothing (`DS:0xA55A` = 0)
 *   dragging   hold LMB in the TOP 16 rows of the window (strip x..x+144,
 *              y..y+16) — the window is dragged: a 144x56 outline is drawn in color 7 by XOR
 *              at "pointer minus offset", clamped to (496, 344),
 *              x rounded down to a column (8 px); on release the outline
 *              is erased and the window is drawn at the new position (`0x18F7B`, `0x19015`)
 *   cursor     the selected button is filled with color 7 by XOR (mode 0x107) —
 *              in indices this is `idx ^ 7` on the button's 48x20 rectangle
 *
 * The game does NOT remember the window position between openings (picker records are filled
 * anew, `0x1978B`), so here it is also set on open.
 */
#ifndef UW2_YESNO_H_INCLUDED
#define UW2_YESNO_H_INCLUDED

#include <stdint.h>

/* Image size (GRAPH.DAT entry 0) and drag strip. */
#define UW2_YESNO_W 144
#define UW2_YESNO_H 56
#define UW2_YESNO_STRIP_H 16

/* Button bounds within the image (from the code). */
#define UW2_YESNO_YES_X0 16
#define UW2_YESNO_YES_X1 64
#define UW2_YESNO_NO_X0 80
#define UW2_YESNO_NO_X1 128
#define UW2_YESNO_BTN_Y0 22
#define UW2_YESNO_BTN_Y1 42

/* Window movement limits: (496, 344) = 640-144, 400-56. */
#define UW2_YESNO_MAX_X 496
#define UW2_YESNO_MAX_Y 344

/* Keys the question understands. */
typedef enum {
    UW2_YESNO_KEY_NONE = 0,
    UW2_YESNO_KEY_LEFT,
    UW2_YESNO_KEY_RIGHT,
    UW2_YESNO_KEY_ENTER,
    UW2_YESNO_KEY_ESCAPE,
    UW2_YESNO_KEY_NO_KEY           /* key "0": like Esc */
} uw2_yesno_key;

/* What is under the screen point (px, py). */
enum {
    UW2_YESNO_HIT_NONE = -1,
    UW2_YESNO_HIT_YES = 0,
    UW2_YESNO_HIT_NO = 1,
    UW2_YESNO_HIT_STRIP = 2        /* top 16 rows: drag the window */
};

typedef struct {
    int x;              /* top-left corner of the window (x aligned to 8 px) */
    int y;
    int choice;         /* 0 = YES, 1 = NO */
    int dragging;       /* LMB held in the drag strip */
    int drag_x;         /* where it is dragged: outline position */
    int drag_y;
    int drag_off_x;     /* pointer offset within the window at grab */
    int drag_off_y;
    int outline;        /* outline is drawn (at drag_x, drag_y) */
    int hold_hit;       /* what LMB was over at press time: 0/1/-1 */
} uw2_yesno;

/* Open the question at point (x, y). YES is selected by default; x — column. */
void uw2_yesno_init(uw2_yesno *m, int x, int y);

/* Position "under the question text": x = (left + right - 10) * 4 (as in `0x197A1`),
 * y — cursor row; the result is clamped to (496, 344), x — column. */
void uw2_yesno_place_default(uw2_yesno *m, int left, int right, int y);

/* What is under the screen point. */
int uw2_yesno_hit(const uw2_yesno *m, int px, int py);

/* Key: LEFT/RIGHT change the selection, ENTER answers with the selection, ESC/NO_KEY — NO.
 * Returns -1 (continue) or the answer: 0 = NO, 1 = YES. */
int uw2_yesno_keypress(uw2_yesno *m, uw2_yesno_key key);

/* LMB press: over a button — remember it; in the strip — start dragging. */
void uw2_yesno_press(uw2_yesno *m, int px, int py);

/* Pointer movement with LMB held: drags the window (outline), returns 1 if the
 * outline moved, 0 — if not. */
int uw2_yesno_move(uw2_yesno *m, int px, int py);

/* LMB release: if dragging — the window settles at the new position and there is NO
 * answer (return -1); if released over a button — its answer (0/1); otherwise -1. */
int uw2_yesno_release(uw2_yesno *m, int px, int py);

/* Draw the window on the index canvas (4 bits per pixel are not required: the color
 * of the button and outline is 7, XOR is written as idx ^ 7). Returns 1 on success. */
int uw2_yesno_draw(uint8_t *canvas, int cw, int ch, const uint8_t *art, int aw,
                   int ah, const uw2_yesno *m);

#endif /* UW2_YESNO_H_INCLUDED */

/* uw2_scrap.h - "Scrap" (Fleet tab, item 3; handler `0x20E28` →
 * list `0x1E5F6` + `0x1F512`): what can be selected, the question, and what
 * "scrap it" does. Logic WITHOUT SDL.
 *
 * Where everything comes from (notes/findings/port-screen.md §21; addresses are
 * IMAGE offsets, file = image + 0x5600, research by JohanLi `game-details/fleet-info.md`
 * §"Rearrange, Scrap, Cargo Info, Log of Goods"):
 *
 *   0x1F512  "Scrap" body (research `0x24B12`):
 *     1F51A  lcall 0xFC4:0x2E8A (`0x12ACA`)   ; number of occupied slots + `[0x73A]`
 *     1F51F  dec ax / jne                     ; ★ exactly ONE ship -> refusal:
 *     1F522  call 0x1F3D6                     ;   window (128,160) 288×128, style 1
 *     1F526  ax = 0xD9 (217); lcall 0x2DFF:0x5D46  ; "We only have one ship."
 *     1F530  lcall 0xFC4:0x4638               ;   wait for a message
 *     1F535  lcall 0:0x7690                   ;   close the window
 *     1F54F  call 0x1F3ED                     ; selection -> `[0xC20C]`, `[0xA560]`
 *     1F55A  lcall 0xFC4:0x43B1               ; selection (`0x14031`), 0xFF — cancel
 *     1F53C  al = slot from `[0x73A]`; call 0x1F4A1   ; ask and scrap
 *     1F54C  call 0x1E5F6                     ; redraw the ship list
 *     1F566  (cancel) cleanup: the slot whose `provisions+0x1B == 0xFF`
 *            (ship without a captain) is freed — `slot[8] = 0`
 *   0x1F3D6  question window: `0x756C(16, 36, 160, style 1, 128)`, text
 *            `[0x87F8] = col+2`, `[0x87FA] = col+w-3`, cursor `0x44CE(col+2, y+16)`
 *   0x1F3ED  rectangle table `DS:0xC20C` (words x1, x2, y1, y2):
 *              row g (counting OCCUPIED slots): x 120..424,
 *                  y `(g+3)*24` .. `g*24 + 0x58`  (72+24g .. 88+24g)
 *              ships WITH THE CAPTAIN DISMISSED (`provisions+0x1B & 0x80`) are skipped
 *              last entry — "cancel": x 104..448,
 *                  y 32 .. `0x18 * [0xA560] + 0x50` (80 + 24×selectable)
 *   0x1F4A1  per-ship question: if `provisions+0x1B == [0x1439]` (protagonist) —
 *            message 233 (flagship), otherwise 234 "Is it OK to get rid of %s?"
 *            (`push` instance record = ship name) + YES/NO `0xFC4:0x4529`
 *   0x1F484  "scrap": `0x5B3F(ship)` + `slot[8] = 0x10` — the row stays in the
 *            list and shows "Scrapped" (it is also drawn by `0x1E5F6`)
 *   0x5B3F   what gets erased: instance (`0x5624+0x18*[slot+7]`: `+0x11 = 0xFF`,
 *            `+0x12 = +0x13 = 0`, words `+0x14` and `+0x16` = 0), slot
 *            (`0x59AC`: word 0 = 0, bytes 2..6 = 0xFF, `+8 = 0`), provisions
 *            (`0x598C`: words 0/2/4/6/0x0A = 0, goods `+0x16..+0x1A = 0xFF`,
 *            quantities `+0x0C..+0x15 = 0`, `+8 = 0x19`, `+0x1B = 0xFF`,
 *            `+0x1C = +0x1D = 0`), and the sailor-captain (`provisions+0x1B`, if he is
 *            not the protagonist) gets duty 6 (`0x5952` → `[+0x26] = 6`)
 *
 * MESSAGE.DAT messages: 217 "We only have one ship."; 233 "You can't get rid
 * of your flagship. Transfer your Commodore to another ship."; 234 "Is it OK to
 * get rid of %s?".
 */
#ifndef UW2_SCRAP_H_INCLUDED
#define UW2_SCRAP_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_save.h"

/* --- question window (`0x1F3D6`) ------------------------------------------ */
#define UW2_SC_WIN_COL     16u      /* ax = 0x10 -> x 128 */
#define UW2_SC_WIN_Y       160u     /* dx = 0xA0 */
#define UW2_SC_WIN_W       36u      /* bx = 0x24 columns = 288 px */
#define UW2_SC_WIN_H       128u     /* push 0x80 */
#define UW2_SC_WIN_STYLE   1u       /* push 1 */
#define UW2_SC_TEXT_DX     2u       /* `[0x87F8] = col + 2` (in `0x749C`) */
#define UW2_SC_TEXT_RDX    3u       /* `[0x87FA] = col + w - 3` */
#define UW2_SC_TEXT_DY     16u      /* `0x44CE(col+2, y + 0x10)` */
#define UW2_SC_LINE_STEP   24u      /* `0x141C1`: YES/NO at y + 0x18 */

/* --- messages ------------------------------------------------------------ */
#define UW2_SC_E_ONE_SHIP  217u     /* "We only have one ship."                  */
#define UW2_SC_E_FLAGSHIP  233u     /* "You can't get rid of your flagship..."   */
#define UW2_SC_E_CONFIRM   234u     /* "Is it OK to get rid of %s?"              */

/* --- selection rectangles (`0x1F3ED`, `DS:0xC20C`) ----------------------- */
#define UW2_SC_ROW_H       24u      /* ship list row step (`0x1E623`)    */
#define UW2_SC_HIT_X1      0x78     /* 120 — left edge of the row */
#define UW2_SC_HIT_X2      0x1A8    /* 424 — right */
#define UW2_SC_HIT_Y0_ADD  3        /* y1 = (g + 3) * 24 */
#define UW2_SC_HIT_Y1_ADD  0x58     /* y2 = g * 24 + 88 */
#define UW2_SC_CANCEL_X1   0x68     /* 104 */
#define UW2_SC_CANCEL_X2   0x1C0    /* 448 */
#define UW2_SC_CANCEL_Y1   0x20     /* 32 */
#define UW2_SC_CANCEL_Y2_ADD 0x50   /* y2 = 24 * selectable + 80 */

/* --- what "scrap" does (`0x5B3F`) ---------------------------------------- */
#define UW2_SC_EMPTY       0xFFu    /* empty/dismissed: captain, goods, model   */
#define UW2_SC_DUTY_OFF    6u       /* `[sailor+0x26] = 6` — captain dismissed      */
#define UW2_SC_PROV_LOOK   0x19u    /* `provisions+8 = 0x19` after cleanup       */
#define UW2_SC_SLOT_ON     0x10u    /* `slot[8] = 0x10` (`0x1F484`)            */

/* --- offsets in slot records --------------------------------------------- */
#define UW2_SC_PROV_CAPTAIN 0x1Bu   /* sailor-captain number (0xFF — none)     */
#define UW2_SC_PROV_TRAIL0  0x1Cu   /* `+0x1C`, `+0x1D` — zeroed          */
#define UW2_SC_INST_TYPE    0x11u   /* model type in the instance record          */
#define UW2_SC_INST_ZERO    0x12u   /* `+0x12`, `+0x13` — zeroed           */
#define UW2_SC_INST_W14     0x14u   /* word `+0x14` = 0                       */
#define UW2_SC_INST_W16     0x16u   /* word `+0x16` = 0                       */

/* --- result of `0x1F4A1` ("what to ask the player") ------------------------ */
typedef enum {
    UW2_SC_ASK_OK = 0,          /* 234 + YES/NO: can be scrapped              */
    UW2_SC_ASK_FLAGSHIP,        /* 233: flagship, refusal without a question          */
    UW2_SC_ASK_BAD              /* slot/ship out of bounds                  */
} uw2_sc_ask;

/* Selection table (`0x1F3ED`): what to show and which rectangles. */
typedef struct {
    unsigned rows;              /* occupied slots in the list (`0x12ACA`)      */
    unsigned row_slot[UW2_SAVE_FLEET_SHIPS_N];   /* `[0x73A]` — row slots */
    unsigned picks;             /* `[0xA560]` — how many ships can be selected    */
    unsigned pick_slot[UW2_SAVE_FLEET_SHIPS_N];  /* slots of the selectable ships         */
    unsigned pick_row[UW2_SAVE_FLEET_SHIPS_N];   /* their rows in the list       */
    unsigned rects;             /* picks + 1 (the last is "cancel")         */
    int      rect[UW2_SAVE_FLEET_SHIPS_N + 1][4]; /* x1, x2, y1, y2          */
} uw2_sc_pick;

/* Occupied slots of the hero's fleet (`0x12ACA`): returns their count (0..10). */
unsigned uw2_sc_ships(const uw2_save *s, unsigned slot, unsigned hero,
                      unsigned out_slots[UW2_SAVE_FLEET_SHIPS_N]);

/* Selection table (`0x1F3ED`): row rectangles and "cancel". */
int uw2_sc_pick_build(const uw2_save *s, unsigned slot, unsigned hero,
                      uw2_sc_pick *out);

/* What is under point (x, y): index in `rect` (0..rects-1), -1 — miss.
 * Order — as in the table: rows first, then "cancel". */
int uw2_sc_hit(const uw2_sc_pick *p, int x, int y);

/* 1 if the ship has already been scrapped (`provisions+0x1B & 0x80`), otherwise 0. */
int uw2_sc_is_scrapped(const uw2_save *s, unsigned slot, unsigned ship);

/* What `0x1F4A1` asks about ship `ship`: 233 (flagship) or 234 with the name. */
uw2_sc_ask uw2_sc_ask_of(const uw2_save *s, unsigned slot, unsigned ship,
                      unsigned hero);

/* `0x1F484` = `0x5B3F(ship)` + `slot[8] = 0x10`. The flagship is NOT scrapped
 * (checked by `uw2_sc_ask`), returns 1 on success. */
int uw2_sc_scrap(uw2_save *s, unsigned slot, unsigned ship, unsigned hero);

/* Cleanup on exit (`0x1F566`): free slots whose captain has been dismissed
 * (`provisions+0x1B == 0xFF`). Returns the number of freed slots. */
unsigned uw2_sc_cleanup(uw2_save *s, unsigned slot, unsigned hero);

#endif /* UW2_SCRAP_H_INCLUDED */

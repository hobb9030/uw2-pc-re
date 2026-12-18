/* uw2_menu.h - UW2 port start menu: logic without SDL and without images.
 *
 * What is here: menu state (items, cursor), "click" handling, action
 * selection. What is NOT here: rendering (main.c does it with the game font
 * DS:0x865A and the GRAPH2.DAT/GRAPH.DAT frame) and sound.
 *
 * Items come from game data, not invented:
 *   MENU.DAT record 56: "Load Game  New Game  Quit Game  Save Game"
 *     & work\port\textdump.exe uw2_orig\MENU.DAT --width 2 --kind menu --export 56
 *   MENU.DAT record 60: "Event Graphics  BGM  Layout  Mouse Speed  Scroll
 *   Range  Sail Speed" — **the game never loads it** (list of unused
 *   records: 18, 19, 21, 30, 37, 38, 49, 59, 60 — JohanLi, leftovers.md;
 *   our data does not contradict this: there are no loads of record 60 in the image). Therefore
 *   the "Settings" submenu was removed from the port: the game has no such items.
 *
 * How many items and where they stand — from the MAIN.EXE code (notes/findings/
 * start-menu.md §5): the menu procedure `0x16B70` loads record 56
 * (`mov ax,0x38`, file `0x1C181`), draws the frame `lcall 0:0x721A` with
 * `ax=0x21, dx=0x30, bx=0x0D`, then shows the **menu of 3 items**:
 * `bl=3` + `call 0x13F86` (file `0x1C1AF`), the dispatcher is the far table
 * `DS:0xA792` (`[bx-0x586e]` = `[bx+0xA792]` — signed extension of disp).
 *
 * Item order — as in record 56 (this is game data; the previous port order
 * was invented). Why 3 and not 4: `bl=3` in the code, so "Save Game" is not
 * shown in the game start menu — the port can enable it with a flag
 * (uw2_menu_init_all), see notes/findings/start-menu.md §5.
 */
#ifndef UW2_MENU_H
#define UW2_MENU_H

#include <stdint.h>

/* MENU.DAT bank record numbers. */
#define UW2_MENU_RECORD_MAIN 56        /* start menu items (the game loads them) */
#define UW2_MENU_RECORD_SETTINGS 60    /* settings: the game NEVER loads them */

/* Point where the game starts drawing the menu: `ax=0x21` (x), `dx=0x30` (y).
 * UNITS — same as dialog panels: x and w in 8-pixel columns, y and h —
 * scanlines. That is, the menu frame on screen = 264..368 in x, 48..176 in y. */
#define UW2_MENU_ANCHOR_X 0x21
#define UW2_MENU_ANCHOR_Y 0x30

/* Menu geometry — entirely FROM THE CODE (MAIN.EXE):
 *   0x16B70  `mov ax,0x38` (record 56), `ax=0x21, dx=0x30, bx=0x0D`;
 *            `al=0x20; push ax` — THIRD argument of the show = line step;
 *            `lcall 0:0x721A` — frame (this is f_0707B, tiles of DATA1.LZW record 14);
 *            `bl=3; call 0x13F86` — output of 3 items;
 *   0x13706  left = x*8, right = (x + maxlen + 4)*8, top = y,
 *            bottom = count*step + y + 0x20 (this is the rectangle of the screen SNAPSHOT
 *            under the menu — 16 lines larger than the frame, which ends at y+h);
 *            items: y = y+0x10, step = 0x20;
 *   0x721A  frame: arguments x=0x21, y=0x30, w=0x0D, h=0x70 (on the stack);
 *            after the frame [0x87F8] = x+2 (left text boundary), [0x87FA] = x+w-3.
 * Hence: frame (0x21, 0x30, 0x0D, 0x70) = pixels (264, 48, 104, 112),
 * items at y = 0x40, 0x60, 0x80, text from x = (0x21+2)*8 = 280 px. */
#define UW2_MENU_BOX_W8 0x0D           /* frame width in 8-pixel columns */
#define UW2_MENU_BOX_H 0x70            /* frame height in lines: 3*0x20 + 0x20 */
#define UW2_MENU_TEXT_DX8 2            /* text: x + 2 columns ([0x87F8]) */
#define UW2_MENU_ITEM_Y0 (UW2_MENU_ANCHOR_Y + 0x10)   /* first item: 0x40 */
#define UW2_MENU_ITEM_STEP 0x20        /* line step ([0xA566] = 3rd argument) */
#define UW2_MENU_ITEM_H 0x10           /* height of the selected item highlight */

/* How many items the game shows (`bl=3`) and how many are in record 56. */
#define UW2_MENU_ITEMS_GAME 3
#define UW2_MENU_ITEMS_RECORD 4

/* What item selection does (the caller decides: show a stub, exit, etc.). */
typedef enum {
    UW2_MENU_ACT_NONE = 0,
    UW2_MENU_ACT_LOAD_GAME,    /* stub for now: the port does not have the game logic yet */
    UW2_MENU_ACT_NEW_GAME,     /* stub for now */
    UW2_MENU_ACT_QUIT,         /* exit the port */
    UW2_MENU_ACT_SAVE_GAME     /* only in the "all 4 items" variant (stub) */
} uw2_menu_action;

/* Logical keys. */
typedef enum {
    UW2_MENU_KEY_NONE = 0,
    UW2_MENU_KEY_UP,
    UW2_MENU_KEY_DOWN,
    UW2_MENU_KEY_ENTER,
    UW2_MENU_KEY_ESCAPE
} uw2_menu_key;

#define UW2_MENU_MAX_ITEMS 8

typedef struct {
    const char *label;          /* item (line of MENU.DAT bank record 56) */
    uw2_menu_action action;
} uw2_menu_item;

typedef struct {
    uw2_menu_item items[UW2_MENU_MAX_ITEMS];
    int count;
    int cursor;
} uw2_menu;

/* Menu as in the game: the first UW2_MENU_ITEMS_GAME items of record 56. */
void uw2_menu_init(uw2_menu *m);

/* Menu with all items of record 56 (UW2_MENU_ITEMS_RECORD), including Save Game. */
void uw2_menu_init_all(uw2_menu *m);

/* Key -> state change. Returns the action if a selection was made. */
uw2_menu_action uw2_menu_key_press(uw2_menu *m, uw2_menu_key key);

/* Lines to render: how many and which cursor. */
int uw2_menu_rows(const uw2_menu *m, const char **labels, int max);
int uw2_menu_cursor(const uw2_menu *m);

/* Status caption for the bottom line (stubs are explained honestly). */
const char *uw2_menu_status(const uw2_menu *m);

#endif /* UW2_MENU_H */

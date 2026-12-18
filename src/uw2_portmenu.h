/* uw2_portmenu.h - four-tab menu of the port screen panel.
 *
 * Everything is taken from the code; the report with commands — `notes/findings/port-screen.md` §14.
 *
 * Tab hits (`DS:0xA984`, entries 8..11) call handlers
 * `1E5F:2775/2890/293C/2ABC` = image `0x20D65/0x20E80/0x20F2C/0x210AC`.
 * Each handler:
 *
 *   Fleet   0x20D65: `mov ax,0x1A` (entry 26 of MENU.DAT), `mov ax,0x30` (y=48),
 *                    `mov dx,7` (items), `call 0x20CAE`
 *   Crew    0x20E80: `mov ax,0x1B` (entry 27),           y = 0x88 (136), 6
 *   Info    0x20F2C: `mov ax,0x1C` (entry 28),           y = 0xC4 (196)
 *   Nav     0x210AC: `mov ah,[0x1189]; and ax,0x2000; cmp ax,1; sbb ax,ax;
 *                    and al,0xEF; add ax,0x2E` — entry **29** if flag
 *                    `0x2000` is clear, otherwise **46**;  y = 0xB0 (176)
 *
 * Menu display `0x20CAE(col, y, items, record)`:
 *
 *   20CC8  lcall 0xFC4:0x3A93   ; width = length of the LONGEST item
 *   20CCD  ax -= 0x4A ; neg     ; ★ column = 74 − width
 *   20CD2  dx = y
 *   20CD8  lcall 0xFC4:0x41F1   ; display
 *
 * and inside the display `0x13E31`:
 *
 *   13E64  ax = items + 1 ; imul 0x18   ; ★ frame height = (items + 1) × 24
 *   13E71  bx = width + 4               ; ★ frame width in columns
 *   13E7A  lcall 0:0x756C               ; frame with style 0 and shadow
 *   13E7F  [0x87F8] = col + 2           ; text bounds
 *   13E8C  [0x87FA] = col + width + 1
 *   13E91  [0xA566] = 0x18 (24)         ; ★ item step
 *   13EA9  call 0x13D9A                 ; wait for selection -> item number
 *
 * Items (MENU.DAT, `textdump`): 26 — Fleet Info/Ship Info/Rearrange/Scrap/
 * Cargo Info/Log of Goods/Transfer Cargo; 27 — Change Captain/Change Job Duty/
 * Transfer Crew/Assign Crew/Wages/Rations; 28 — Mate Info/Hero Info/Item/
 * Discovery/Journal/Chart/Port Map; 46 — Auto Sail->Sail/Port Call/Go Ashore/
 * View/Gossip/Battle/Options (8 items).
 */
#ifndef UW2_PORTMENU_H_INCLUDED
#define UW2_PORTMENU_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_dialog.h"
#include "uw2_font.h"
#include "uw2_panel.h"
#include "uw2_text.h"

#define UW2_PORTMENU_TABS        4u
#define UW2_PORTMENU_MAX_ITEMS   8u
#define UW2_PORTMENU_TEXT_MAX    28u

/* `MENU.DAT` entries for the tabs. */
#define UW2_PORTMENU_REC_FLEET   26u
#define UW2_PORTMENU_REC_CREW    27u
#define UW2_PORTMENU_REC_INFO    28u
#define UW2_PORTMENU_REC_NAV_ATSEA 29u   /* «Auto Sail» */
#define UW2_PORTMENU_REC_NAV_PORT  46u   /* «Sail» */

/* Geometry (`0x20CAE` + `0x13E31`). */
#define UW2_PORTMENU_ANCHOR_COL  74u     /* column = 74 − width */
#define UW2_PORTMENU_BOX_W_PAD   4u      /* frame width = width + 4 columns */
#define UW2_PORTMENU_ROW_STEP    24u     /* [0xA566] = 0x18 */
#define UW2_PORTMENU_BOX_H_EXTRA 24u     /* height = (items + 1) * 24 */
#define UW2_PORTMENU_TEXT_DX     2u      /* [0x87F8] = col + 2 */
#define UW2_PORTMENU_TEXT_DX_R   1u      /* [0x87FA] = col + width + 1 */
#define UW2_PORTMENU_FIRST_ROW   2u      /* first item at y = top + 2*24? */
/* Items go with a step of 24 from row y + 0x10 (as in list `0x13706`). */
#define UW2_PORTMENU_ITEM_Y0     0x10
#define UW2_PORTMENU_ITEM_H      16u

typedef enum {
    UW2_PORTMENU_FLEET = 0,
    UW2_PORTMENU_CREW = 1,
    UW2_PORTMENU_INFO = 2,
    UW2_PORTMENU_NAV = 3
} uw2_portmenu_tab;

typedef struct {
    uw2_portmenu_tab tab;
    unsigned         record;      /* MENU.DAT entry */
    unsigned         y;           /* scan row */
    unsigned         col;         /* column 74 − width */
    unsigned         width;       /* length of the longest item */
    unsigned         items;       /* how many items */
    unsigned         box_h;       /* (items + 1) * 24 */
    char             label[UW2_PORTMENU_TEXT_MAX];
} uw2_portmenu;

/* Tab menu entry; `nav_in_port` selects 46 ("Sail") vs 29
 * ("Auto Sail") — by the formula `0x210AC`. */
unsigned uw2_portmenu_record(uw2_portmenu_tab tab, int nav_in_port);

/* Tab scan row: 48/136/196/176 (`0x20D9B`, `0x20EB5`, `0x20FD4`,
 * `0x210F5`). */
unsigned uw2_portmenu_anchor_y(uw2_portmenu_tab tab);

/* Column = 74 − width (`0x20CCD`). */
int uw2_portmenu_col(unsigned width);

/* Frame height = (items + 1) * 24 (`0x13E67`). */
unsigned uw2_portmenu_height(unsigned items);

/* Prepare the tab menu: entry, items from the MENU.DAT bank, width, column. */
int uw2_portmenu_build(const uw2_text_bank *menu_bank, uw2_portmenu_tab tab,
                       int nav_in_port, uw2_portmenu *out, uw2_err *err);

/* Build a menu from an ARBITRARY MENU.DAT entry — the building main menu
 * (`0x2DFF:0x5E1A(entry, …)` → `0xFC4:0xB4A4(col=60, y=104, bl=items)`).
 * Width = the longest item, no more than max_items items shown;
 * col/y/real col — set by the caller (in the game col is fixed at 60, y 104). */
int uw2_portmenu_build_record(const uw2_text_bank *menu_bank, unsigned record,
                              unsigned max_items, uw2_portmenu *out,
                              uw2_err *err);

/* Draw the menu: frame `0x756C` (style 0, width+4, (items+1)*24) and items
 * in the game font (y = top + 0x10, step 24; text from col+2). `cursor` — highlight
 * (bar of color 0, text of color 7). `mask` — `DS:0xA554`: for an unavailable item
 * (bit i) the text is PAINTED OVER with color 7 (`0x13795`..`0x137BA` -> `0x6791` with
 * `ax = 7`: `count` cells 8x16 in color 7, i.e. the letters disappear).
 * Returns the number of items drawn. */
unsigned uw2_portmenu_draw(const uw2_font *font, const uw2_panel_tiles *tiles,
                           uint8_t *canvas, int w, int h,
                           const uw2_text_bank *menu_bank,
                           const uw2_portmenu *pm, int cursor, unsigned mask);

/* Item under point (x, y) — or -1. Item row: y+0x10 + i*24, height 16,
 * columns col+2 .. col+width+1. */
int uw2_portmenu_hit(const uw2_portmenu *pm, int x, int y);

/* ------------------------------------------- unavailable items (0xA554) */

/* Bit i = item i is UNAVAILABLE (mask — a byte; see `0x13DCA`: `1 << item`,
 * `test [0xA554], ax`, `jne` -> Enter is ignored). The values below are from the
 * tab handlers, each with an address. */
#define UW2_PORTMENU_MASK_FLEET_NO_FLEET  0x7Fu  /* `0x20D87`: `0xFC4:0x12ACA`==0 */
#define UW2_PORTMENU_MASK_FLEET_NO_CARGO  0x30u  /* `0x20D96`: `0x20D0C`==0 (4,5) */
#define UW2_PORTMENU_MASK_CREW_NO_FLEET   0x2Du  /* `0x20EA2`: (0,2,3,5) */
#define UW2_PORTMENU_MASK_CREW_NO_CREW    0x12u  /* `0x20EB0`: (1,4) */
#define UW2_PORTMENU_MASK_INFO_ITEM       0x04u  /* `0x20F5B`: no items */
#define UW2_PORTMENU_MASK_INFO_DISCOVERY  0x08u  /* `0x20F9E`: no discoveries */
#define UW2_PORTMENU_MASK_INFO_JOURNAL    0x10u  /* `0x20FBC`: journal is empty */
#define UW2_PORTMENU_MASK_INFO_CHART      0x20u  /* `0x20FBC`: `[0x1192]`==0 */
#define UW2_PORTMENU_MASK_INFO_PORTMAP    0x40u  /* `0x20FC8`: `[0x0E32]`==0xFF */
#define UW2_PORTMENU_MASK_NAV_ATSEA_FLAG  0x07u  /* `0x210E4`: `[0x1189]&0x18` */
#define UW2_PORTMENU_MASK_NAV_IN_PORT     0x7Fu  /* `0x210F0`: in port (0..6) */

/* State the mask depends on. Fields that the game takes from its own
 * near data and that are not yet present in the port are marked: their default
 * (`1`) does NOT set the bit, and the log gets "not computed" — we do not guess. */
typedef struct {
    int have_fleet;      /* `0xFC4:0x12ACA`: there are ships in the active fleet */
    int have_cargo;      /* `0x20D0C`: at least one ship has cargo */
    int have_crew;       /* `0xFC4:0x12C01`: there are entries in the crew list */
    int have_items;      /* Info: there are items (`0:0x5A22`) */
    int have_discovery;  /* Info: there are discoveries (`0x2DFF:0x3642F`) */
    int have_journal;    /* Info: the journal is not empty */
    int have_chart;      /* Info: `[0x1192] != 0` — at least one cell on the map */
    int at_sea;          /* `[0x0E32] == 0xFF` — party at sea */
    int nav_flag18;      /* `[0x1189] & 0x18` (port/pier?) */
} uw2_portmenu_state;

/* `DS:0xA554` mask for the tab — exactly the `or`s that the handlers perform. */
unsigned uw2_portmenu_mask(uw2_portmenu_tab tab, const uw2_portmenu_state *st);

/* Handler address of an item in the IMAGE (0 — no such item). Jump tables:
 * Fleet `CS:0x27C5` (7), Crew `CS:0x28DF` (6), Info `CS:0x29FE` (7),
 * Nav `CS:0x2B1F` (8), CS base = 0x1E5F0 (`1E5F:2775` = image `0x20D65`). */
unsigned uw2_portmenu_handler(uw2_portmenu_tab tab, unsigned item);

/* The handler closes the menu (rather than reopening it): `0x21050` is the
 * "Port Map" item of the Info tab (`0x26650` in the research). For the others, after the command
 * the menu OPENS AGAIN (`0x20E70`: `or si,si; jne exit`). */
int uw2_portmenu_closes(uw2_portmenu_tab tab, unsigned item);

#endif /* UW2_PORTMENU_H_INCLUDED */

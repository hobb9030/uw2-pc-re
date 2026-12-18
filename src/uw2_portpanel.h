/* uw2_portpanel.h - PORT SCREEN PANEL (slice 4): side-panel text,
 * compass and tab hit-tests.
 *
 * Everything is taken from the `MAIN.EXE` code and cross-checked against the research; the report with commands is
 * `notes/findings/port-screen.md` §11. In brief:
 *
 *   `0xD9DC` (image `0x83DC`) — panel drawing. Call order reconstructed
 *   from the body (`tools\vmdump.py --exe uw2_orig\MAIN.EXE --start 0x83DC --end 0x8745`):
 *
 *     0x83F8  colors: `DS:0x8FA7` = ESC C0 ESC B7 (text 0 on background 7), `0x41C7`
 *     0x8404  pos. (1, 32)   "15%2d"          year   `DS:0x0734` + 1
 *     0x8421  pos. (1, 16)   "%s.%2d"         month `DS:0x8ED0[DS:0x0735]`, day + 1
 *     0x844B  pos. (1, 144)  "%2d:%02d %c.M"  time from tick `DS:0x0737`
 *     0x8497  line step `DS:0x87F6` = 0x10, `DS:0x87F8` = 0x3D (column 61)
 *     0x857A  fill `0x906` (61, 24, 18, 16) color 7 — OPAQUE background
 *     0x859C  pos. (61, 8) and 17 spaces (`DS:0x8FD8`) color 7
 *     0x85B0  pos. (70 − len/2, 8)  "%s"        port name
 *     0x85EE  y += 0x10 -> 24
 *     0x864C  pos. (70 − L/2, 24)   district: message 385 + market ID
 *     0x867F  for ports >= 100: column 65 and "Supply port" (`DS:0x8FED`)
 *     0x869A  (70, 96) "%5d" economy   (70, 128) "%5u" market investment
 *     0x86DE  (70, 184) "%5d" industry  (70, 216) "%5u" shipyard investment
 *     0x8718  (70, 272) "%4d" price index = 50 + average of ten rates (`FC4:0xB480`)
 *     0x8739  line step again 0x12
 *
 *   `L` by market ID — table of 13 words in the code (`0x8611` = file `0xDC11`):
 *   7 15 17 11 13 11 15 13 11 11 5 13 7 (13/13 with the research).
 *
 *   Hit-tests — 12 records of 9 B in `DS:0xA984` (image `0x40EF4`): rectangle
 *   (x1,y1,x2,y2) in PIXELS and key code; 0..3 and 4..7 — four directions
 *   (digits 8/6/2/4 and arrows), 8..11 — Fleet/Crew/Info/Navigation tabs
 *   (`x 618..639`, y = 72/152/232/312, height 80; handlers — far pointers
 *   `DS:0xAA08 + entry*4`). Parsing — `0x20B3E` (image `0x1B53E`).
 *
 * VALUES come from the save layer (`uw2_save`), not from constants:
 *   date/time — `+0x06..+0x09` of the slot (the same four bytes the game keeps
 *   in `DS:0x734..0x737`), gold — u32 `+0x60A` (in the game `DS:0x1432`),
 *   fame — 14 B per hero from `+0x5B6` (in the game `DS:0x13DE + 14·hero`;
 *   0x13DE + 6·14 = 0x1432 — matches the gold), port name — 20 B record
 *   from `+0x4F40`, economy — 37 B metadata record from `+0x5968`.
 */
#ifndef UW2_PORTPANEL_H_INCLUDED
#define UW2_PORTPANEL_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_font.h"
#include "uw2_save.h"

/* --- addresses in the DS system (image = DS + UW2_DS_OFFSET, see uw2_font.h) --- */
#define UW2_PP_MONTHTAB_DS     0x8ED0u   /* 12 pointer words to "Jan".. */
#define UW2_PP_FAME_ADVENTURE_DS 0x8F90u
#define UW2_PP_FAME_PIRACY_DS  0x8F9Au
#define UW2_PP_FAME_TRADE_DS   0x8FA1u
#define UW2_PP_COLORS_DS       0x8FA7u   /* ESC C0 ESC B7 */
#define UW2_PP_FMT_YEAR_DS     0x8FAEu   /* "15%2d" */
#define UW2_PP_FMT_DATE_DS     0x8FB4u   /* "%s.%2d" */
#define UW2_PP_FMT_TIME_DS     0x8FBBu   /* "%2d:%02d %c.M" */
#define UW2_PP_FMT_NAME_DS     0x8FC9u   /* "%s" */
#define UW2_PP_FMT_FAME_DS     0x8FCCu   /* "%5u" */
#define UW2_PP_FMT_GOLD_DS     0x8FD0u   /* "%5d" */
#define UW2_PP_FMT_INGOT_DS    0x8FD4u   /* "%5u" */
#define UW2_PP_BLANKS_DS       0x8FD8u   /* 17 spaces */
#define UW2_PP_FMT_NAME2_DS    0x8FEAu   /* "%s" */
#define UW2_PP_SUPPLY_DS       0x8FEDu   /* "Supply port" */
#define UW2_PP_FMT_ECO_DS      0x8FF9u   /* "%5d" */
#define UW2_PP_FMT_MKTINV_DS   0x8FFDu   /* "%5u" */
#define UW2_PP_FMT_IND_DS      0x9001u   /* "%5d" */
#define UW2_PP_FMT_SHIPINV_DS  0x9005u   /* "%5u" */
#define UW2_PP_FMT_PRICE_DS    0x9009u   /* "%4d" */
#define UW2_PP_HITS_DS         0xA984u   /* 12 x 9 B */
#define UW2_PP_TABBASE_DS      0xAA08u   /* far pointers, index = record */

/* District length table — right in the code (`jmp word ptr cs:[bx-0x79EF]`). */
#define UW2_PP_MARKETLEN_IMAGE 0x8611u
#define UW2_PP_MARKET_COUNT    13u
/* District message: 385 + market ID (`add ax,0x181`). */
#define UW2_PP_AREA_MESSAGE    385u

/* Fill of the opaque background under the port name: 0x857A `call 0x906` (61,24,18,16,7). */
#define UW2_PP_FILL_COL        61u
#define UW2_PP_FILL_Y          24u
#define UW2_PP_FILL_W          18u
#define UW2_PP_FILL_H          16u
#define UW2_PP_FILL_COLOR      7u
/* 0x859C: pos. (61, 8) and 17 spaces */
#define UW2_PP_BLANK_COL       61u
#define UW2_PP_BLANK_Y         8u
#define UW2_PP_BLANK_N         17u

#define UW2_PP_HITS            12u
#define UW2_PP_TABS            4u
#define UW2_PP_LINES           20u
#define UW2_PP_TEXT_MAX        40u

/* What the hit-test returned. */
typedef enum {
    UW2_PP_ACTION_NONE = 0,
    UW2_PP_ACTION_UP = 1,
    UW2_PP_ACTION_RIGHT = 2,
    UW2_PP_ACTION_DOWN = 3,
    UW2_PP_ACTION_LEFT = 4,
    UW2_PP_ACTION_TAB_FLEET = 8,
    UW2_PP_ACTION_TAB_CREW = 9,
    UW2_PP_ACTION_TAB_INFO = 10,
    UW2_PP_ACTION_TAB_NAV = 11
} uw2_pp_action;

typedef struct {
    unsigned x1, y1, x2, y2;   /* screen pixels */
    uint8_t  key;              /* game key code (= ASCII for letters/digits) */
} uw2_pp_hit;

/* Tab handler: far pointer from DS:0xAA08 + entry*4. */
typedef struct {
    unsigned seg;
    unsigned off;
    unsigned image;            /* seg*16 + off — offset in the image */
} uw2_pp_farptr;

typedef struct {
    uw2_pp_hit   hit[UW2_PP_HITS];
    char         month[12][4];          /* "Jan".."Dec" (strings from the image) */
    char         fame_label[3][10];     /* Adventure / Piracy / Trade */
    uint8_t      market_len[UW2_PP_MARKET_COUNT];
    unsigned     month_count;
    char         supply_text[16];
    uw2_pp_farptr tab[UW2_PP_TABS];     /* records 8..11 of the hit-test table */
    int          loaded;
} uw2_portpanel_assets;

typedef enum {
    UW2_PP_OP_FILL = 0,        /* rectangle fill (`0x906`) */
    UW2_PP_OP_TEXT = 1         /* string at position (column, y) */
} uw2_pp_op_kind;

typedef struct {
    uw2_pp_op_kind kind;
    unsigned       col;         /* for TEXT — column in 8-pixel units */
    unsigned       y;           /* scan row */
    unsigned       w, h;        /* for FILL — sizes in bytes/rows */
    uint8_t        color;       /* for FILL — color index */
    unsigned       message;     /* for TEXT: 0 — ready text, otherwise a number */
    char           text[UW2_PP_TEXT_MAX];
} uw2_pp_op;

typedef struct {
    uw2_pp_op op[UW2_PP_LINES];
    unsigned  count;
    /* values from which the strings are built (for the report and cross-check) */
    unsigned  port;
    unsigned  is_supply;
    unsigned  year_byte;        /* DS:0x0734 — year − 1501 */
    unsigned  month_byte;       /* DS:0x0735 — month − 1 */
    unsigned  day_byte;         /* DS:0x0736 — day − 1 */
    unsigned  tick;             /* DS:0x0737 */
    unsigned  hour12, minute, afternoon;
    unsigned  hero;
    unsigned  fame_kind;        /* 0 Adventure, 1 Piracy, 2 Trade */
    unsigned  fame_value;
    unsigned  market_id;
    unsigned  market_len;
    unsigned  price_index;
    unsigned  economy, market_invest, industry, shipyard_invest;
    uint32_t  gold, ingots;
    char      port_name[UW2_SAVE_PORT_NAME_LEN + 1u];
    char      hero_label[12];
} uw2_pp_layout;

/* Message text by number (needed for the district line: 385 + market ID).
 * Implemented by the caller: for the port it is `uw2_text_bank` (MESSAGE.DAT). */
typedef const char *(*uw2_pp_message_fn)(void *ctx, unsigned number);

/* Panel data from the MAIN.EXE IMAGE (`image` is the image, 271 521 B). */
int uw2_portpanel_load(const uint8_t *image, size_t image_size,
                       uw2_portpanel_assets *out, uw2_err *err);

/* Build panel operations for port `port` of slot `slot` (0..9).
 * `msg` may be NULL — then the district line stays the message number
 * (drawn as empty; tests pass their own source). */
int uw2_portpanel_layout(const uw2_portpanel_assets *assets, const uw2_save *save,
                         unsigned slot, unsigned port, uw2_pp_message_fn msg,
                         void *msg_ctx, uw2_pp_layout *out);

/* Hit-test: `x`,`y` — screen pixels, `key` — game key code (0 = none).
 * Returns 0 if there is no hit. */
uw2_pp_action uw2_portpanel_hit_test(const uw2_portpanel_assets *assets,
                                     int x, int y, unsigned char key);

/* Action name for the journal. */
const char *uw2_portpanel_action_name(uw2_pp_action action);

/* Drawing: fills and text in the game font (style 1 = bold, as in the game;
 * text color 0 on background 7). Returns the number of drawn operations. */
unsigned uw2_portpanel_draw(const uw2_font *font,
                            const uw2_portpanel_assets *assets,
                            uint8_t *canvas, int w, int h,
                            const uw2_pp_layout *layout);

#endif /* UW2_PORTPANEL_H_INCLUDED */

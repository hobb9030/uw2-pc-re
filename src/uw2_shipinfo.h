/* uw2_shipinfo.h - the "Ship Info" form (item 1 of the Fleet tab, card `0x21415`).
 *
 * Analysis — from the CARD CODE (image `0x1BE15` = file `0x21415`; `0xFC4:0xD7B6`
 * = image `0x1D3F6` — the item handler, it calls the ship list `0x1D375` and
 * on the selected slot draws the card with `dx = 0xF` = column 15) and from the research
 * `JohanLi/.../game-details/fleet-info.md` (§"Ship Info"). Report with commands —
 * `notes/findings/port-screen.md` §17.
 *
 * ADDRESSING. In the fleet research the addresses are FILE ones: image = file − 0x5600.
 * Verified three times: `0x229F6` (file) = `0xFC4:0xD7B6` = image `0x1D3F6`;
 * `0x21415` (file) = image `0x1BE15`; `0x23BF6` (file) = `0:0x1E5F6` (crew
 * list, called by `0x20E2A`).
 *
 * WHAT THE CARD DRAWS (`0x1BE15`, `al` = ship slot 0..9, `dx` = column):
 *
 *   1. reads record 41 of `MENU.DAT` (`lcall 0x2DFF:0x5E1A`) — seven right-hand labels:
 *      Durability Tacking Power Crew Health Cargo Capacity;
 *   2. window `0x707B(x=col, y=32, w=43, style 0, h=336)` — frame with tiles and
 *      field in color 7; right text bound `DS:0x87FA` = col+43−2 = 56,
 *      left `DS:0x87F8` the card sets to col+2 = 17;
 *   3. ship TYPE picture `0x7DE5(col+2, y=48, type)` → `GRAPH.DAT` record
 *      28+type, 128×96, WITHOUT transparency (path `0x0F88`: writer `0x0EDA`
 *      writes all four planes — color 0 is written too);
 *   4. figure (if `provisions+0x1D != 0`): `0x3D2(col+19 = 34, y=48, w=6,
 *      h=48, mode 0, offset 0)` from `C:TRANSIT.DAT` (`DS:0x0C44`) at
 *      `0x1980 + 0x480*n`, 48 bytes with four planes;
 *   5. four icons `0x3D2(col+26+7j, y=48+40i, w=2, h=32, mode 0)` from
 *      `DATA1.014` at `0x20D0 + 0x100*n`, n = 2i+j (water, food, wood, cores),
 *      and numbers `%4d` under them: column col+28+7j, y = 64+40i;
 *   6. red bar `0x906(x=col+21 = 36, y=128, w=1, h=224, color 2)`;
 *   7. left column (column col+2 = 17 → x 136):
 *        ship name (884) in blue, centered at x 200, y 152;
 *        model name `%s`, y 170;  "Captain   %s" (885) y 188;
 *        surname `%s` y 204;  "Guns %13s" (887) y 220;
 *        `%3d/%3d` (888) — guns / occupied slots, only if the gun type
 *        (`status & 7`) is not 0, column col+10 = 25, y 236;
 *        "Minimum Crew   %3d" (891) y 252;
 *        "Navigation … %3d", y 268; "Lookout … %3d", y 284;
 *        "Combat … %3d", y 300;  "Load          " + `%3d%%` (892/893) y 316;
 *        "Speed … %3dKT" (894) y 332 — `(S+1)/2`, `S` = `0x1BD1C`;
 *   8. bar colors — `0x923F(2, 1)`: value 2, remainder 1;
 *   9. seven right-hand rows `895` "%-10s%4d/%3d" in column col+23 = 38 (x 304),
 *      y = 128+32i, and under each a long bar `0x8F89`+`0x906A` in column
 *      col+25 = 40 (x0 = 324), y = 148+32i.
 *
 * WHERE THE NUMBERS COME FROM (all from the SAVE SLOT; DS table offsets are given in parentheses):
 *   ship slot `0x59AC` (`DS:0x54BC`, 9 B): +0 crew u16, +2 durability,
 *     +3 max durability, +4 Tacking, +5 Power, +6 guns, +7 instance,
 *     +8 status (occupied when `& 0x30 == 0x10`, low 3 bits — gun type);
 *   provisions `0x598C` (`DS:0x5066` = slot `+0x423E`, 0x1E B): +0 water u16,
 *     +2 food u16, +4 wood u16, +6 cores u16, +8 lookouts %, +9 navigation %,
 *     +0x0A cargo u16, +0x0C.. goods (5 u16), +0x16.. goods present (5 B, 0xFF empty),
 *     +0x1B captain (sailor number), +0x1C health, +0x1D figure;
 *   instance `0x59CE` (`DS:0x5624` = slot `+0x47FC`, 0x18 B): +0 name 16 B,
 *     +0x11 TYPE, +0x13 occupied gun slots, +0x14 bunks u16, +0x16 capacity u16;
 *   type (`0x59CE(type + 0x28)`) — the same table, model name record (research
 *     `ships.md`: `identity_record = 0x4BBC + n*0x18`, 0x4BBC = 0x47FC+0x28*0x18);
 *   model `0x59DE` (`DS:0x5C3C` = slot `+0x4E14`, 0x0C B): +2 Tacking, +3 Power,
 *     +5 minimum crew, +6 capacity u16, +9 sail type;
 *   sailor `0x5952` (`DS:0x143A + 0x2A*n`): +0 name 9 B, +9 surname, +0x12
 *     portrait u16, +0x15 Seamanship, +0x1C Navigation Level, +0x1D Battle Level;
 *   gun types — string table `DS:0x09CE` (8 words): None, Cannon, Demicannon,
 *     Canon Pedrero, Culverin, Demiculverin, Saker, Carronade;
 *   wind "off course" — `DS:0x08DA + type` (byte), `0x1BD1C`:
 *     `f = power*T*4/150`, navigation share `min(100, nav%*crew/min.crew)`,
 *     cargo multiplier `min(150, 180 − 100*cargo/capacity)`,
 *     `+f*NavLevel/10` (cap 30), then `*Seamanship/75` (cap 40).
 */
#ifndef UW2_SHIPINFO_H_INCLUDED
#define UW2_SHIPINFO_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_save.h"

/* DS:0 — image offset (the same value as in uw2_font.h; duplicated
 * so the header does not depend on include order). */
#ifndef UW2_DS_OFFSET
#define UW2_DS_OFFSET 0x36570u
#endif
#define UW2_SI_DS_OFFSET UW2_DS_OFFSET

/* --- card window (`0x707B(15, 32, 43, style 0, h=336)`) ------------------ */
#define UW2_SI_PANEL_COL     15u
#define UW2_SI_PANEL_Y       32u
#define UW2_SI_PANEL_W       43u
#define UW2_SI_PANEL_H       336u
#define UW2_SI_TEXT_LEFT_ADD 2u      /* card sets DS:0x87F8 = col+2 */
#define UW2_SI_TEXT_RIGHT    56u     /* DS:0x87FA = col+43-2 */
#define UW2_SI_LINE_STEP     18u

/* --- pictures ------------------------------------------------------------ */
#define UW2_SI_SHIP_REC      28u     /* GRAPH.DAT: type 0 = record 28 */
#define UW2_SI_SHIP_W        128
#define UW2_SI_SHIP_H        96
#define UW2_SI_SHIP_X_ADD    2u      /* 0x7DE5(col+2, 48, type) */
#define UW2_SI_SHIP_Y        48
#define UW2_SI_FIG_W         6       /* 0x3D2: w=6 bytes = 48 pixels */
#define UW2_SI_FIG_H         48
#define UW2_SI_FIG_X_ADD     19u     /* 0x3D2(col+19 = 34 → x 272) */
#define UW2_SI_FIG_BYTES     0x480u  /* 6*48*4 */
#define UW2_SI_TRANSIT_OFS   0x1980u /* figure n: 0x1980 + 0x480*n */
#define UW2_SI_TRANSIT_COUNT 11u     /* 0..10 (0 = no figure) */
#define UW2_SI_ICON_BYTES    0x100u  /* 2*32*4 */
#define UW2_SI_ICON_OFS      0x20D0u /* DATA1.LZW record 14 */
#define UW2_SI_ICON_W        2       /* byte = 16 pixels */
#define UW2_SI_ICON_H        32
#define UW2_SI_ICON_X_ADD    26u     /* col+26+7j */
#define UW2_SI_ICON_Y        48      /* +40*i */
#define UW2_SI_ICON_DX       7u
#define UW2_SI_ICON_DY       40
#define UW2_SI_NUM_X_ADD     28u     /* col+28+7j */
#define UW2_SI_NUM_Y         64      /* +40*i */

/* --- separator bar (`0x906(col+21, 128, 1, 224, color 2)`) --------------- */
#define UW2_SI_STRIP_X_ADD   21u
#define UW2_SI_STRIP_Y       128
#define UW2_SI_STRIP_H       224
#define UW2_SI_STRIP_INK     2u

/* --- left column: rows (MESSAGE.DAT message number) ---------------------- */
#define UW2_SI_E_NAME        884u    /* "%s" in blue                    */
#define UW2_SI_E_CAPTAIN     885u    /* "Captain   %s"                */
#define UW2_SI_E_GUNS        887u    /* "Guns %13s"                   */
#define UW2_SI_E_GUNSP       888u    /* "%3d/%3d"                     */
#define UW2_SI_E_MINCREW     891u    /* "Minimum Crew   %3d"          */
#define UW2_SI_E_LOAD        892u    /* "Load          "              */
#define UW2_SI_E_LOADPCT     893u    /* "%3d%%"                       */
#define UW2_SI_E_SPEED       894u    /* "Speed … %3dKT"               */
#define UW2_SI_E_ROW         895u    /* "%-10s%4d/%3d" (seven right-hand)  */
#define UW2_SI_Y_NAME        152
#define UW2_SI_Y_MODEL       170
#define UW2_SI_Y_CAPTAIN     188
#define UW2_SI_Y_LASTNAME    204
#define UW2_SI_Y_GUNS        220
#define UW2_SI_Y_GUNSP       236
#define UW2_SI_Y_MINCREW     252
#define UW2_SI_Y_NAV         268
#define UW2_SI_Y_LOOK        284
#define UW2_SI_Y_COMBAT      300
#define UW2_SI_Y_LOAD        316
#define UW2_SI_Y_SPEED       332
#define UW2_SI_NAME_CENTRE   25      /* name centered in column 25 (x 200) */

/* Crew-share rows — not messages but image strings `DS:0xABBB/0xABD4/0xABED`
 * ("\1C1Navigation \1C0    %3d" etc.); the model is in uw2_shipinfo.c. */
#define UW2_SI_DS_NAV        0xABBBu
#define UW2_SI_DS_LOOK       0xABD4u
#define UW2_SI_DS_COMBAT     0xABEDu
#define UW2_SI_DS_MODEL      0xABB5u /* "%s" — model name               */
#define UW2_SI_DS_LASTNAME   0xABB8u /* "%s" — captain's surname         */
#define UW2_SI_DS_INT4       0xABB1u /* "%4d" — numbers under the icons      */
#define UW2_SI_DS_OPAQUE     0xABAAu /* "\1C0\1B7" — background 7 (no text)  */
#define UW2_SI_DS_GUNNAMES   0x09CEu /* 8 pointer words to names        */

/* --- the right seven rows -------------------------------------------------- */
#define UW2_SI_ROWS          7u
#define UW2_SI_ROW_X_ADD     23u     /* col+23 = 38 → x 304 */
#define UW2_SI_ROW_Y         128     /* +32*i */
#define UW2_SI_ROW_DY        32
#define UW2_SI_BAR_COL_ADD   25u     /* col+25 = 40 → x0 = 324 */
#define UW2_SI_BAR_Y         148     /* +32*i */
#define UW2_SI_BAR_W         112     /* 0x8F89: x0..x0+111 */
#define UW2_SI_BAR_H         8
#define UW2_SI_BAR_TRACK     13u     /* 0x906(col+1, y, 13, 8, 5) */
#define UW2_SI_BAR_INK       5u      /* background fill */
#define UW2_SI_BAR_INNER_ADD 5       /* inner frame x0+5..x0+106 */
#define UW2_SI_BAR_INNER_W   106
#define UW2_SI_BAR_VALUE_X   6       /* value: x0+6 … x0+5+percent */
#define UW2_SI_BAR_VALUE_W   100     /* 100 pixels = 100 % */
#define UW2_SI_BAR_RED       2u      /* `0x923F(2, 1)`: value */
#define UW2_SI_BAR_BLUE      1u      /* remainder */

/* The card state that was read. */
typedef struct {
    int      valid;
    unsigned ship;              /* ship slot 0..9 in the active fleet */
    unsigned type;              /* ship type 0..24 */
    unsigned instance;          /* instance number */
    char     name[UW2_SAVE_SHIP_NAME_LEN];    /* ship name (instance +0) */
    char     model[UW2_SAVE_SHIP_NAME_LEN];   /* model name (type record)  */
    /* ship slot */
    unsigned crew;
    unsigned durability;        /* current strength (slot +2) */
    unsigned durability_max;    /* maximum (slot +3) */
    unsigned tacking;
    unsigned power;
    unsigned guns;
    unsigned gun_type;          /* status & 7 (0 = no guns) */
    /* instance */
    unsigned gun_spaces;        /* +0x13 */
    unsigned bunk;              /* +0x14 — bunks (u16) */
    unsigned inst_capacity;     /* +0x16 — instance capacity (u16) */
    /* model */
    unsigned min_crew;          /* +0x05 */
    unsigned model_tacking;     /* +0x02 */
    unsigned model_power;       /* +0x03 */
    unsigned capacity;          /* +0x06 (u16) */
    /* provisions */
    unsigned water;             /* +0 (u16) / 10 */
    unsigned food;              /* +2 (u16) / 10 */
    unsigned lumber;            /* +4 (u16) */
    unsigned shot;              /* +6 (u16) */
    unsigned nav_pct;           /* +9 */
    unsigned look_pct;          /* +8 */
    unsigned nav;               /* floor(nav% * crew / 100) */
    unsigned look;              /* floor(look% * crew / 100) */
    unsigned combat;            /* crew − nav − look */
    unsigned cargo;             /* `0x5A8A`: water/10 + food/10 + wood + shot + goods */
    unsigned load_all;          /* `0x5ADF`: cargo + guns + crew */
    unsigned load_pct;          /* floor(100 * load_all / capacity) */
    unsigned health;            /* provisions +0x1C */
    unsigned figurehead;        /* provisions +0x1D (0 = none) */
    /* captain */
    unsigned captain;           /* provisions +0x1B */
    int      has_captain;
    char     captain_first[16];
    char     captain_last[16];
    unsigned portrait;          /* word `sailor+0x12` — KAO record number */
    unsigned portrait_special;  /* (byte `sailor+0x13` & 0xC0) != 0 → path 0x79B6 */
    unsigned nav_level;         /* sailor +0x1C */
    unsigned battle_level;      /* sailor +0x1D */
    unsigned seamanship;        /* sailor +0x15 */
    /* speed */
    unsigned wind;              /* DS:0x8DA + type */
    unsigned speed_s;           /* `0x1BD1C` */
    unsigned speed;             /* (S+1)/2 — string 894 */
    /* seven right rows */
    unsigned row_value[UW2_SI_ROWS];
    unsigned row_max[UW2_SI_ROWS];
} uw2_si_card;

/* Read the ship card for `ship` (slot 0..9 of the hero's active fleet).
 * `image` — the MAIN.EXE image (gun name table and wind are needed). 1 — read. */
int uw2_si_read(const uw2_save *s, unsigned slot, unsigned hero, unsigned ship,
                const uint8_t *image, size_t image_size, uw2_si_card *out);

/* First OCCUPIED ship slot of the active fleet (0..9) or −1. */
int uw2_si_first_ship(const uw2_save *s, unsigned slot, unsigned hero);

/* Name of the gun type from the image (`DS:0x09CE`); NULL if the image is too small. */
const char *uw2_si_gun_name(const uint8_t *image, size_t image_size,
                            unsigned gun_type);

/* Percentage of the row's bar (`100*value/maximum`, 0 when maximum is 0). */
unsigned uw2_si_row_percent(const uw2_si_card *c, unsigned row);

/* Long bar (`0x8F89` backdrop/frame + `0x906A` value):
 * x0 = 8*col+4, 112 x 8 pixels. `percent` — 0..100. */
void uw2_si_draw_bar(uint8_t *canvas, int w, int h, int col, int y,
                     unsigned percent, uint8_t red, uint8_t blue);

/* Image of four planes interleaved BYTE-WISE: for each screen
 * byte there are 4 source bytes (planes 0..3), most significant bit = left pixel.
 * Icons (2x32 bytes) and the figure (6x48) are drawn in this format. */
void uw2_si_draw_planar4(uint8_t *canvas, int w, int h, const uint8_t *src,
                         int x0, int y0, int wbytes, int rows);

/* All card points, computed from its column (one formula shared by the port and the test). */
typedef struct {
    int panel_x, panel_y, panel_w, panel_h;   /* window `0x707B`              */
    int text_left, text_right;                /* DS:0x87F8 / DS:0x87FA      */
    int ship_x, ship_y;                       /* type image (136, 48)    */
    int fig_x, fig_y;                         /* figure (272, 48)          */
    int icon_x[4], icon_y[4];                 /* icons                     */
    int num_x[4], num_y[4];                   /* numbers under the icons         */
    int strip_x, strip_y, strip_w, strip_h;   /* separator bar         */
    int text_x;                               /* column col+2 → x 136      */
    int name_col, name_y;                     /* name centered              */
    int model_y, captain_y, last_y, guns_y, gunsp_col, gunsp_y;
    int mincrew_y, nav_y, look_y, combat_y, load_y, speed_y;
    int row_x, row_y[UW2_SI_ROWS];            /* right rows              */
    int bar_x[UW2_SI_ROWS], bar_y[UW2_SI_ROWS];
} uw2_si_layout;

void uw2_si_layout_get(unsigned col, uw2_si_layout *out);

/* ------------------------------------------------------------------ */
/* Card row formatting.                                     */
/* ------------------------------------------------------------------ */
/* The original prints `%s`/`%d`/`%3d`/`%4d`/`%13s`/`%-10s`/`%%` (and color ESC
 * codes, which stay in the string as-is — the font parses them).
 * `uw2_si_fmt` reproduces this exactly for the forms that occur in the card:
 * the `-` flag and width; precision is not used. */
typedef struct {
    int         is_str;
    int         iv;
    const char *sv;
    int         is_long;        /* `%ld` (needed by the log: 384 "for %ld gold") */
    long        lv;
} uw2_si_arg;

void uw2_si_fmt(char *out, size_t n, const char *tpl, const uw2_si_arg *args,
                unsigned nargs);

/* Convenience wrappers for the argument list. */
#define UW2_SI_INT(v)   { 0, (v), NULL, 0, 0L }
#define UW2_SI_STR(s)   { 1, 0, (s), 0, 0L }
#define UW2_SI_LONG(v)  { 0, 0, NULL, 1, (long)(v) }

#endif /* UW2_SHIPINFO_H_INCLUDED */

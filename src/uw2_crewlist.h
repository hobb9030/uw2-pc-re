/* uw2_crewlist.h - crew ship list (`0x23BF6` = image `0x1E5F6`) and
 * the "Assign Crew" panel (`0x249A0` → `0x24897` = image `0x1F297`).
 *
 * Analysis by CODE (image `0x1E5F6` — list; `0x1F297` — panel, its drawing
 * `0x1EFBE` (window), `0x1F17C` (labels, bars, arrows), `0x1F071` (numbers and
 * row bars), `0x1F264` (fraction editing); `0x1EFD4` — hit rectangles)
 * and by the research `fleet-info.md` §"Assign Crew". Report —
 * `notes/findings/port-screen.md` §20.
 *
 * LIST (`0x1E5F6`, no arguments — takes the hero's active fleet):
 *   window `0x707B(0x0D, 0x20, 0x2B, style **1**, h = (n + 2) × 0x18)` — column
 *   13, y 32, 43 columns, height `(n+2)*24` for n occupied slots;
 *   heading `DS:0xAD38` "ESC C1 Nav. Look Cmbat Load Spd ESC C0" at (26, 48);
 *   row r (in order of OCCUPIED slots) at y `72 + 24r`:
 *     ship name `DS:0xAD58` ("%s") in column 15 (instance record),
 *     then cursor to column 27 (`0x44BE`), and either
 *     `DS:0xAD75` "ESC C2 Scrapped ESC C0" — if the slot's supplies at `+0x1B`
 *     have bit `0x80`, or `DS:0xAD5B` "%3d  %3d  %3d  %3d%% %3d" with
 *     (Nav, Look, Combat, Load, Spd):
 *       Nav = nav% · crew / 100 (`supplies+9`), Look = look% · crew / 100
 *       (`supplies+8`), Combat = crew − Nav − Look,
 *       Load = 100 · (cargo + guns + crew) / model capacity
 *       (`0x5ADF`, divided by the word `model+6` via `0x388A`),
 *       Spd = (S + 1) / 2, where S is `0xFC4:0xC0DC` = `0x1BD1C` (by slot number).
 *
 * Assign Crew PANEL (`0x1F297`, `al` = ship slot number):
 *   window `0x721A(0x33, 0xE0, 0x1C, style 1, h = 0x80)` → column 51 (x 408),
 *   y 224, 28 columns (224 px), 128 tall; `[0x87F8]` = 52;
 *   three rows r = 0..2 (Navigation, Lookout, Combat) at y `240 + 32r`:
 *     label `DS:0xAE34/0xAE3F/0xAE47` in column 52 (before the first — `0xAE2D`
 *     "ESC C0 ESC B7"), short bar `0x90DF`+`0x91C0` in column 65, y
 *     `244 + 32r` with a PERCENT value, text "%4d :%3d%%" (all three
 *     formats `0xAE0C/0xAE17/0xAE22` are the same) in column 64, y `256 + 32r`
 *     with (fraction, percent), arrows — images `DATA1.014` `0x390` (left, column
 *     63) and `0x410` (right, column 74), 2 bytes × 16 rows each, `0x3D2`.
 *   Hit rectangles (`0x1EFD4`, table `DS:0xC20C`): six cells
 *   22 × 32 — x `504..525` and `592..613`, y `240 + 32r` (left/right), and the
 *   panel itself `408..631` × `224..351`.
 *   Fraction editing (`0x1F264(cell 0..5, frac[3])`): ODD cell — right
 *   arrow: `a++` (if a < 100), then `b--`, and if b = 0 — `c--`; EVEN —
 *   left: `a--` (if a > 0) and `b++`. Row fractions:
 *     r=0: [nav, look, combat]; r=1: [look, combat, nav]; r=2: [combat, nav, look].
 */
#ifndef UW2_CREWLIST_H_INCLUDED
#define UW2_CREWLIST_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_save.h"

#ifndef UW2_DS_OFFSET
#define UW2_DS_OFFSET 0x36570u
#endif
#define UW2_CL_DS_OFFSET UW2_DS_OFFSET

/* --- ship list (`0x1E5F6`) ------------------------------------------ */
#define UW2_CL_PANEL_COL     13u
#define UW2_CL_PANEL_Y       32u
#define UW2_CL_PANEL_W       43u
#define UW2_CL_STYLE         1u      /* `push 1` before 0x707B */
#define UW2_CL_ROW_H         24u     /* `mov cx,0x18` */
#define UW2_CL_HEIGHT_EXTRA  2u      /* h = (n + 2) * 24 */
#define UW2_CL_HEADER_COL    26u     /* `mov ax,0x1a` */
#define UW2_CL_HEADER_Y      48      /* `mov dx,0x30` */
#define UW2_CL_NAME_COL      15u     /* `mov ax,0x0f` */
#define UW2_CL_NUM_COL       27u     /* `mov ax,0x1b` + `0x44BE` */
#define UW2_CL_ROW_Y0        72      /* (r + 3) * 24 */
#define UW2_CL_ROWS          10u
#define UW2_CL_DS_HEADER     0xAD38u /* "ESC C1 Nav. Look Cmbat Load Spd ESC C0" */
#define UW2_CL_DS_NAME       0xAD58u /* "%s" (instance record) */
#define UW2_CL_DS_NUMBERS    0xAD5Bu /* "%3d  %3d  %3d  %3d%% %3d" */
#define UW2_CL_DS_SCRAPPED   0xAD75u /* "ESC C2 Scrapped ESC C0" */

/* --- Assign Crew panel (`0x1F297`) --------------------------------------- */
#define UW2_AC_PANEL_COL     51u     /* `mov ax,0x33` */
#define UW2_AC_PANEL_Y       224u    /* `mov dx,0xe0` */
#define UW2_AC_PANEL_W       28u     /* `mov bx,0x1c` */
#define UW2_AC_PANEL_H       128u    /* `push 0x80` */
#define UW2_AC_STYLE         1u
#define UW2_AC_MARGIN_COL    52u     /* [0x87F8] = x + 1 */
#define UW2_AC_ROWS          3u
#define UW2_AC_ROW_Y0        240     /* `(r << 5) + 0xF0` */
#define UW2_AC_ROW_DY        32
#define UW2_AC_LABEL_COL     52u     /* `[0x87F8]` */
#define UW2_AC_BAR_COL       65u     /* `[0x87F8] + 0x0D` */
#define UW2_AC_BAR_Y_ADD     4       /* bar y = 244 + 32r */
#define UW2_AC_VALUE_COL     64u     /* `[0x87F8] + 0x0C` */
#define UW2_AC_VALUE_Y_ADD   16      /* text y = 256 + 32r */
#define UW2_AC_LEFT_COL      63u     /* `[0x87F8] + 0x0B` */
#define UW2_AC_RIGHT_COL     74u     /* `[0x87F8] + 0x16` */
#define UW2_AC_ARROW_W       2       /* 2 bytes = 16 px */
#define UW2_AC_ARROW_H       16      /* `mov cx,0x10` */
#define UW2_AC_ARROW_BYTES   (2 * 16 * 4)   /* 128 B: 4 planes of one byte */
#define UW2_AC_ARROW_L_OFS   0x390u  /* DATA1.014 — left arrow */
#define UW2_AC_ARROW_R_OFS   0x410u  /* right */
#define UW2_AC_DS_OPAQUE     0xAE2Du /* "ESC C0 ESC B7" before the labels */
#define UW2_AC_DS_LABELS     0xAE34u /* Navigation, Lookout, Combat (0xAE47) */
#define UW2_AC_LABEL_STEP    0x0Bu   /* 0xAE34 → 0xAE3F = +11, 0xAE47 = +19 */
#define UW2_AC_DS_VALUE      0xAE0Cu /* "%4d :%3d%%" (0xAE17, 0xAE22 — same) */
#define UW2_AC_CELLS         6u      /* 3 rows × 2 arrows */
#define UW2_AC_CELL_W        22      /* x1..x2 inclusive: 504..525 and 592..613 */
#define UW2_AC_CELL_H        16      /* `(r + 8) << 5` − `((r << 5) + 0xF0)` */
#define UW2_AC_CELL_X_L      504     /* (52 + 11) * 8 */
#define UW2_AC_CELL_X_R      592     /* (52 + 22) * 8 */
#define UW2_AC_CELL_X2_ADD   109     /* `add ax,0x6D` — right edge */
#define UW2_AC_SHARE_MAX     100u

/* List row. */
typedef struct {
    unsigned slot;                  /* 0..9 fleet slot */
    unsigned instance;
    int      scrapped;              /* `provisions+0x1B & 0x80` */
    char     name[UW2_SAVE_SHIP_NAME_LEN];
    unsigned crew;
    unsigned nav, look, combat;     /* crew shares (people) */
    unsigned nav_pct, look_pct;     /* percentages from provisions */
    unsigned load_pct;
    unsigned speed;                 /* (S+1)/2 */
} uw2_cl_row;

typedef struct {
    int        valid;
    unsigned   rows;                /* occupied slots */
    uw2_cl_row row[UW2_CL_ROWS];
} uw2_cl_list;

/* Read the ship list of the hero's active fleet. */
int uw2_cl_read(const uw2_save *s, unsigned slot, unsigned hero,
                const uint8_t *image, size_t image_size, uw2_cl_list *out);

/* List window height: `(rows + 2) * 24` (`0x1E623`). */
unsigned uw2_cl_height(unsigned rows);

/* Ship crew shares (percentages `provisions+8/+9`): what the panel edits. */
void uw2_ac_shares(const uw2_save *s, unsigned slot, unsigned ship,
                   uint8_t shares[3]);

/* Edit shares (`0x1F264`): cell 0..5 is a (left, right) pair per row. */
void uw2_ac_adjust(uint8_t shares[3], int cell);

/* Hit rectangle table (`0x1EFD4`, `DS:0xC20C`): 6 arrow cells
 * + the panel itself. `out` — 7 × 4 words (x1, x2, y1, y2). Returns the number
 * of rectangles written. */
unsigned uw2_ac_hitboxes(int out[][4]);

#endif /* UW2_CREWLIST_H_INCLUDED */

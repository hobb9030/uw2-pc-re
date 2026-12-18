/* uw2_fleetinfo.h - the "Fleet Info" form (item 0 of the Fleet tab, `0x22461`).
 *
 * Analysis based on the `JohanLi/.../game-details/fleet-info.md` research (§"Fleet Info") and
 * on the code; report with commands - `notes/findings/port-screen.md` §16.
 *
 * WHAT IS DRAWN (`0x22461`):
 *   * background - a 16x16 sea tile from `DATA1.014` at offset `0x2BA0`, laid out
 *     40 x 20 across the whole screen;
 *   * ships - the SHIP TYPE image (`GRAPH.DAT` records 28..52, 128x96) at
 *     formation points `DS:0xAC54` (in the image, pairs (x8, y16) from `0x411C4`):
 *     (256,160) (384,64) (128,64) (256,16) (128,208) (384,208) (0,16)
 *     (0,160) (512,16) (512,160) — in the order of VISIBLE ships;
 *   * panel - a black rectangle y 304, 640 x 96, border in colors 13, 14,
 *     10, 0 with inset 1..4; left part x 5..255, y 309..394 — in color 8;
 *     commodore portrait 64 x 80 in a black square (8, 312);
 *   * texts: 919 "Commodore %s" (name) at (88, 314), surname at (168, 330),
 *     920/921 (levels) at (88, 356) and (88, 378), then from (272, 320) every 24:
 *     922 Tacking/Crew, 923 Power/Guns, 924 Durability/Battles;
 *     918 "You have no ship." — when there are no ships.
 *
 * WHERE THE NUMBERS COME FROM (save slot):
 *   fleet slots `+0x1DE0 + fleet*0x85 + 0x2B`, 10 of 9 B each: `+0x00` crew (u16),
 *   `+0x02` current durability, `+0x04` Tacking, `+0x05` Power, `+0x06` guns,
 *   `+0x07` ship instance, `+0x08` status (occupied when `& 0x30 == 0x10`);
 *   ship type — `instance(+0x47FC + 0x18*id) + 0x11`;
 *   ship model (`0x59DE`: `DS:0x5C3C + 0x0C*type` = slot `+0x4E14`):
 *   `+0x05` minimum crew, `+0x06` capacity (u16), `+0x09` sail type;
 *   ship i provisions — `+0x423E + 0x1E*i`: `+0x08` watchers %, `+0x09`
 *   navigation %, `+0x0A` cargo (u16), `+0x1B` captain (sailor number, `+0x80` —
 *   ship is scuttled);
 *   wind — table `DS:0x08DA` (image `0x36E4A`), index `|D−H|*8 + type`,
 *   `D` = bits 3..5 of the slot byte `+0x0D`, `H` = `fleet record +0x1A`;
 *   sailor: `+0x15` Seamanship, `+0x1C` Navigation Level.
 *
 * PANEL NUMBERS (research, "Where the displayed values come from"):
 *   Crew = Σ crew, Guns = Σ guns, Durability = MINIMUM current durability,
 *   Battles = Σ (2*durability + available crew + min(guns, crew)*factor/10),
 *   available crew = min(300, crew*(100−L−N)/100), L/N are provisions watchers and
 *   navigation; gun factor = `2*A[type]+B[type]` (image tables
 *   `0x36F5E`/`0x36F6E`), gun type — the low 3 bits of the status;
 *   Tacking/Power — from the ship with the LOWEST speed (formula below).
 */
#ifndef UW2_FLEETINFO_H_INCLUDED
#define UW2_FLEETINFO_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_save.h"

#define UW2_FI_POSITIONS     10u
#define UW2_FI_POS_IMAGE     0x411C4u   /* image: 10 pairs (x8, y16) */
#define UW2_FI_SHIP_REC      28u        /* GRAPH.DAT: type 0 = record 28 */
#define UW2_FI_SHIP_TYPES    25u
#define UW2_FI_SEA_TILE_OFF  0x2BA0u    /* DATA1.LZW record 14: sea tile */
#define UW2_FI_SEA_TILE      16u
#define UW2_FI_PANEL_Y       304u
#define UW2_FI_PANEL_H       96u
#define UW2_FI_LEFT_INK      8u
#define UW2_FI_E_NO_SHIP     918u
#define UW2_FI_E_COMMODORE   919u
#define UW2_FI_E_NAV         920u
#define UW2_FI_E_BATTLE      921u
#define UW2_FI_E_TACKCREW    922u
#define UW2_FI_E_POWGUNS     923u
#define UW2_FI_E_DURBAT      924u

/* Fleet Info panel: commodore portrait in a black square (8, 312) 64x80
 * (`0x906(x=1, y=0x138, w=8, h=0x50, color 0)`), lines 919/920/921. */
#define UW2_FI_PORTRAIT_X    8
#define UW2_FI_PORTRAIT_Y    312
#define UW2_FI_PORTRAIT_W    64
#define UW2_FI_PORTRAIT_H    80
#define UW2_FI_COMMODORE_X   88
#define UW2_FI_COMMODORE_Y   314
#define UW2_FI_LASTNAME_X    168
#define UW2_FI_LASTNAME_Y    330
#define UW2_FI_NAV_X         88
#define UW2_FI_NAV_Y         356
#define UW2_FI_BATTLE_X      88
#define UW2_FI_BATTLE_Y      378

/* Image tables: wind and gun factors. */
#define UW2_FI_WIND_IMAGE    0x36E4Au    /* DS:0x08DA */
#define UW2_FI_GUNA_IMAGE    0x36F5Eu
#define UW2_FI_GUNB_IMAGE    0x36F6Eu
#define UW2_FI_DS_OFFSET     0x36570u

/* The read state of the form. */
typedef struct {
    unsigned ships;                   /* visible ships (in slot order) */
    unsigned type[UW2_FI_POSITIONS];  /* type of each visible ship */
    unsigned slot[UW2_FI_POSITIONS];  /* slot number (0..9) for provisions */
    unsigned crew;                    /* total crew */
    unsigned guns;                    /* total guns */
    unsigned durability;              /* minimum current durability */
    unsigned battles;                 /* "Battles" by the formula */
    unsigned tacking;                 /* from the slowest ship */
    unsigned power;
    unsigned slowest;                 /* slot number of the slowest one */
    unsigned commodore;               /* sailor-commodore (`fleet +0x2A`) */
    unsigned speed[UW2_FI_POSITIONS];
    /* Commodore (sailor record `0x5952`): from it come the 919 strings ("Commodore %s"),
     * the surname, 920 "Navigation Level %3d" (`+0x1C`) and 921 "Battle Level %3d"
     * (`+0x1D`), as well as the portrait (`+0x12` — KAO record number). */
    int      has_commodore;
    char     comm_first[16];          /* `sailor+0`  */
    char     comm_last[16];           /* `sailor+9`  */
    unsigned portrait;                /* word `+0x12` */
    unsigned portrait_special;        /* (`+0x13` & 0xC0) != 0 → path 0x79B6 */
    unsigned nav_level;               /* `+0x1C` */
    unsigned battle_level;            /* `+0x1D` */
} uw2_fi_info;

/* Read the form from the slot (computes all panel numbers). */
int uw2_fi_read(const uw2_save *s, unsigned slot, unsigned hero, uw2_fi_info *out);

/* "Battles" by the research formula (gun tables — from image `0x36F5E`/`0x36F6E`). */
unsigned uw2_fi_battles(const uw2_save *s, unsigned slot, unsigned hero,
                        const uint8_t *image, size_t image_size);

/* Compute the ship speeds and take Tacking/Power from the slowest one
 * (wind — image table `0x36E4A`; sailor — `+0x1C`/`+0x15`). */
void uw2_fi_fill_speed(uw2_fi_info *out, const uw2_save *s, unsigned slot,
                       unsigned hero, const uint8_t *image, size_t image_size);

/* Formation point `index` (0..9) from the image table: (8*x, 16*y). */
void uw2_fi_position(const uint8_t *image, size_t image_size, unsigned index,
                     int *x, int *y);

/* Background: sea tile 16x16 (`DATA1.LZW` record 14 from `0x2BA0`) 40 x 20. */
void uw2_fi_draw_sea(uint8_t *canvas, int w, int h, const uint8_t *sea_rec,
                     size_t sea_size);

/* Panel: black rectangle y 304, border 13/14/10/0, left part in color 8.
 * Returns 1 if drawn. */
int uw2_fi_draw_panel(uint8_t *canvas, int w, int h, int no_ships);

#endif /* UW2_FLEETINFO_H_INCLUDED */

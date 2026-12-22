/* uw2_sea.h - first vertical slice of the sea: leaving port, sailing,
 * opening/hailing a port and returning to town.
 *
 * What is here (rules — from `notes/findings/port-screen.md` and
 * `Johanli_161226/.../game-details/at-sea.md`; [D] notes are doc-first,
 * not yet checked byte-by-byte against our MAIN.EXE):
 *   - fleet/ship/sailor/supplies come from OUR KOUKAI2.DAT slot;
 *   - position, heading, accumulators, type and flags — slot/fleet record fields;
 *   - wind/current — WINDCUR.DAT + the image's wind table (DS:0x08DA);
 *   - speed — the at-sea.md "Fleet speed" formula;
 *   - one tick = 20 minutes, movement once per tick, then `uw2_time_advance_tick`;
 *   - at midnight — food/water and rats/scurvy (simplified, [G] until checked);
 *   - watch/port discovery, hailing a port and entering it;
 *   - charting (`DS:0xF6C` = slot +0x144) around the fleet.
 *
 * This is NOT a second save: all state lives in the canonical slot. The map
 * window cache (`uw2_sea_view`) and loaded resources are temporary, outside the slot.
 */
#ifndef UW2_SEA_H_INCLUDED
#define UW2_SEA_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_seamap.h"

#define UW2_SEA_WORLD_W      2160u
#define UW2_SEA_WORLD_H      1080u
#define UW2_SEA_PART_W        720u
#define UW2_SEA_VIEW_TILES     24u
#define UW2_SEA_VIEW_PX         384   /* 24 * 16 */
#define UW2_SEA_TILE_PX         16u

/* Fleet sprites: second half of DATA1.011, 32 frames of 32x32. */
#define UW2_SEA_SHEET_HALF      16384u
#define UW2_SEA_SHIP_SPRITES    32u
#define UW2_SEA_SHIP_PX         32u
#define UW2_SEA_SHIP_PIXELS     (UW2_SEA_SHIP_PX * UW2_SEA_SHIP_PX)

/* Compasses: DATA1.014, 40x40, 4 planes; 8 directions + empty. */
#define UW2_SEA_DIAL_PX         40u
#define UW2_SEA_DIAL_BYTES      0x320u
#define UW2_SEA_DIAL_FIRST      0x490u
#define UW2_SEA_DIAL_CALM       0x1D90u
#define UW2_SEA_DIAL_DATA       (UW2_SEA_DIAL_CALM + UW2_SEA_DIAL_BYTES)

/* Slot (offsets within the KOUKAI2.DAT slot, not the file). */
#define UW2_SEA_OFS_PORT        0x0Au   /* 0xFF — fleet at sea               */
#define UW2_SEA_OFS_TICK        0x09u
#define UW2_SEA_OFS_WIND        0x0Du   /* DS:0x0E35: speed(0–7)|dir<<3       */
#define UW2_SEA_OFS_CURRENT     0x0Eu   /* DS:0x0E36                          */
#define UW2_SEA_OFS_CONDITIONS  0x0Fu   /* DS:0x0E37: weather/rats/scurvy     */
#define UW2_SEA_OFS_CHART       0x0144u /* DS:0xF6C, 540 bytes                */
#define UW2_SEA_OFS_ANCHOR      0x361u  /* DS:0x1189, bit 0x20 — anchor       */
#define UW2_SEA_OFS_VIEW_X      0x362u  /* DS:0x118A — left edge of view      */
#define UW2_SEA_OFS_VIEW_Y      0x364u  /* DS:0x118C — top edge of view       */
#define UW2_SEA_OFS_DISCOVERY   0x6E74u /* DS:0x7C9C — 100 discoveries of 7 B */
#define UW2_SEA_OFS_CHARTED     0x036Au /* DS:0x1192 — number of charted cells */
#define UW2_SEA_OFS_CHART_NEW   0x036Cu /* DS:0x1194 — cells not yet submitted */
#define UW2_SEA_OFS_DAYS        0x1D82u /* DS:0x2BAA — days at sea            */
#define UW2_SEA_OFS_RATION_W    0x1D83u /* DS:0x2BAB — water ration, %        */
#define UW2_SEA_OFS_RATION_F    0x1D84u /* DS:0x2BAC — food ration, %         */
#define UW2_SEA_OFS_FLEETS      0x1DE0u
#define UW2_SEA_FLEET_SIZE      0x85u
#define UW2_SEA_FLEET_SHIPS     0x2Bu
#define UW2_SEA_SHIP_SLOT       9u
#define UW2_SEA_FLEET_X         0x00u
#define UW2_SEA_FLEET_Y         0x02u
#define UW2_SEA_FLEET_TX        0x04u
#define UW2_SEA_FLEET_TY        0x06u
#define UW2_SEA_FLEET_ACC_X     0x18u
#define UW2_SEA_FLEET_ACC_Y     0x19u
#define UW2_SEA_FLEET_HEADING   0x1Au
#define UW2_SEA_FLEET_FLAGS     0x29u
#define UW2_SEA_SHIP_CREW       0u
#define UW2_SEA_SHIP_DURABILITY 2u
#define UW2_SEA_SHIP_MAX_DURABILITY 3u
#define UW2_SEA_SHIP_TACK       4u
#define UW2_SEA_SHIP_POWER      5u
#define UW2_SEA_SHIP_GUNS       6u
#define UW2_SEA_SHIP_INSTANCE   7u
#define UW2_SEA_SHIP_STATUS     8u
#define UW2_SEA_SHIP_ON         0x10u
#define UW2_SEA_SHIP_ON_MASK    0x30u
#define UW2_SEA_OFS_SAILOR      0x0612u
#define UW2_SEA_SAILOR_SIZE     0x2Au
#define UW2_SEA_SAILOR_FLEET    0x24u
#define UW2_SEA_SAILOR_DUTY     0x26u
#define UW2_SEA_SAILOR_LEAD     0x14u
#define UW2_SEA_SAILOR_SEA      0x15u
#define UW2_SEA_SAILOR_KNOW     0x16u
#define UW2_SEA_SAILOR_INT      0x17u
#define UW2_SEA_SAILOR_LUCK     0x1Bu
#define UW2_SEA_SAILOR_NAVLVL   0x1Cu
#define UW2_SEA_OFS_INSTANCE    0x47FCu
#define UW2_SEA_INSTANCE_SIZE   0x18u
#define UW2_SEA_INST_TYPE       0x11u
#define UW2_SEA_INST_RIG        0x12u   /* bit 0x10 — sailing ship; clear — oars */
#define UW2_SEA_INST_BUNKS      0x14u   /* word: bunk capacity */
#define UW2_SEA_OFS_MODEL       0x4E14u
#define UW2_SEA_MODEL_SIZE      0x0Cu
#define UW2_SEA_MODEL_DURABILITY 0x01u
#define UW2_SEA_MODEL_MINCREW   0x05u
#define UW2_SEA_MODEL_CAP       0x06u
#define UW2_SEA_MODEL_MAXGUNS   0x08u
#define UW2_SEA_MODEL_SAIL      0x09u
#define UW2_SEA_OFS_SUPPLY      0x423Eu
#define UW2_SEA_SUPPLY_SIZE     0x1Eu
#define UW2_SEA_SUP_WATER       0x00u
#define UW2_SEA_SUP_FOOD        0x02u
#define UW2_SEA_SUP_LUMBER      0x04u
#define UW2_SEA_SUP_SHOT        0x06u
#define UW2_SEA_SUP_LOOK        0x08u
#define UW2_SEA_SUP_NAV         0x09u
#define UW2_SEA_SUP_LOAD        0x0Au
#define UW2_SEA_SUP_GOODQ       0x0Cu
#define UW2_SEA_SUP_GOODS       0x16u
#define UW2_SEA_SUP_GOODS_N     5u
#define UW2_SEA_SUP_CAPTAIN     0x1Bu
#define UW2_SEA_SUP_HEALTH      0x1Cu
#define UW2_SEA_OFS_PORTS       0x4F40u
#define UW2_SEA_PORT_SIZE       20u
#define UW2_SEA_PORTS           130u
#define UW2_SEA_PORT_FLAGS      0x13u
#define UW2_SEA_PORT_KNOWN      0x10u
#define UW2_SEA_PORT_VISITED    0x40u
#define UW2_SEA_PORT_HIDDEN     0x20u
#define UW2_SEA_PORT_X          0x00u
#define UW2_SEA_PORT_Y          0x02u
#define UW2_SEA_OFS_ITEMS       0x1DC1u
#define UW2_SEA_ITEMS           20u
#define UW2_SEA_ITEM_TELESCOPE  0x18u
#define UW2_SEA_ITEM_CAT        0x19u
#define UW2_SEA_ITEM_RATPOISON  0x29u
#define UW2_SEA_ITEM_LIME       0x2Au
#define UW2_SEA_ITEM_BALM       0x2Bu
#define UW2_SEA_DISC_SIZE       7u

/* Weather (`DS:0x0E37`). */
#define UW2_SEA_WEATHER_MASK    0x0Fu
#define UW2_SEA_STORM           1u
#define UW2_SEA_CALM            2u
#define UW2_SEA_FOG             3u
#define UW2_SEA_RATS            0x10u
#define UW2_SEA_SCURVY          0x20u
#define UW2_SEA_WEATHER_PENDING 0x40u
#define UW2_SEA_WEATHER_FIRST   0x80u

/* WINDCUR.DAT. */
#define UW2_SEA_WINDCUR_SIZE    1350u
#define UW2_SEA_WINDCUR_WINTER  450u
#define UW2_SEA_WINDCUR_CURRENT 900u

/* Harbor Sail messages (MESSAGE.DAT). */
#define UW2_SEA_MSG_NO_NAV      57u
#define UW2_SEA_MSG_LONG        58u
#define UW2_SEA_MSG_NO_FOOD     59u
#define UW2_SEA_MSG_SHORT       60u
#define UW2_SEA_MSG_DAYS        61u

/* 0 — take the lower index (north); 8 — stopped. */
#define UW2_SEA_DIRS            8u
#define UW2_SEA_STOPPED         8u

/* Errors/no value. */
#define UW2_SEA_NO_PORT         0xFFFFFFFFu
#define UW2_SEA_NO_FLEET        0xFFFFFFFFu

typedef struct {
    int loaded;
    uw2_buf part[UW2_SM_PARTS];
    uw2_buf coast;
    uw2_buf hash;
    uw2_buf large;
    uw2_buf sheet;
    uint8_t *tiles;          /* 128 tiles 16x16 of 128 bytes each (first half of DATA1.011) */
    size_t tiles_size;
    uint8_t windcur[UW2_SEA_WINDCUR_SIZE];
    uint8_t wind_table[96];  /* DS:0x08DA: 8 rows × 8 types + tail 64..88 */
    uw2_buf dials;           /* DATA1.LZW 14: compasses 0x490 + 8*0x320 and empty */
    uint8_t templates[UW2_SM_TEMPLATES * UW2_SM_TEMPLATE_BYTES];
} uw2_sea_assets;

/* Cache of a 3×3 block window around the fleet. Not saved. */
typedef struct {
    int valid;
    unsigned part;
    unsigned top_row;
    unsigned top_col;
    unsigned tile_x;         /* window top-left in part tiles (0..696) */
    unsigned tile_y;         /* window top in part tiles (0..1056)     */
    uint8_t view[UW2_SM_VIEW_SIZE];
} uw2_sea_view;

typedef struct {
    unsigned day_changed;     /* 1 — midnight passed                        */
    unsigned weather_changed; /* 1 — weather/wind changed                   */
    unsigned discovered_port; /* discovered port number or UW2_SEA_NO_PORT  */
    unsigned near_port;       /* port near the fleet or UW2_SEA_NO_PORT     */
    unsigned near_fleet;      /* active NPC fleet nearby or UW2_SEA_NO_FLEET */
    unsigned game_end;        /* 1 — year byte went past 52                 */
    unsigned weather_pending; /* 1..3 — anomaly just started                */
    unsigned weather_announced; /* 1..3 — anomaly took effect              */
    unsigned weather_ended;   /* 1..3 — anomaly ended                       */
    unsigned weather_kind;    /* 0 — none, 1 storm, 2 calm, 3 fog           */
    uint8_t  conditions;      /* `DS:0x0E37` after the tick                 */
} uw2_sea_events;

/* Sea panel values (0xD3FC). Fields `tacking`/`power` are named by
 * the ship bytes' meaning: in the frame the Power label is over byte +0x04
 * (tacking), and Tacking over +0x05 (power). */
typedef struct {
    unsigned limiting_ship;  /* slot 0..9 or 0xFF */
    unsigned tacking;
    unsigned power;
    unsigned durability;
    unsigned draft;
    unsigned range;
    unsigned crew;
    unsigned health;
    unsigned water;
    unsigned food;
    unsigned lumber;
    unsigned shot;
} uw2_sea_panel;

/* Load everything needed for sailing from the game directory (DATA1.LZW,
 * WORLDMAP.LZW, WINDCUR.DAT) and the MAIN.EXE image (wind, map templates).
 * `image_path` may be NULL — then `<game_dir>/MAIN.EXE` is used. */
int uw2_sea_assets_load(uw2_sea_assets *out, const char *game_dir,
                        const char *image_path, uw2_err *err);
void uw2_sea_assets_free(uw2_sea_assets *a);

/* Values of the seven gauges, hold sums and the limiting ship (Fleet Info
 * score). Returns 0 only for NULL arguments. */
int uw2_sea_panel_metrics(const uint8_t *slot, unsigned hero,
                          const uw2_sea_assets *a, uw2_sea_panel *out);

/* Decode ship frame 0..31: colors — indices 0..7, keep=1 means
 * "keep the map pixel" (mask bit set). */
int uw2_sea_ship_sprite(const uw2_sea_assets *a, unsigned sprite,
                        uint8_t colors[UW2_SEA_SHIP_PIXELS],
                        uint8_t keep[UW2_SEA_SHIP_PIXELS]);

/* --- small slot state accessors ---------------------------------------- */

unsigned uw2_sea_port(const uint8_t *slot);
int uw2_sea_is_at_sea(const uint8_t *slot);
unsigned uw2_sea_wind(const uint8_t *slot);
unsigned uw2_sea_current(const uint8_t *slot);
unsigned uw2_sea_heading(const uint8_t *slot, unsigned hero);
unsigned uw2_sea_flagship_fleet(const uint8_t *slot, unsigned hero);
uint8_t *uw2_sea_fleet(uint8_t *slot, unsigned hero);
const uint8_t *uw2_sea_fleet_const(const uint8_t *slot, unsigned hero);
unsigned uw2_sea_fleet_x(const uint8_t *slot, unsigned hero);
unsigned uw2_sea_fleet_y(const uint8_t *slot, unsigned hero);
unsigned uw2_sea_view_x(const uint8_t *slot);
unsigned uw2_sea_view_y(const uint8_t *slot);
/* Position the 24x24 window so the fleet is in column/row 11 (new
 * start or recovery of an unsaved origin). */
void uw2_sea_recenter_view(uint8_t *slot, unsigned hero);
unsigned uw2_sea_days(const uint8_t *slot);
unsigned uw2_sea_has_item(const uint8_t *slot, unsigned item);

void uw2_sea_set_heading(uint8_t *slot, unsigned hero, unsigned heading);
void uw2_sea_set_anchor(uint8_t *slot, int anchored);

/* --- leaving port -------------------------------------------------------- */

/* Day forecast by water/food (excluding rations and +1 per ship). */
unsigned uw2_sea_departure_days(const uint8_t *slot, unsigned hero);
/* Harbor Sail message: 57, 58, 59, 60, 61. */
unsigned uw2_sea_departure_message(const uint8_t *slot, unsigned hero);

/* Depart from port. Returns 0 if 57/59 (cannot leave).
 * Changes ONLY our slot: port 0xFF, days 0, heading 8, anchor raised,
 * one pass of food and water. Region wind/current come from WINDCUR. */
int uw2_sea_depart(uint8_t *slot, unsigned hero, const uw2_sea_assets *a,
                   uint32_t *rng, unsigned *message);

/* --- speed and movement -------------------------------------------------- */

/* Fleet speed in half-knots (0..40) for direction `heading` (0..7).
 * Wind/current — from slot bytes. Returns 0 for a stopped fleet. */
unsigned uw2_sea_speed(const uint8_t *slot, unsigned hero,
                       const uw2_sea_assets *a, unsigned heading);

/* Recompute region wind/current. `reroll != 0` — daily wind
 * variation (the original's 4-hour recompute); current does not change. */
void uw2_sea_update_region(uint8_t *slot, unsigned hero,
                           const uw2_sea_assets *a, uint32_t *rng, int reroll);

/* One tick (20 minutes): wind → movement → time → midnight → view → watch →
 * nearby port. Returns 1 on success. */
int uw2_sea_tick(uint8_t *slot, unsigned hero, const uw2_sea_assets *a,
                 uw2_sea_view *view, uint32_t *rng, uw2_sea_events *ev);

/* --- map/watch/port ------------------------------------------------------ */

int uw2_sea_view_update(uw2_sea_view *v, const uw2_sea_assets *a,
                        const uint8_t *slot, unsigned x, unsigned y);
/* World tile (x,y) in the window cache; -1 if outside the window/not built. */
int uw2_sea_tile_at(const uw2_sea_view *v, unsigned x, unsigned y);
/* 6×6 world sample around the defending fleet's cell (center = x,y):
 * 1 — land/map edge, 0 — sea. Used by `uw2_nbdata` as the battle map source. */
int uw2_sea_battle_sample(const uw2_sea_assets *a, const uint8_t *slot,
                          unsigned center_x, unsigned center_y,
                          uint8_t sample[36]);
/* Passability of a 2×2 block for its top-left cell (x,y). */
int uw2_sea_passable(uw2_sea_view *v, const uw2_sea_assets *a,
                     const uint8_t *slot, unsigned x, unsigned y);

unsigned uw2_sea_lookout(const uint8_t *slot, unsigned hero);
unsigned uw2_sea_best_intuition(const uint8_t *slot, unsigned hero);

/* Discover ports around the fleet (current tick's watch). Returns the
 * discovered port number or UW2_SEA_NO_PORT. */
unsigned uw2_sea_lookout_scan(uint8_t *slot, unsigned hero,
                              const uw2_sea_assets *a, uint32_t *rng);

/* Chart a 3×3 block around the fleet's cell. Returns the number of newly
 * charted cells. */
unsigned uw2_sea_chart_around(uint8_t *slot, unsigned x, unsigned y);

/* A port that is known and lies in one of the 12 cells adjacent to the
 * fleet's 2×2 block (corners do not count). UW2_SEA_NO_PORT — none. */
unsigned uw2_sea_near_port(const uint8_t *slot, unsigned hero);

/* Enter port: set slot port, flags 0x50, clear weather/disease, set
 * anchor. Returns 1. Does not change fleet coordinates/view. */
int uw2_sea_enter_port(uint8_t *slot, unsigned hero, unsigned port);

#endif /* UW2_SEA_H_INCLUDED */

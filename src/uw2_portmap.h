/* uw2_portmap.h - port map: tiles, 96x96 map, passability thresholds, entrances.
 *
 * What is reconstructed here (addresses — offsets in the IMAGE; Ghidra = image + 0x10000,
 * file = image + 0x5600; in JohanLi's texts the addresses are FILE addresses: image = file - 0x5600).
 * Analysis: notes/findings/port-screen.md.
 *
 * DATA (survey `work\port\archdump.exe uw2_orig\PORTCHIP.LZW --list`):
 *
 *   PORTCHIP.LZW — 14 entries (0..13): EVEN (0,2,…,12) = tile sheet
 *      **30,720 B** = **240 tiles of 128 B**; ODD (1,3,…,13) = **4 bytes**
 *      each of passability thresholds. Seven sets — exactly as many as
 *      different values in `CHIP_NO.DAT` (0..6: 18/15/18/38/4/2/5
 *      ports). Set index for a port: `PORTCHIP[2 × CHIP_NO[port]]`
 *      (`0x87CC`) and `PORTCHIP[2 × CHIP_NO[port] + 1]` (`0x87E0`).
 *
 *   PORTMAP.LZW — 101 entries (0..100), each **9,216 B** = **96 × 96**
 *      byte tile indices into the sheet; coordinates are valid `0..94`, the maximum
 *      index — 239 (checked on entry 0: 219 distinct, max 239).
 *      Entry 100 — the common town of all 30 supply ports (port >= 100).
 *
 *   CHIP_NO.DAT — 100 B, one byte per normal port (0..99) = set number.
 *
 *   ZA_DAT.DAT — 101 entries of **24 B** = 12 pairs of building entrance coordinates;
 *      pair #3 (`+6`) — Harbor; in entry 100 only it is non-empty: (62, 54).
 *
 * TILE FORMAT (blitter `0x2111`): 16 × 16, 4 planes, **32 B per plane**
 *   consecutively: byte = `plane*32 + row*2 + (pixel >> 3)`, most significant bit —
 *   left pixel. The blitter reads 32 B (`movsw` × 16) and advances the screen by 80 B
 *   per row; tile offset in the sheet — `shl dx,7` = **number × 128** (`0x5C78`).
 *
 * PASSABILITY (`0x5DE0`, thresholds in `DS:0xC1BC..0xC1BF` = a,b,c,d):
 *
 *     step allowed if  left < c  and  (right < b  or  c <= right < d)
 *
 *   where `left = map[(y+1)*96 + x]`, `right = map[(y+1)*96 + x + 1]` are the two tiles
 *   UNDER THE FEET of the 2×2 sprite. Checking entry 100 with the thresholds of set 3
 *   (`00 16 1A 1F`) gives **4,242** positions, and that is exactly ONE connected area
 *   from the harbor (62,54) with rows 14..94 — the numbers from the research
 *   (`game-details/ports.md` §"Supply-port town": "All 4,242 such positions form
 *   one area … the highest row that can be stood on … is y = 14").
 *
 * ENTERING THE TOWN (`0x8B01`): a 23 × 23 tile window is placed from the harbor:
 *   `left = harbor_x - 12`, `top = harbor_y - 13`, both clamped to `0..0x48` (72);
 *   the player inside the window — `(harbor_x - left, harbor_y - top + 1)`.
 *
 * The module has no SDL: it holds data; drawing is a separate layer.
 */
#ifndef UW2_PORTMAP_H_INCLUDED
#define UW2_PORTMAP_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"

/* Tile: 16x16, 4 planes, 32 B per plane. */
#define UW2_PM_TILE_W        16u
#define UW2_PM_TILE_H        16u
#define UW2_PM_TILE_PLANE    32u
#define UW2_PM_TILE_BYTES    128u
#define UW2_PM_TILES         240u
#define UW2_PM_SHEET_BYTES   30720u

/* Map: 96 x 96 byte indices, coordinates valid 0..94. */
#define UW2_PM_MAP_STRIDE    96u
#define UW2_PM_MAP_BYTES     9216u
#define UW2_PM_MAP_VALID     95u

/* Archives and entries. */
#define UW2_PM_ARCH_CHIP     0u     /* PORTCHIP.LZW */
#define UW2_PM_ARCH_MAP      1u     /* PORTMAP.LZW */
#define UW2_PM_TILESETS      7u     /* PORTCHIP: 14 entries = 7 sets */
#define UW2_PM_PORTS         100u   /* CHIP_NO.DAT: 100 normal ports */
#define UW2_PM_SUPPLY_FIRST  100u   /* ports 100..129 — supply */
#define UW2_PM_SUPPLY_SET    3u     /* their set: PORTCHIP 6 and 7 */
#define UW2_PM_MAP_SUPPLY    100u   /* their map: PORTMAP 100 */

/* ZA_DAT.DAT: 101 entries of 24 B = 12 coordinate pairs. */
#define UW2_PM_ZA_BYTES      24u
#define UW2_PM_ZA_PAIRS      12u
#define UW2_PM_ZA_COUNT      101u
#define UW2_PM_ZA_HARBOR     3u     /* pair +6 — Harbor (building 3) */

/* View window and town entry (`0x8B01`). */
#define UW2_PM_VIEW_TILES    23u
#define UW2_PM_VIEW_X        96    /* view on screen: x = 96 (`(2*col+12)*8`) */
#define UW2_PM_VIEW_Y        8     /* y = 8 (`row*16 + 8`, `0x5CCF`) */
#define UW2_PM_VIEW_DX       12u    /* left = harbor_x - 12 */
#define UW2_PM_VIEW_DY       13u    /* top  = harbor_y - 13 */
#define UW2_PM_VIEW_MAX      0x48u  /* clamp 72 (= 96 - 24) */
#define UW2_PM_VIEW_PX       (UW2_PM_VIEW_TILES * UW2_PM_TILE_W)   /* 368 */

typedef struct {
    uint8_t  sheet[UW2_PM_SHEET_BYTES];  /* tile sheet of the set */
    uint8_t  thresholds[4];              /* a, b, c, d — passability */
    uint8_t  map[UW2_PM_MAP_BYTES];      /* 96x96 map */
    uint16_t port;                       /* port number (as in DS:0x0E32) */
    unsigned tileset;                    /* set number (0..6) */
    unsigned map_record;                 /* PORTMAP entry */
} uw2_portmap;

typedef struct {
    uint8_t rec[UW2_PM_ZA_COUNT][UW2_PM_ZA_BYTES];
} uw2_portmap_za;

/* Load everything for the port: `dir` — directory with the game files (e.g. `uw2_orig`).
 * For port >= 100 the common set 3 and map 100 are used (as in `0x88D3`). */
int uw2_portmap_load(const char *dir, unsigned port, uw2_portmap *out, uw2_err *err);

/* Set number for the port: `CHIP_NO[port]`, for supply ports — 3. */
int uw2_portmap_tileset_of(const char *dir, unsigned port, unsigned *tileset,
                           uw2_err *err);

/* Tile index in a map cell (0 — out of bounds). */
uint8_t uw2_portmap_tile(const uw2_portmap *pm, unsigned col, unsigned row);

/* Tile pixel color (0..15): plane*32 + row*2 + (px>>3). */
uint8_t uw2_portmap_tile_pixel(const uw2_portmap *pm, unsigned tile, unsigned px,
                               unsigned py);

/* How many tile pixels are non-zero (check "sheet is not empty"). */
unsigned uw2_portmap_tile_ink(const uw2_portmap *pm, unsigned tile);

/* Passability of position (x, y) — top-left corner of the 2×2 sprite (`0x5DE0`). */
int uw2_portmap_walkable(const uw2_portmap *pm, unsigned x, unsigned y);

/* How many map positions are passable (x, y in 0..94). */
unsigned uw2_portmap_walkable_count(const uw2_portmap *pm);

/* Size of the connected area of passable positions from (x, y). */
unsigned uw2_portmap_walkable_area(const uw2_portmap *pm, unsigned x, unsigned y);

/* View window from the harbor (`0x8B01`): left = x-12, top = y-13, both 0..0x48. */
void uw2_portmap_view_origin(unsigned harbor_x, unsigned harbor_y, unsigned *left,
                             unsigned *top);

/* Draw the 23×23 tile view into an INDEX canvas: map cell (col,row) —
 * tile `map[(top+row)*96 + left+col]`, on screen at (UW2_PM_VIEW_X, UW2_PM_VIEW_Y)
 * with a 16 px step (as `0x5CBE`: y = row*16+8, x = (col*2+12)*8).
 * Returns the number of tiles drawn (0 — did not fit in the canvas). */
unsigned uw2_portmap_draw_view(uint8_t *canvas, int canvas_w, int canvas_h,
                               const uw2_portmap *pm, unsigned left, unsigned top);

/* --- player and walking (`0xB9E8` + scrolling `0xBC82`) -------------------- */

/* State as in the game: window edge on the map (`DS:0x0E38/0x0E3A`) and the
 * player position INSIDE the window 0..22 (`DS:0x0E3C/0x0E3E`); the player occupies 2×2 tiles. */
typedef struct {
    unsigned left;
    unsigned top;
    unsigned x;
    unsigned y;
    unsigned facing;    /* 0 up, 1 right, 2 down, 3 left */
} uw2_pm_player;

/* Set the player by town entry (`0x8B75`): window from the harbor (-12/-13),
 * player in the window = (harbor − window) in x and +1 in y. */
void uw2_pm_player_init(uw2_pm_player *p, unsigned harbor_x, unsigned harbor_y);

/* One step (`0xB9E8`): direction 0 up, 1 right, 2 down, 3 left.
 * A step is allowed if the cell UNDER THE FEET is passable; otherwise a sideways
 * detour is searched (sides `(dy,dx)` and `(-dy,-dx)`, `k = 1..19`) and ONE step is made
 * to the side of the nearer detour (on a tie — to the second side). After the step the window
 * scrolls so the player stays within 4..18 (`0xBC82`).
 * Returns 1 if the player moved, 0 if he stayed (only turned). */
int uw2_portmap_step(const uw2_portmap *pm, uw2_pm_player *p, unsigned dir);

/* Player position on the map (2×2: top-left tile). */
void uw2_pm_player_map(const uw2_pm_player *p, unsigned *mx, unsigned *my);

/* --- citizens in the player's path (`0xB9E8`, steps 2–5 + counter `DS:0x8EE8`) --- */

/* "Someone nearby" check: own copy of `0x5EAF` with `self = -1`. Returns 0 —
 * nobody, otherwise "who" (1..8: slot + 1, 7 for the guard). */
typedef unsigned (*uw2_pm_near_fn)(void *ctx, unsigned x, unsigned y);

/* How many moves must pass between citizens' lines: `cmp byte [8EE8h],0Ah`
 * (`0xB9E8`); entering the town sets the counter to 10 (`0x8B98`). */
#define UW2_PM_TALK_MAX      10u

typedef struct {
    uw2_pm_near_fn near;          /* NULL — no citizens (old behavior) */
    void          *ctx;           /* passed to near (usually uw2_citizens) */
    unsigned       talk_counter;  /* `DS:0x8EE8` 0..10; entering the town sets 10 */
    unsigned       talked_who;    /* "who" when showing a line (0 — nobody spoke) */
} uw2_pm_people;

/* Player step with citizens — exactly `0xB9E8` (see `notes/findings/citizens.md` §8):
 *  1. outside the window 0..22 — turn only;
 *  2. `0x5EAF` at the NEW cell: if someone is nearby AND counter >= 10 — a line,
 *     counter = 0, the player does NOT move and does NOT turn (returns 2);
 *  3. otherwise counter++ (up to 10);
 *  4. the step is allowed if the cell is passable AND nobody is nearby (`0x5EAF` = 0);
 *  5. sideways detour — the same pair of conditions at each `k` and at the "next" cell;
 *  6. turn according to the actual step.
 * Returns 0 — did not move, 1 — moved, 2 — showed a line. */
int uw2_portmap_step_people(const uw2_portmap *pm, uw2_pm_player *p, unsigned dir,
                            uw2_pm_people *people);

/* ZA_DAT.DAT: loading and a building entrance coordinate pair. */
int uw2_portmap_za_load(const char *dir, uw2_portmap_za *out, uw2_err *err);
int uw2_portmap_za_point(const uw2_portmap_za *za, unsigned port, unsigned index,
                         unsigned *x, unsigned *y);

/* ---------------------------------------------- building entry (session 12) */

/* Building dispatcher: `0x5D7E` (image) gives the number of the building the player STANDS
 * on, or -1: compares `[0x0A60 + 2i]`/`[0x0A61 + 2i]` (i.e. ZA_DAT, pairs
 * (x,y) of 2 bytes, buildings `0x0C`) with `[0x0E38]+[0x0E3C]` and `[0x0E3A]+[0x0E3E]`.
 * `& $PY tools\vmdump.py --exe uw2_orig\MAIN.EXE --start 0x5D7E --end 0x5DC9` */
#define UW2_PM_BUILDINGS     12u
int uw2_portmap_building_at(const uw2_portmap_za *za, unsigned port,
                            unsigned map_x, unsigned map_y);

/* Building names 0..11 (research `game-details/buildings.md`; the order is verified against
 * the schedule from the code — 12/12). */
const char *uw2_portmap_building_name(unsigned building);

/* Is the building open at tick `tick` (0..71; hour = tick/3, minutes = (tick%3)*20).
 * The schedule is taken from the dispatcher stubs `0x1B330` (table `0x1B372`,
 * targets — offsets in SEG1), two comparisons `cmp byte [737h],N` per type:
 *   0,2,5,6,8  0x0C <= t < 0x3C          4:00–20:00
 *   1          t < 0x0C or t >= 0x18    8:00–4:00 (closed 4:00–8:00)
 *   3,4,7      always                    24 hours
 *   9          (0x06<=t<0x09) or (0x18<=t<0x3C)   2:00–3:00 and 8:00–20:00
 *   10         t >= 0x0C                 4:00–24:00
 *   11         t >= 0x30                 16:00–24:00
 * All 12 rows matched the research table (see `notes/findings/port-screen.md` §13). */
int uw2_portmap_building_open(unsigned building, unsigned tick);

/* The "closed" message and its window (`0x1B203`): style-0 frame at column 28,
 * row 48, width 20 columns and height 48, text — message 765. */
#define UW2_PM_CLOSED_MESSAGE 765u
#define UW2_PM_CLOSED_COL     28u
#define UW2_PM_CLOSED_Y       48u
#define UW2_PM_CLOSED_W       20u
#define UW2_PM_CLOSED_H       48u
#define UW2_PM_CLOSED_TEXT_COL 30u
#define UW2_PM_CLOSED_TEXT_Y   64u

#endif /* UW2_PORTMAP_H_INCLUDED */

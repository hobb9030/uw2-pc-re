/* uw2_world.h - world template of a new game: archive entry 15 of DATA1.LZW.
 *
 * What this is (established in session 10, notes/findings/new-game.md §12):
 *
 *   `0x16496` (new game init) calls `0x15D4E` (hero and fleet record),
 *   sets the player flag in the fleet record (`or byte [bx+0x29],1`), rolls
 *   `Luck = random(0x65)` (`lcall 0:4B98h`), takes the port from the fleet record
 *   (`+0x26`), marks it known and visited (`or byte [bx+0x13],0x50`
 *   after `lcall 0:59EEh`), then with four helpers (`0x163A2`, `0x16438`,
 *   `0x16368`, `0x1630A`) expands the world and zeroes/fills a block of
 *   `0x300` bytes in the segment from `[0xE12]`.
 *
 *   The world itself is not the file `DATA1.015` (it should not even be in the dump): it is ENTRY 15
 *   of the `DATA1.LZW` archive. Verified: it unpacks to 31,177 B, and all offsets
 *   that the research and the code name match up:
 *
 *     `+0x05`   Scroll Range of the new game = 6
 *     `+0x0144` bitmap of charted cells — in the template it is ALL ZEROS
 *     `+0x036E` ten word pairs — cells of active events (10 events)
 *     `+0x0396` types of those ten events
 *     `+0x0612` sailors: 120 records of 42 B
 *     `+0x1DE0` fleets: 70 records of 0x85 B
 *     `+0x4F40` ports: 130 records of 20 B, flags — byte `+0x13`
 *              (bit `0x10` — known, `0x40` — visited; on entering a port
 *              `0x50` is set, see `0x20F9D`)
 *
 *   In the template 19 ports are known and 11 are visited — exactly those listed
 *   by the research (`game-details/at-sea.md` §"Known and visited ports"), and all six
 *   hero starting ports are among the visited ones, so `or 0x50` in `0x16496`
 *   changes nothing for them.
 *
 * The boundaries of the map block are now known precisely: `0x1630A` zeroes exactly
 * `0x21C` = 540 B (`cmp dx,0x21C`), and in the template these 540 B (`+0x0144…+0x0360`)
 * are entirely zero; byte `0x0361 = 0x20` is already the next field.
 *
 * Module without SDL: works on the archive entry buffer.
 */
#ifndef UW2_WORLD_H_INCLUDED
#define UW2_WORLD_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"

/* Archive entry of `DATA1.LZW` with the world template and its unpacked size. */
#define UW2_WORLD_ARCH_RECORD   15u
#define UW2_WORLD_SIZE          31177u

/* Offsets within the entry (all verified on our file). */
#define UW2_WORLD_OFS_SCROLL    0x05u
#define UW2_WORLD_OFS_CHART     0x0144u
#define UW2_WORLD_OFS_EVENTS    0x036Eu
#define UW2_WORLD_OFS_EV_TYPES  0x0396u
#define UW2_WORLD_OFS_SAILORS   0x0612u
#define UW2_WORLD_OFS_FLEETS    0x1DE0u
#define UW2_WORLD_OFS_PORTS     0x4F40u

/* Record sizes and counts. */
/* Bitmap of charted cells: 540 B (`cmp dx,0x21C` in `0x1630A` — that is how many bytes
 * the new game zeroes) = 45 rows of 12 B each; cell (col, row) — bit
 * `0x80 >> (col & 7)` in byte `(col >> 3) + row * 12` (`0x16347`). In the template
 * all 540 B are zero — "the map is empty". */
#define UW2_WORLD_CHART_BYTES   0x21Cu
#define UW2_WORLD_CHART_ROW_BYTES 12u
#define UW2_WORLD_CHART_ROWS    45u

/* Rectangle opened by the new game (`0x16322`: `di = 8`,
 * `bx = 4`, loops until `di <= 0x11` and `bx <= 0x10`): columns 4..16, rows 8..17 —
 * 130 cells, and `inc word [0x1192]` counts the same. */
#define UW2_WORLD_START_COL0    4u
#define UW2_WORLD_START_COL1    0x10u
#define UW2_WORLD_START_ROW0    8u
#define UW2_WORLD_START_ROW1    0x11u
#define UW2_WORLD_START_CELLS   130u

/* Sea window (`0x16438`): start = fleet position - 11, X clamped to its own band
 * of 720 (`[band, band + 0x2B8]`), Y — 0..0x420. */
#define UW2_WORLD_WINDOW_BAND   0x2D0u
#define UW2_WORLD_WINDOW_SPAN   0x2B8u
#define UW2_WORLD_WINDOW_DX     11u
#define UW2_WORLD_WINDOW_MAX_Y  0x420u
#define UW2_WORLD_EVENT_COUNT   10u
#define UW2_WORLD_SAILOR_BYTES  42u
#define UW2_WORLD_SAILOR_COUNT  120u
#define UW2_WORLD_FLEET_BYTES   0x85u
#define UW2_WORLD_FLEET_COUNT   70u
#define UW2_WORLD_PORT_BYTES    20u
#define UW2_WORLD_PORT_COUNT    130u

/* Flags byte of the port record. */
#define UW2_WORLD_PORT_FLAGS    0x13u
#define UW2_WORLD_PORT_KNOWN    0x10u
#define UW2_WORLD_PORT_VISITED  0x40u
#define UW2_WORLD_PORT_ENTERED  0x50u   /* `or byte [bx+0x13],50h` — entering a port */

/* Offset of the current port in the fleet record (`al = [bx+26h]` in 0x164BC). */
#define UW2_WORLD_FLEET_PORT    0x26u

typedef struct {
    uint8_t *data;      /* copy of the unpacked entry */
    size_t   size;
} uw2_world;

/* Parse the unpacked entry (checks the size — see UW2_WORLD_SIZE). */
int uw2_world_load_record(const uint8_t *record, size_t size, uw2_world *out,
                          uw2_err *err);

/* Read entry 15 from the `DATA1.LZW` archive (via uw2_arch). */
int uw2_world_load(const char *archive_path, uw2_world *out, uw2_err *err);

void uw2_world_free(uw2_world *w);

/* Scroll Range of the new game — byte `+0x05` (6 in the template). */
unsigned uw2_world_scroll_range(const uw2_world *w);

/* Bitmap of charted cells: pointer and length (may be NULL). */
const uint8_t *uw2_world_chart(const uw2_world *w, size_t *len);

/* Cells of the ten active events (`+0x036E`, word pairs) and their types (`+0x0396`).
 * Returns 1 if the event is within the entry bounds. */
int uw2_world_event(const uw2_world *w, unsigned index, uint16_t *x, uint16_t *y,
                    uint8_t *type);

/* --- map of marked cells (`0x1630A`) ------------------------------- */

/* Cell bit (col, row): 1 — charted. Out of bounds — 0. */
int uw2_world_chart_bit(const uw2_world *w, unsigned col, unsigned row);

/* Open a cell (set the bit). Returns 1 if the bit was clear. */
int uw2_world_chart_open_cell(uw2_world *w, unsigned col, unsigned row);

/* How many cells are charted (bits in 540 B). */
unsigned uw2_world_chart_count(const uw2_world *w);

/* New game start as in `0x1630A`: clear the map and open the rectangle
 * columns 4..16 × rows 8..17. Returns the number of opened cells (130). */
unsigned uw2_world_chart_open_start(uw2_world *w);

/* --- sea window (`0x16438`) --------------------------------------------- */

/* Window start from the fleet position: `x = fleet_x - 11` within its own band of 720
 * (`[band, band + 0x2B8]`), `y = fleet_y - 11` within `0..0x420`. */
void uw2_world_window_origin(unsigned fleet_x, unsigned fleet_y, unsigned *win_x,
                             unsigned *win_y);

/* Port flags (byte `+0x13`): 1 — read. */
int uw2_world_port_flags(const uw2_world *w, unsigned port, uint8_t *flags);

/* Mark the port as known and visited — exactly `or byte [bx+0x13],50h`
 * (`0x164C9`). Returns 1 if the flags byte changed. */
int uw2_world_port_mark_entered(uw2_world *w, unsigned port);

/* How many ports have ANY of the bits in `mask` (for verification: known 19, visited 11). */
unsigned uw2_world_port_count(const uw2_world *w, uint8_t mask);

/* Current port of the fleet from the fleet record in the TEMPLATE (0x85 B per record). */
int uw2_world_fleet_port(const uw2_world *w, unsigned fleet, uint8_t *port);

/* Hero starting port — from the IMAGE: hero record `+0x24` gives the fleet index,
 * fleet record `+0x26` — the port number (`0x164BC`: `al = [bx+26h]`).
 * For the six heroes these are Lisbon 0, Seville 1, London 29, Amsterdam 33,
 * Genoa 8, Istanbul 2. */
int uw2_world_start_port(const uint8_t *image, size_t size, unsigned hero,
                         unsigned *port, uw2_err *err);

#endif /* UW2_WORLD_H_INCLUDED */

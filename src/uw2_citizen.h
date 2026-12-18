/* uw2_citizen.h - CITIZENS on the city streets: state, spawn, walking, frames.
 *
 * Second step of `CHAR.LZW` (session 13): the frame layout was derived in session 12
 * (`port/uw2_char.h`, `notes/findings/char-sprites.md`), here it is BEHAVIOR.
 * Report with commands: `notes/findings/citizens.md`. Addresses are offsets in the IMAGE;
 * in JohanLi's research they are FILE addresses (`image = file - 0x5600`).
 *
 * WHAT THE CODE SAYS (`& $PY tools\vmdump.py --exe uw2_orig\MAIN.EXE --start A --end B`):
 *
 *   `0x89E2` (file 0xDFE2) SPAWN: four walkers into slots 0..3 and four
 *       stationary ones into slots 4..7 from `ZA_DAT` pairs at `DS:0x0A60`. Pairs are taken
 *       with indices 0,1,2,4 (at `si == 3` the counter `di` is incremented — pair 3,
 *       HARBOR, is skipped). Walker `si` stands at (entrance − 2, entrance + 1) and
 *       faces DOWN (frame-direction 2); stationary `si + 4` — at
 *       (entrance + 2, entrance + 1) with type `si`. At `si == 2` (Shipyard) the walker stands
 *       ON the entrance itself (no −2/+1), and slot 6 (guard position) is disabled:
 *       `x = 0xFF`.
 *       TAIL `0x8A70`: BLOCKADE GUARD — if it is day (`0x5E9A`), the port's nation
 *       (`[port+0x13] & 7`) < 6, the nation record has bit `0x10` for the hero's nation
 *       (`[hero+0x29] & 0xF`), and the player stands exactly below the Harbor entrance
 *       (x = harbor.x, y = harbor.y + 1) — slots 4,5,6 are replaced with guards
 *       (type 2) in a wedge: (harbor − 2, + 2), (harbor, + 3), (harbor + 2, + 2).
 *
 *   `0x5FA6` (file 0xB5A6) STEP, called EVERY city frame (`0x20D51`
 *       in the `0x20BDC` loop, and by the building dispatcher `0x1B751` with `ax = -1`):
 *         `call 0x5E9A` — NIGHT? then only RESPAWN (`call 0x89E2`) and
 *         return: at night citizens are NOT drawn and NOT moved, and no random numbers are
 *         taken (the former `[G]` "night frames 0xB5B8" is the FILE address
 *         `0xB5B8` = image `0x5FB8` = the `call 0x89E2` itself in the night branch);
 *         during the day: first STATIONARY 4..7 (frame `random(2) + 2*(type + 12)`),
 *         then WALKERS 0..3.
 *
 *   `0x5E9A` DAY: `0x0C <= [0x737] < 0x3C` (time-of-day tick: 4:00–20:00).
 *   `0x5F7E` ON SCREEN: `left <= x < left+0x17` and `top <= y < top+0x17`.
 *   `0x5EAF` SOMEONE NEARBY: |dx| <= 1 and |dy| <= 1 to another citizen
 *            (the player — when `self != -1`); returns 0 for "nobody", otherwise
 *            slot + 1 (7 for a guard); at NIGHT always 0.
 *   `0x4B66`+`0x4B98` PRNG and `random(n)`: state 32 bits `[0xC1CC]:[0xC1CE]`,
 *            `state = state * 0x41C64E6D + 0x3039`,
 *            `number = (state >> 16) & 0x7FFF`, `random(n) = number % n`;
 *            at `n == 0` no number is taken and 0 is returned.
 *   `0x6008` WALKER: `random(10)`: 0 (10 %) → new side `random(4)`,
 *            otherwise the side from the state; `random(3)`: 0 (1/3) → attempt a step.
 *            The step is blocked by: `0x5EAF`, the edge `0x5E` (94), an impassable cell
 *            (`0x5E53` = the same rule `0x5DE0` as for the player).
 *            Step succeeded — state = new cell, frame-direction = side;
 *            blocked — state stays, turn
 *            `(random(3) + side − 1) & 3`.
 *
 * FRAMES (record 6 `CHAR.LZW`, 24 frames of 640 B; in the game buffer it lies from
 * 0x1400 = 8 frames after the hero, so the numbers in the code are 8 higher):
 *   walker:      `2*(4*(slot&1) + side) + (x + y even ? 1 : 0)`   0..15
 *   stationary:  `16 + 2*type + random(2)`                        16..23
 * Verified against the research (`game-details/townspeople.md`): the same formulas.
 */
#ifndef UW2_CITIZEN_H_INCLUDED
#define UW2_CITIZEN_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_portmap.h"

/* Eight citizens: 0..3 walkers, 4..7 stationary (`DS:0x0E40 + 3i`). */
#define UW2_CIT_COUNT        8u
#define UW2_CIT_WALKERS      4u
#define UW2_CIT_FIXED_AT     4u
#define UW2_CIT_RECORD_BYTES 3u          /* x, y, frame/direction/type */
#define UW2_CIT_INACTIVE     0xFFu       /* this is how the guard slot is disabled */

/* Record 6 `CHAR.LZW` = 24 frames of 640 B (in the game buffer — from offset 0x1400). */
#define UW2_CIT_FRAMES       24u
#define UW2_CIT_FRAME_BYTES  640u

/* Day: `0x5E9A` — `0x0C <= tick < 0x3C`. */
#define UW2_CIT_DAY_FROM     0x0Cu
#define UW2_CIT_DAY_TO       0x3Cu

/* View: `0x5F7E` — a 23x23 window from the top-left corner of the frame. */
#define UW2_CIT_VIEW_TILES   UW2_PM_VIEW_TILES

/* The plaza edge beyond which one may not step (`0x60FA`: `cmp [bp-0xa],0x5E`). */
#define UW2_CIT_EDGE         0x5Eu

/* City loop pass: 8 timer ticks with Graphics Delay (4 without it),
 * INT 08h — 18.2 Hz, so ~440 ms per citizen frame (loop `0x20BDC`). */
#define UW2_CIT_PASS_MS      440u

/* PRNG (`0x4B66`): constants and mask — from the code bytes. */
#define UW2_CIT_RNG_MUL      0x41C64E6Du
#define UW2_CIT_RNG_ADD      0x3039u
#define UW2_CIT_RNG_MASK     0x7FFFu

/* Direction/side: 0 up, 1 right, 2 down, 3 left. */
typedef struct {
    uint8_t x;      /* +0x00: map cell, 0xFF — slot disabled */
    uint8_t y;      /* +0x01: map cell */
    uint8_t frame;  /* +0x02: walkers — side 0..3, stationary — type 0..3 */
} uw2_cit_actor;

/* What to draw in this frame (order = code order: 4..7, then 0..3). */
typedef struct {
    unsigned slot;   /* 0..7 */
    unsigned frame;  /* frame number in record 6 `CHAR.LZW` (0..23) */
    unsigned x;      /* map cell (top-left corner of the 2x2) */
    unsigned y;
} uw2_cit_sprite;

typedef struct {
    uw2_cit_actor  actor[UW2_CIT_COUNT];
    uw2_cit_sprite draw[UW2_CIT_COUNT];
    unsigned       drawn;      /* how many sprites are in `draw` (0 — night/nobody) */
    uint32_t       rng;        /* PRNG state (32 bits, as [0xC1CC]) */
    unsigned       rng_draws;  /* how many numbers were taken in a run — for checks */
} uw2_citizens;

/* Blockade guard (`0x8A70`): data that is not in the city itself. */
typedef struct {
    int      have;          /* 0 — no data (do not place the guard) */
    unsigned port_nation;   /* `[port record + 0x13] & 7` */
    unsigned hero_nation;   /* `[hero record + 0x29] & 0xF` */
    unsigned blockade;      /* 1 — the hero's nation has bit 0x10 in the port's nation record */
} uw2_cit_guard;

/* Reset to the state as at game start: everything zero, PRNG not seeded. */
void uw2_cit_reset(uw2_citizens *c);

/* `0x4B66` + `0x4B98`: the game's `random(n)` (0 at `n == 0`, without consuming a number). */
uint16_t uw2_cit_random(uw2_citizens *c, uint16_t bound);

/* `0x5E9A`: 1 — day (`0x0C <= tick < 0x3C`), 0 — night. */
int uw2_cit_daytime(unsigned tick);

/* `0x5F7E`: 1 — citizen is outside the view window. */
int uw2_cit_offscreen(unsigned x, unsigned y, unsigned left, unsigned top);

/* `0x5EAF`: 0 — nobody nearby; otherwise slot + 1 (7 for a guard). `self == -1`
 * (how the building dispatcher calls it) — do not check the player. */
unsigned uw2_cit_near(const uw2_citizens *c, const uw2_pm_player *player, int self,
                      unsigned x, unsigned y, unsigned tick);

/* `0x89E2`: spawn all eight (`player` is needed for the "below the Harbor" check,
 * `guard` may be NULL). `za_port` — `ZA_DAT` record (already clamped to 100). */
void uw2_cit_spawn(uw2_citizens *c, const uw2_portmap_za *za, unsigned za_port,
                   const uw2_pm_player *player, unsigned tick,
                   const uw2_cit_guard *guard);

/* `0x5FA6`: one city frame. Night — only respawn (0 sprites drawn).
 * Day — stationary 4..7, then walkers 0..3; the result is in `c->draw`.
 * Returns the number of sprites to draw (`c->drawn`). */
unsigned uw2_cit_step(uw2_citizens *c, const uw2_portmap *pm, const uw2_portmap_za *za,
                      unsigned za_port, const uw2_pm_player *player, unsigned tick,
                      const uw2_cit_guard *guard);

/* Walker frame (`0x6008`): `2*(4*(slot&1) + dir) + parity(x+y)`. */
unsigned uw2_cit_walker_frame(unsigned slot, unsigned dir, unsigned x, unsigned y);

/* Stationary frame (`0x6012`): `16 + 2*type + r`, where r is `random(2)`. */
unsigned uw2_cit_fixed_frame(unsigned type, unsigned r);

/* ------------------------------------------- citizen lines (`0xB800`) */

/* Base line numbers — the TABLE IN THE IMAGE `DS:0x8EF8` (image 0x3F468),
 * nine words: 578, 616, 619, 622, 1264, 1274, 640, 642, 1284.
 *   & $PY work\cit_talk.py
 *   & $PY tools\rawblob.py hex --at 0x44A68 --len 0x20 uw2_orig\MAIN.EXE
 * (note: `rawblob` takes FILE offsets — image = file − 0x5600). */
#define UW2_CIT_MSG_IMAGE      0x3F468u  /* image */
#define UW2_CIT_MSG_DS         0x8EF8u   /* DS */
#define UW2_CIT_MSG_COUNT      9u

#define UW2_CIT_MSG_SUPPLY     578u    /* [0x8EF8]: "Welcome to %s!" — supply port */
#define UW2_CIT_MSG_OLDMAN     616u    /* [0x8EFA]: «Hey, you're a trader…» */
#define UW2_CIT_MSG_DOG        619u    /* [0x8EFC]: «Bowwow!» */
#define UW2_CIT_MSG_GUARD      622u    /* [0x8EFE]: «No visitors are allowed…» */
#define UW2_CIT_MSG_LODGE      1264u   /* [0x8F00]: tips (day % 10) */
#define UW2_CIT_MSG_PUB        1274u   /* [0x8F02]: tips (day % 10) */
#define UW2_CIT_MSG_SHIPYARD   640u    /* [0x8F04]: ship model / 641 — none */
#define UW2_CIT_MSG_MARKET     642u    /* [0x8F06]: + port number */
#define UW2_CIT_MSG_TIPS       1284u   /* [0x8F08]: waiting person's tips (day % 10) */

/* Line window (`0xB800` -> `call 0x756C` with ax=0x10, dx=0xA0, bx=0x24, height
 * 0x80, style 0): column 16, y 160, 36 columns x 128; text — from column 18 to
 * 49 (wrap at 32 characters), first line 16 px below the top of the window. */
#define UW2_CIT_TALK_COL        16u
#define UW2_CIT_TALK_Y          160u
#define UW2_CIT_TALK_W8         36u
#define UW2_CIT_TALK_H          128u
#define UW2_CIT_TALK_TEXT_COL   18u    /* window column + 2 */
#define UW2_CIT_TALK_TEXT_RIGHT 49u    /* window column + width − 3 */
#define UW2_CIT_TALK_TEXT_Y     176u   /* window y + 16 */
#define UW2_CIT_TALK_STEP       16u    /* line step inside the window */

/* "+30" to tips families: while the YEAR is not the first (1522) and port < 42.
 * `0x6209`: `cmp byte [734h],0x15; je …` — 0x15 = 21 = 1522 − 1501, i.e. in the
 * FIRST year of the game the second set (1294–1323) is NOT taken (same in JohanLi). */
#define UW2_CIT_TIPS_SHIFT     30u
#define UW2_CIT_TIPS_YEAR      0x15u  /* [0x734] == 21 — first year (1522) */
#define UW2_CIT_TIPS_PORT_MAX  0x2Au  /* [0xE32] >= 0x2A — second set */

/* How many turns must pass between lines (`DS:0x8EE8`, maximum 10). */
#define UW2_CIT_TALK_MAX       10u

/* Data the line NUMBER depends on (`who` 1..8 from `uw2_cit_near`). */
typedef struct {
    unsigned port;          /* `DS:0x0E32` */
    unsigned day;           /* `DS:0x0736`: day of the month, 0-based */
    unsigned year;          /* `DS:0x0734`: year − 1501 */
    unsigned ship;          /* first occupied Used Ship record or 0xFF */
    unsigned specialty;     /* port meta-record `+0x1A`: specialty commodity, 0xFF — none */
    unsigned hero_nation;   /* `[hero record + 0x29] & 0xF` */
    const char *port_name;  /* port record `+0x04` (for 578) */
    const char *ship_name;  /* ship instance record `0x59CE` (for 640) */
} uw2_cit_talk_ctx;

/* Message number by `who` = value of `uw2_cit_near` (1..4 walkers, 5..8
 * stationary; 7 — guard). Returns 0 if `who` is outside 1..8. */
unsigned uw2_cit_talk_message(const uw2_cit_talk_ctx *ctx, unsigned who);

/* Line arguments (`%s` substitutions) — from the IMAGE tables:
 *   goods:      `DS:0x92A` — pointer words to names (`Clove`, `Cinnamon`,
 *               `Pepper`, … `Glass Beads` = 40, `Arms` = 44)
 *   "are/is":   `DS:0x8EEE` = "are", `DS:0x8EF2` = "is" (`0x6387`)
 *   "are" list: `DS:0x8F0A` — two bytes of goods indices (40 and 44; `0x636D`),
 *               i.e. "are" only for Glass Beads and Arms — as in the research
 *   ship:       instance record `DS:0x5624 + 0x18*id` (`0x59CE`), id =
 *               warehouse record byte + 0x28 (`0x62CA`)
 * Fills `a1`/`a2` (first and second `%s`); returns the number of substitutions.
 * Empty string — no substitution. */
int uw2_cit_talk_args(const uint8_t *image, size_t image_size,
                      const uw2_cit_talk_ctx *ctx, unsigned who, char *a1,
                      size_t a1n, char *a2, size_t a2n);

/* Goods name by index (table `DS:0x92A`); 0 — no such one. */
int uw2_cit_good_name(const uint8_t *image, size_t image_size, unsigned good,
                      char *out, size_t out_n);

/* "are"/"is" for a commodity (`DS:0x8F0A` + `0x8EEE`/`0x8EF2`). */
const char *uw2_cit_good_is_are(const uint8_t *image, size_t image_size,
                                unsigned good);

/* Old man's second line (`0x634E`): 617 if the port's specialty is known,
 * otherwise 618 ("no specialty"). */
unsigned uw2_cit_talk_followup(const uw2_cit_talk_ctx *ctx);

/* `DS` base in the image (`UW2_DS_OFFSET`), goods table and the "are/is" string. */
#define UW2_CIT_DS_OFFSET    0x36570u
#define UW2_CIT_GOODS_DS     0x092Au   /* words: DS offset of the name */
#define UW2_CIT_PLURAL_DS    0x8F0Au   /* two bytes of "plural" indices */
#define UW2_CIT_ARE_DS       0x8EEEu   /* «are» */
#define UW2_CIT_IS_DS        0x8EF2u   /* «is» */

#endif /* UW2_CITIZEN_H_INCLUDED */

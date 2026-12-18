/* uw2_newparty.h - NEW GAME party INITIALIZATION: `0x16496` + four helpers.
 *
 * Session 20. Before this the port could only READ a slot (`uw2_save.h`) and write
 * state fields into it (`uw2_savegame.h`), while "new party" ended with the
 * `SNR(h+1)` scenario. Here the same step the original performs between name
 * confirmation and entering the city is assembled:
 *
 *   16A9C  "New Game" item handler: `0x160A5` (hero selection) ->
 *          `0x16496` (this function) -> reading `USERNAME.DAT` -> `ax = 1`
 *   16D25  `[0xE32] != 0xFF` -> `lcall 0,0x8B01` — ENTER THE CITY
 *   16CA8  with `ax = 0` (`0x17088`) — before the menu: puts the WORLD TEMPLATE
 *          again (record 15 `DATA1.LZW`) into the party block `DS:0xE28`
 *   16BE2  if the file `?:KOUKAI2.DAT` does not exist — creates it (1 byte + 10 header
 *          records of 15 B + 10 slots of 0x7CC8); if it exists — does not touch it
 *   16986  SLOT WRITE: 0x79C8 B from `DS:0xE28` + 0x300 B of the journal
 *
 * What exactly `0x16496` does (all code verified, `notes/findings/new-game.md` §14):
 *
 *   1649D  call 0x15D4E   `[0xC70E] = DS:0x143A + hero*0x2A` = HERO RECORD
 *                         (this is slot +0x0612 + hero*0x2A), `[0xC76E]` = fleet
 *                         record = slot +0x1DE0 + `[hero+0x24]`*0x85
 *   164A5  or byte [fleet+0x29],1        — "this is the player's fleet"
 *   164A9  ax = 0x65; lcall 0:4B98      — RANDOM number (PRNG, see below)
 *   164B5  [hero+0x1B] = al            — hero Luck = random(101)
 *   164BC  [0xE32] = [fleet+0x26]        — current port (slot +0x0A)
 *   164C2  lcall 0:59EE                 — port record = slot +0x4F40 + port*20
 *   164C9  or byte [port+0x13],0x50     — the port is known (0x10) and visited (0x40)
 *   164CE  call 0x163A2 / 0x16438 / 0x16368 / 0x1630A — world expansion
 *   164DD  block of 0x300 B (journal, segment `[0xE12]`) is filled with 0xFF
 *
 * PRNG (`0x4B66` + `0x4B98`):
 *
 *   seed = seed * 0x41C64E6D + 0x3039      (32 bits, `call 0:378ch` = LMUL)
 *   value = (seed >> 16) & 0x7FFF       (`4B88: mov ax,dx; and ah,7Fh`)
 *   random(n) = value % n               (`4B98`: ax=0 -> return 0)
 *
 * The seed lives in `DS:0xC1CC`/`DS:0xC1CE` — this is BSS PAST the image (`0x36570 + 0xC1CC`
 * = 0x4273C > the image size 0x424A1), and the only write to it is `0x4B8E`
 * itself, to which the code has no `call`/`lcall` at all. Hence the counter
 * is deterministic from program start: both `0x4B98` branches in `0x163A2` and one in
 * `0x16496` run consecutively, and how many calls happened BEFORE them (menu, selection screen) —
 * is a question of tracing, not data. Therefore the port takes the seed as a parameter (`--new-game-rng`),
 * and the gate sets it explicitly.
 *
 * The party block in game memory — `DS:0xE28`, exactly `0x7CC8` B = slot. In the image at
 * this address lies a COPY of the world template (verified: 31 177 B match record
 * 15 `DATA1.LZW` byte for byte), so "new game" from a cold start works
 * without loading: `0x16496` edits the already prepared template. The slot tail (0x79C8…0x7CC8)
 * — the journal, it lives in a separate block (`[0xE12]`, 0x300 B) and is written/read
 * separately (`0x169B0`, `0x16782`).
 *
 * Module without SDL: buffers only.
 */
#ifndef UW2_NEWPARTY_H_INCLUDED
#define UW2_NEWPARTY_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_save.h"

/* --- party block layout (`DS:0xE28` = slot 0) --------------------------- */

#define UW2_NP_DS_BASE        0x0E28u   /* block base in DS */
#define UW2_NP_DS_HEROES      0x143Au   /* hero records = slot +0x0612 */
#define UW2_NP_DS_MAP         0x0F6Cu   /* explored cells map = slot +0x0144 */
#define UW2_NP_DS_MAPCOUNT    0x1192u   /* opened cells counter = slot +0x036A */
#define UW2_NP_DS_WINX        0x118Au   /* sea window = slot +0x0362 */
#define UW2_NP_DS_WINY        0x118Cu
#define UW2_NP_DS_PORT        0x0E32u   /* current port = slot +0x0A */
#define UW2_NP_DS_CLOCK       0x0E2Eu   /* year/month/day/tick = slot +6..+9 */
#define UW2_NP_DS_JOURNAL     0x87F0u   /* journal = slot +0x79C8 (0x300 B) */

/* Sizes: how many bytes `0x1699F` writes from the block and how many — of the journal. */
#define UW2_NP_BLOCK_SIZE     0x79C8u
#define UW2_NP_JOURNAL_OFF    0x79C8u
#define UW2_NP_JOURNAL_SIZE   0x300u
#define UW2_NP_TEMPLATE_SIZE  31177u    /* DATA1.LZW record 15: 0x79C9 B */

/* Offsets in the hero record (42 B) and fleet record (0x85 B). */
#define UW2_NP_HERO_FLEET     0x24u     /* `5D5B: mov al,[bx+24h]` — fleet index */
#define UW2_NP_HERO_LUCK      0x1Bu     /* `164B5` — Luck = random(101) */
#define UW2_NP_FLEET_X        0x00u     /* `1643D: mov ax,[bx]`   — fleet position */
#define UW2_NP_FLEET_Y        0x02u     /* `16455: mov ax,[bx+2]` */
#define UW2_NP_FLEET_PORT     0x26u     /* `164BC: mov al,[bx+26h]` */
#define UW2_NP_FLEET_PLAYER   0x29u     /* `164A5: or byte [bx+29h],1` */

/* --- `0x163A2`: 98 records of 7 B each and 10 "items" ------------------ */
/* 7-byte record: `+0`/`+2` coordinate words, `+4` byte (0x5A..), `+5`, `+6` flags
 * (0x80 — "participates in this party"). Pointer `0x5A22(al) = al*7 + 0x7C9C`,
 * that is slot +0x6E74. */
#define UW2_NP_REC_OFF        0x6E74u
#define UW2_NP_REC_SIZE       0x07u
#define UW2_NP_REC_COUNT      0x62u     /* 98 */
#define UW2_NP_REC_FLAGS      0x06u
#define UW2_NP_REC_FLAG_OFF   0x80u
#define UW2_NP_REC_FIELD      0x04u
#define UW2_NP_REC_CLEAR      0x32u     /* 50 records remain in the party */
#define UW2_NP_ITEM_COUNT     0x0A      /* 10 "items" */
#define UW2_NP_ITEM_LIMIT     0x5Au
/* `0x5A32(al) = al*0x16 + 0x7F58` (slot +0x7130); the third loop of `0x163A2`
 * starts with record 0x50, that is with `DS:0x8A58` = slot +0x7C30 — this is ALREADY
 * THE JOURNAL (slot +0x79C8), and its last records go past the block (`DS:0x8B32` >
 * `DS:0x8AF0`). The journal is filled with 0xFF AFTER the helpers (`0x164DD`), so
 * from this loop only the PRNG count remains in the file — the port runs it but
 * does not write the bytes. */
#define UW2_NP_ITEM_BASE      0x7C30u
#define UW2_NP_ITEM_SIZE      0x16u

/* --- `0x1630A`: explored cells map -------------------------------------- */
#define UW2_NP_MAP_OFF        0x0144u
#define UW2_NP_MAP_BYTES      0x21Cu
#define UW2_NP_MAP_ROW_BYTES  12u
#define UW2_NP_MAP_COL0       4u
#define UW2_NP_MAP_COL1       0x10u
#define UW2_NP_MAP_ROW0       8u
#define UW2_NP_MAP_ROW1       0x11u
#define UW2_NP_MAP_CELLS      130u
#define UW2_NP_MAPCOUNT_OFF   0x036Au

/* --- `0x16438`: sea window ----------------------------------------------- */
#define UW2_NP_WINX_OFF       0x362u
#define UW2_NP_WINY_OFF       0x364u
#define UW2_NP_WIN_BAND       0x2D0u
#define UW2_NP_WIN_SPAN       0x2B8u
#define UW2_NP_WIN_DELTA      11u
#define UW2_NP_WIN_MAX_Y      0x420u

/* --- PRNG -------------------------------------------------------------- */
#define UW2_NP_RNG_MUL        0x41C64E6Du
#define UW2_NP_RNG_ADD        0x3039u
#define UW2_NP_RNG_MASK       0x7FFFu
/* Default seed for scripts and the gate (in the game — `DS:0xC1CC`, BSS). */
#define UW2_NP_RNG_DEFAULT    0x12345678u

typedef struct {
    unsigned hero;
    unsigned fleet_id;
    unsigned port;
    unsigned luck;
    unsigned cleared;        /* how many 7-byte records remain with the 0x80 flag (48) */
    unsigned items;          /* how many "items" are marked (10) */
    unsigned win_x, win_y;
    unsigned cells;          /* cells opened (130) */
    unsigned counter;        /* `[0x1192]` after expansion (130) */
    unsigned year, month, day, tick;  /* clock: slot +6..+9 */
    unsigned scroll;         /* Scroll Range (slot +5) */
    unsigned known_ports, visited_ports;
    unsigned rng_calls;      /* how many times the PRNG was pulled */
    uint32_t rng_after;      /* seed after initialization */
    unsigned diff_bytes;     /* slot bytes different from "template + journal 0xFF" */
} uw2_np_info;

/* One PRNG step (`0x4B66`): new seed and value 0..0x7FFF. */
uint32_t uw2_np_rng_next(uint32_t *state);

/* `0x4B98`: value % n; at n == 0 does not advance anything and returns 0. */
unsigned uw2_np_rng_below(uint32_t *state, unsigned n, unsigned *value_out);

/* Build a new party slot: world template (record 15 `DATA1.LZW`, 31 177 B) +
 * `0x16496` + `0x163A2` + `0x16438` + `0x16368` + `0x1630A` + journal 0xFF.
 * `slot` — a `UW2_SAVE_SLOT_SIZE` (0x7CC8) B buffer; `rng` — seed (changed
 * in place). Returns 1; on error writes the reason into `err`. */
int uw2_np_build(const uint8_t *tmpl, size_t tmpl_len, unsigned hero,
                 uint32_t *rng, uint8_t *slot, uw2_np_info *info, uw2_err *err);

/* "Template + journal 0xFF" — the state BEFORE `0x16496`, for comparing differences. */
void uw2_np_baseline(const uint8_t *tmpl, size_t tmpl_len,
                     uint8_t *slot /* UW2_SAVE_SLOT_SIZE */);

/* Map cell bit in the block (col, row); 1 — explored. */
int uw2_np_map_bit(const uint8_t *slot, unsigned col, unsigned row);

/* How many bits are set in the map (540 B). */
unsigned uw2_np_map_count(const uint8_t *slot);

#endif /* UW2_NEWPARTY_H_INCLUDED */

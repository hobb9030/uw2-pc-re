/* uw2_savegame.h - SAVE SLOT WRITING (Save Game): party state.
 *
 * Session 13, plan §8.0 item 2. Slot reading is ready in session 10
 * (`port/uw2_save.h`), the slot selection screen — in session 12 (`uw2_loadsave.h`);
 * here is the reverse side: assemble the party state and write it to the
 * `KOUKAI2.DAT` file so that an UNCHANGED state yields the same file byte for byte.
 *
 * Slot layout — `uw2_save.h` (everything cross-checked against our file and the research):
 *   +0x00 option flags, +0x05 Scroll Range, +0x06 year−1501, +0x07 month−1,
 *   +0x08 day−1, +0x09 time-of-day tick, +0x0A port,
 *   +0x10..+0x17 city frame (edge x/y, player x/y),
 *   +0x18 8 × 3 B townsfolk (`DS:0x0E40 + 3i`, session 13),
 *   +0x05B6 6 × 14 B renown (trade/piracy/adventure u16, rank +0x0D),
 *   +0x060A u32 gold, +0x1DE0 70 × 0x85 B fleets,
 *   +0x4F40 130 × 20 B ports (flags +0x13),
 *   +0x5968 100 × 0x25 B port metadata record (37 B).
 *   File header: `0x97`, 15 B slot record: 12 B label `Mon/DD/YYYY`,
 *   +12 port, +13 hero (`1 + slot*15`).
 *
 * Month names — IN THE IMAGE: table of 12 × 4 B at image `0x3F410`
 * (`DS:0x8EA0`: "Jan\0Feb\0Mar\0…Dec\0"; next to it lies the format `%9ld`).
 *   & $PY work\sg_months.py
 *   & $PY tools\rawblob.py hex --at 0x44A10 --len 0x30 uw2_orig\MAIN.EXE
 *
 * What is written and what stays as it was: ONLY state fields are written; everything
 * else (sailors, items, records not fully parsed) is preserved from the
 * source file — therefore "writing without changes" must yield the same file
 * byte for byte, and this is the main check (`uw2_savegametest.exe`,
 * `tools/savegamecheck.py`).
 */
#ifndef UW2_SAVEGAME_H_INCLUDED
#define UW2_SAVEGAME_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_save.h"

/* Month name table in the image (`Jan\0`…`Dec\0`, stride 4). */
#define UW2_SG_IMAGE_OFFSET   0x5600u
#define UW2_SG_MONTHS_IMAGE   0x3F410u
#define UW2_SG_MONTHS_DS      0x8EA0u
#define UW2_SG_MONTHS         12u
#define UW2_SG_MONTH_STRIDE   4u
#define UW2_SG_LABEL_BYTES    12u   /* 11 characters + NUL */

/* Hero records lie at `DS:0x143A` (0x2A B), and `DS` starts in the image at
 * 0x36570 (`uw2_font.h`: `UW2_DS_OFFSET`), so the image offset of the record =
 * `0x36570 + 0x143A + hero*0x2A`. The hero's fleet index is `+0x24`. */
#define UW2_SG_DS_OFFSET      0x36570u
#define UW2_SG_HEROES_DS      0x143Au
#define UW2_SG_HERO_BYTES     0x2Au
#define UW2_SG_HERO_FLEET     0x24u
#define UW2_SG_NO_FLEET       0xFFFFu

/* Tail of the 14-byte renown record that is not parsed: written as it was. */
typedef struct {
    uint16_t trade;
    uint16_t piracy;
    uint16_t adventure;
    uint8_t  rank;
    uint8_t  rest[UW2_SAVE_FAME_SIZE];  /* bytes 6..13 as in the source */
} uw2_sg_fame;

/* Party state — exactly what the game keeps in the slot. */
typedef struct {
    /* date and time (human values, as in uw2_save_slot_info) */
    unsigned year;          /* 1501..1756 */
    unsigned month;         /* 1..12 */
    unsigned day;           /* 1..31 */
    unsigned tick;          /* 0..71 */
    unsigned port;          /* 0..129 */
    unsigned scroll;        /* Scroll Range */
    /* city frame: DS:0x0E38/0E3A/0E3C/0E3E */
    unsigned cam_x, cam_y, player_x, player_y;
    /* 8 townsfolk of 3 B each (`x`, `y`, frame) */
    uint8_t actors[UW2_SAVE_NPC_COUNT * UW2_SAVE_NPC_SIZE];
    /* gold and renown */
    uint32_t gold;
    uw2_sg_fame fame[UW2_SAVE_FAME_HEROES];
    /* port metadata record 37 B (written for the port the party is in) */
    unsigned economy, market_invest, industry, shipyard_invest;
    uint8_t  rates[UW2_SAVE_PM_RATES_N];
    unsigned market_id;
    /* hero fleet: the 0x85 B record is written as it was (fields not parsed) */
    unsigned fleet_index;
    uint8_t  fleet[UW2_SAVE_FLEET_SIZE];
    /* file header: slot hero (`+13`) */
    unsigned hero;
} uw2_sg_state;

/* Read the state from the slot (`port` is taken from the slot: it determines the metadata record
 * and the hero fleet from the hero record `+0x24`). */
int uw2_sg_read(const uw2_save *s, unsigned slot, const uint8_t *image,
                size_t image_size, uw2_sg_state *out);

/* Slot label `Mon/DD/YYYY` (at most 11 characters + NUL). `months` — the name table
 * from the image (12 × 4 B); NULL — built-in English. */
void uw2_sg_label(const uw2_sg_state *st, const uint8_t *months, char out[16]);

/* Write the state fields into the SLOT BUFFER (0x7CC8 B) — the rest is untouched. */
void uw2_sg_write_slot(uint8_t *slot, const uw2_sg_state *st);

/* Write the state fields into the FILE HEADER: the 15 B slot record. */
void uw2_sg_write_header(uint8_t *file, unsigned slot, const uw2_sg_state *st,
                         const uint8_t *months);

/* Copy the file `src` to `dst` and write the slot and its header record into it.
 * The source file is never changed (the game reference must stay intact). */
int uw2_sg_write_file(const char *src, const char *dst, unsigned slot,
                      const uw2_sg_state *st, const uint8_t *months, uw2_err *err);

/* Write the ENTIRE slot (0x7CC8 B) into the file copy — this is what the game does (`0x1699F`
 * writes 0x79C8 B of the party block from `DS:0xE28`, `0x169B0` — 0x300 B of the journal), rather
 * than individual fields. Needed for a new party: its slot is assembled from the world template
 * (`uw2_newparty.h`), not from someone else's slot. `st` provides the label, port (`+12`) and
 * hero (`+13`) of the header record (`0x168A8..0x16921`). */
int uw2_sg_write_block_file(const char *src, const char *dst, unsigned slot,
                            const uint8_t *block, const uw2_sg_state *st,
                            const uint8_t *months, uw2_err *err);

/* Month name table from the image: 12 strings of 3 characters + NUL. */
int uw2_sg_months(const uint8_t *image, size_t image_size,
                  uint8_t out[UW2_SG_MONTHS * UW2_SG_MONTH_STRIDE]);

/* Number of differing bytes and the first differing byte (-1 — identical). */
unsigned uw2_sg_diff(const uint8_t *a, const uint8_t *b, size_t n, long *first);

#endif /* UW2_SAVEGAME_H_INCLUDED */

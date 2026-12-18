/* uw2_save.h - KOUKAI2.DAT game save: slots, date, gold, fame, camera.
 *
 * Layout cross-checked against the research (`JohanLi/.../save-editor/format.ts`) and our
 * file `uw2_orig/KOUKAI2.DAT` (319 591 B); all numbers are `[F]`, the check command
 * is `work\port\savetest.exe uw2_orig` and `& $PY tools\newsave.py`.
 *
 *   HEADER 0x97, slot 0x7CC8 (31 944), 10 slots
 *   FILE  0x97 + 10 × 0x7CC8 = 319 591 B
 *
 *   In the header: slot label `1 + (slot-1)*15`, 12 ASCII characters "Mon/DD/YYYY"
 *   (month — three letters), followed by 3 metadata bytes.
 *
 *   Slot (offsets from the start of the slot), little-endian numbers:
 *     +0x00  u8   option flags (bit 0x01 — Graphics Delay)
 *     +0x05  u8   Scroll Range (new game — 6)
 *     +0x06  u8   year − 1501
 *     +0x07  u8   month − 1            +0x08  u8  day − 1
 *     +0x09  u8   time tick: hour*3 + minute/20 (minutes are multiples of 20)
 *     +0x0A  u8   current port (0..129)
 *     +0x10  u16  left edge of the city frame   +0x12 u16  top edge
 *     +0x14  u16  player x in the frame           +0x16 u16  player y in the frame
 *     +0x18  8 × 3 B — townsfolk (placement)
 *     +0x0612 120 × 42 B  sailors (attributes +0x14..+0x1B, levels +0x1C)
 *     +0x05B6  14 B per hero: fame trade +0, piracy +2, adventure +4 (u16), rank +13
 *     +0x060A  u32  gold in coins (cap 600 000 000; 10 000 coins = ingot)
 *     +0x1DC1  20 B  item inventory
 *     +0x1DE0  70 × 0x85 B  fleets
 *     +0x4F40  130 × 20 B   ports; flags byte +0x13 (0x10 known, 0x40 visited)
 *
 *     +0x5968 100 × 0x25 B port metadata record (economy, investments, rates,
 *              market ID); layout — `notes/findings/port-screen.md` §11
 *
 *   In the file header, right after the 12-byte slot label, three bytes:
 *     +12  slot port (matches +0x0A of the slot itself — checked on three slots)
 *     +13  hero protagonist 0..5 (`save-editor/format.ts` `inspectProtagonist`:
 *          `data[1 + slot*15 + 13]`)
 *
 * Link to the city screen: the frame in the slot is exactly `0x8B01` (`uw2_pm_player_init`):
 * `edge = clamp(harbor − 12/13, 0, 72)`, `player = harbor − edge` (for y also `+1`).
 * This is verified by a test against `ZA_DAT.DAT` for the port from the slot.
 */
#ifndef UW2_SAVE_H_INCLUDED
#define UW2_SAVE_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"

#define UW2_SAVE_HEADER      0x97u
#define UW2_SAVE_SLOT_SIZE   0x7CC8u
#define UW2_SAVE_SLOTS       10u
#define UW2_SAVE_FILE_SIZE   (UW2_SAVE_HEADER + UW2_SAVE_SLOT_SIZE * UW2_SAVE_SLOTS)

/* Offsets in the slot. */
#define UW2_SAVE_OFS_OPTIONS 0x00u
#define UW2_SAVE_OFS_SCROLL  0x05u
#define UW2_SAVE_OFS_YEAR    0x06u
#define UW2_SAVE_OFS_MONTH   0x07u
#define UW2_SAVE_OFS_DAY     0x08u
#define UW2_SAVE_OFS_TICK    0x09u
#define UW2_SAVE_OFS_PORT    0x0Au
#define UW2_SAVE_OFS_CAM_X   0x10u
#define UW2_SAVE_OFS_CAM_Y   0x12u
#define UW2_SAVE_OFS_PLAY_X  0x14u
#define UW2_SAVE_OFS_PLAY_Y  0x16u
#define UW2_SAVE_OFS_NPC     0x18u
#define UW2_SAVE_NPC_COUNT   8u
#define UW2_SAVE_NPC_SIZE    3u
#define UW2_SAVE_OFS_SAILORS 0x0612u
#define UW2_SAVE_SAILOR_SIZE 42u
#define UW2_SAVE_SAILORS     120u
#define UW2_SAVE_OFS_FAME    0x05B6u
#define UW2_SAVE_FAME_SIZE   14u
#define UW2_SAVE_FAME_HEROES 6u
#define UW2_SAVE_OFS_GOLD    0x060Au
#define UW2_SAVE_GOLD_MAX    600000000u
#define UW2_SAVE_OFS_ITEMS   0x1DC1u
#define UW2_SAVE_ITEMS       20u

/* Journal: 48 records of 16 B AT THE END OF THE SLOT (`0x79C8`…`0x7CC7`) — six words
 * (date `(year·12 + month)·31 + day`, type, four parameters) and 4 empty bytes;
 * an empty record has date `0xFFFF`. In the game the block lives separately (handle `[0xE12]`,
 * 0x300 B, allocated in `0x1C399`), but when writing the slot it is placed exactly here
 * (research `naval-battle.md` §Journal entry: "fills save-slot offsets
 * 0x79C8–0x7CC7"). Direction (correction from a fresh snapshot, HANDOFF §2.18):
 * file `0x1BF86` = image `0x16986` WRITES (`lcall 0,0x77`, AH=40h),
 * file `0x1BD30` = image `0x16730` READS (`lcall 0,0x44`, AH=3Fh).
 * The Info tab greys out the "Journal" item
 * while the FIRST record is empty (`0x20FB1: cmp word es:[bx],0xFFFF` → bit 0x10). */
#define UW2_SAVE_OFS_JOURNAL    0x79C8u
#define UW2_SAVE_JOURNAL_N      48u
#define UW2_SAVE_JOURNAL_SIZE   16u
#define UW2_SAVE_JOURNAL_DATE   0u     /* date word; 0xFFFF — record empty   */
#define UW2_SAVE_JOURNAL_TYPE   2u
#define UW2_SAVE_JOURNAL_P0     4u

#define UW2_SAVE_OFS_FLEETS  0x1DE0u
#define UW2_SAVE_FLEET_SIZE  0x85u
#define UW2_SAVE_FLEETS      70u
#define UW2_SAVE_OFS_PORTS   0x4F40u
#define UW2_SAVE_PORT_SIZE   20u
#define UW2_SAVE_PORTS       130u
#define UW2_SAVE_PORT_FLAGS  0x13u
#define UW2_SAVE_PORT_KNOWN  0x10u
#define UW2_SAVE_PORT_VISITED 0x40u
/* Port record 20 B: +0x00 u16 X, +0x02 u16 Y, +0x04..+0x12 name (15 B). */
#define UW2_SAVE_PORT_X      0x00u
#define UW2_SAVE_PORT_Y      0x02u
#define UW2_SAVE_PORT_NAME   0x04u
#define UW2_SAVE_PORT_NAME_LEN 15u

/* Port metadata record 37 B (0x25) from +0x5968: a copy exists both in the slot and in
 * the world template `DATA1.015`; the fields below are in the EXECUTABLE file's system
 * (`DS:0x6790 + n·0x25`, 0:0x59FE), i.e. 2 less than in
 * `JohanLi/.../ports.md` §"Saved 37-byte regular-port metadata record". */
#define UW2_SAVE_OFS_PORTMETA   0x5968u
#define UW2_SAVE_PORTMETA_SIZE  0x25u
#define UW2_SAVE_PORTMETA_COUNT 100u    /* metadata records only for regular ports */
#define UW2_SAVE_PM_ECONOMY     0x00u
#define UW2_SAVE_PM_MARKETINV   0x02u
#define UW2_SAVE_PM_INDUSTRY    0x04u
#define UW2_SAVE_PM_SHIPINV     0x06u
#define UW2_SAVE_PM_RATES       0x0Eu   /* 10 B: market rates (index = 50 + average) */
#define UW2_SAVE_PM_RATES_N     10u
#define UW2_SAVE_PM_MARKET_ID   0x21u
/* Port specialty good (`0x634E`: `[record+0x1A]`, 0xFF — none; in JohanLi
 * this is `+0x1C`, our offsets are 2 less, see §11 `port-screen.md`). */
#define UW2_SAVE_PM_SPECIALTY   0x1Au

/* Used-ship yard: 5 records of 8 B (`0x5A18`:
 * `0x7C84 + 8*idx` — i.e. `DS:0x7C84` = slot `+0x6E5C`), first byte 0xFF —
 * the record is empty; the woman at the Shipyard uses it to choose message 640 or 641. */
#define UW2_SAVE_OFS_USED_SHIP  0x6E5Cu
#define UW2_SAVE_USED_SHIPS     5u
#define UW2_SAVE_USED_SHIP_SIZE 8u
/* Ship instance record: `0x59CE` — `DS:0x5624 + 0x18*id`, and `0x5624 −
 * 0xE28 = 0x47FC`; instance number = yard record byte + 0x28 (`0x62CA`).
 * The ship name is at the start of this record. */
#define UW2_SAVE_OFS_SHIPINST   0x47FCu
#define UW2_SAVE_SHIPINST_SIZE  0x18u

/* --- DISCOVERIES (table 100 × 7 B; Info tab, bit `0x08` of mask `0xA554`) ---
 * Accessor `0:0x5A22(n)` = `DS:0x7C9C + 7*n` (`mov al,7; mul; add ax,0x7C9C`),
 * 0x7C9C − 0xE28 = slot **`+0x6E74`** — the same table that sits in the image
 * (checked: for slot 2 it differs from the image in 60 B of 700 = live state).
 * Condition from the Info tab code (`0x20F5B`..`0x20F99`, loop over 100 records):
 * a discovery exists if `(flags+6 & 0xC0) == 0x40` and `(flags+6 & 0x20) != 0`;
 * otherwise — `or byte [0xA554], 8`. */
#define UW2_SAVE_OFS_DISCOVERY  0x6E74u
#define UW2_SAVE_DISCOVERY_N    100u
#define UW2_SAVE_DISCOVERY_SIZE 7u
#define UW2_SAVE_DISC_FLAGS     0x06u
#define UW2_SAVE_SHIPINST_ID_ADD 0x28u
#define UW2_SAVE_SHIP_NAME_LEN  16u

/* --- Hero FLEET (chain from the research `game-details/fleets.md` and from the code) -----
 *
 *   protagonist = slot + 0x0612 + hero*0x2A   (sailor table, 0x2A = 42)
 *   fleet_id    = protagonist[0x24]
 *   fleet       = slot + 0x1DE0 + fleet_id*0x85
 *   ship slots  = fleet + 0x2B, 10 of 9 B (`0x59AC`:
 *                  `[0xC76E] + 0x2B + 9*idx`), occupied when `[+8] & 0x30 == 0x10`
 *                  (`0x12ACA`), ship instance id — `+0x07`
 *   provisions/cargo = slot + 0x423E, 40 records of 0x1E (`0x598C`:
 *                  `DS:0x5066 + 0x1E*idx`, 0x5066 − 0xE28 = 0x423E); for ship
 *                  `i` it is record `i` (0..9), goods — 5 bytes from `+0x16`, `0xFF` empty
 *                  (`0x20D0C`)
 *
 * IMPORTANT: the fleet is taken from the SLOT, not from the hero record in the image (`DS:0x143A`):
 * in our slot hero 4 has fleet **40**, not 6 (fleet 6 is NPC Diego Souson,
 * 4 Flemish Galleon + 2 Light Galley, as in the research table).
 */
#define UW2_SAVE_OFS_PROVISIONS  0x423Eu
#define UW2_SAVE_PROVISIONS      40u
#define UW2_SAVE_PROVISION_SIZE  0x1Eu
#define UW2_SAVE_PROV_GOODS      0x16u
#define UW2_SAVE_PROV_GOODS_N    5u
#define UW2_SAVE_FLEET_SHIPS     0x2Bu
#define UW2_SAVE_FLEET_SHIPS_N   10u
#define UW2_SAVE_SHIP_SLOT       9u
#define UW2_SAVE_SHIP_STATUS     0x08u
#define UW2_SAVE_SHIP_ON         0x10u
#define UW2_SAVE_SHIP_ON_MASK    0x30u
#define UW2_SAVE_SHIP_INSTANCE   0x07u
#define UW2_SAVE_SAILOR_FLEET    0x24u
#define UW2_SAVE_SAILOR_DUTY     0x26u   /* 0 — off duty, 1..6 — roles */
/* Ship model (stats): `0x59DE` — `DS:0x5C3C + 0x0C*type`, and `0x5C3C − 0xE28`
 * = `0x4E14` (research `ships.md`: "stats_record = 0x4E14 + n × 0x0C").
 * `+0x05` minimum crew, `+0x06` capacity (u16), `+0x09` sail type. */
#define UW2_SAVE_OFS_MODEL       0x4E14u
#define UW2_SAVE_MODEL_SIZE      0x0Cu
#define UW2_SAVE_MODEL_MINCREW   0x05u
#define UW2_SAVE_MODEL_CAPACITY  0x06u
#define UW2_SAVE_MODEL_SAIL      0x09u

/* Nation records (friendship/blockade): `slot + 0x4D6 + nation * 0x20`, own
 * nation's status toward another — from `+0x12` (in the executable file this is the table `DS:0x12FE`,
 * `0x5938`: `ax = 0x12FE + nation*0x20`; `0x12FE - 0xE28 = 0x4D6`).
 * Research: `JohanLi/.../game-details/friendship.md` ("nation record = slot base +
 * 0x04D6 + nation × 0x20"). */
#define UW2_SAVE_OFS_NATIONS   0x04D6u
#define UW2_SAVE_NATION_SIZE   0x20u
#define UW2_SAVE_NATIONS       8u
#define UW2_SAVE_NATION_STATUS 0x12u
#define UW2_SAVE_NATION_ALLIED 0x20u
#define UW2_SAVE_NATION_BLOCKADE 0x10u
#define UW2_SAVE_NATION_NONE   0x00u

/* Townsfolk in the slot: 8 records of 3 bytes (`x`, `y`, frame/direction/type);
 * in the executable file this is `DS:0x0E40 + 3i` (0x0E40 − 0xE28 = 0x18).
 * Declarations — below, after the `uw2_save` type. */

/* Metadata bytes in the file header (after the 12-byte slot label). */
#define UW2_SAVE_LABEL_LEN      12u
#define UW2_SAVE_LABEL_STEP     15u
#define UW2_SAVE_HDR_PORT       12u
#define UW2_SAVE_HDR_HERO       13u

/* Game year = 1501 + byte; tick = hour*3 + minute/20. */
#define UW2_SAVE_YEAR_BASE   1501u

typedef struct {
    uint8_t *data;
    size_t   size;
} uw2_save;

/* Slot parsing (all values are already "human"). */
typedef struct {
    unsigned occupied;      /* 1 — slot is not empty (port < 130 and year in range) */
    unsigned year;          /* 1501..1756 */
    unsigned month;         /* 1..12 */
    unsigned day;           /* 1..31 */
    unsigned tick;          /* 0..71: hour*3 + minute/20 */
    unsigned hour;          /* 0..23 */
    unsigned minute;        /* 0, 20, 40 */
    unsigned port;          /* 0..129 */
    unsigned scroll;        /* Scroll Range */
    unsigned cam_x;
    unsigned cam_y;
    unsigned player_x;
    unsigned player_y;
    uint32_t gold;
    char     label[16];     /* "Mon/DD/YYYY" from the header (may be empty) */
} uw2_save_slot_info;

typedef struct {
    uint16_t trade;
    uint16_t piracy;
    uint16_t adventure;
    uint8_t  rank;          /* 0..9: No Rank … Duke */
    char     name[10];      /* hero name from the sailor record (0..8) */
} uw2_save_fame_info;

/* Open the save file: EXACTLY 319 591 B is checked. */
int uw2_save_open(const char *path, uw2_save *out, uw2_err *err);
void uw2_save_free(uw2_save *s);

/* Townsfolk in the slot: 8 records of 3 bytes (`x`, `y`, frame/direction/type`). */
int uw2_save_citizens(const uw2_save *s, unsigned slot,
                      uint8_t out[UW2_SAVE_NPC_COUNT * UW2_SAVE_NPC_SIZE]);

/* Status of nation `nation` toward nation `other` (bits 0x20 ally, 0x10 blockade). */
int uw2_save_nation_status(const uw2_save *s, unsigned slot, unsigned nation,
                           unsigned other, uint8_t *status);

/* Parse a slot (0..9). */
int uw2_save_slot(const uw2_save *s, unsigned slot, uw2_save_slot_info *out);

/* Number of occupied journal records (up to the first empty one, max 48) — counted by
 * `0x1E0B2`..`0x1E0C5` in the journal form. */
unsigned uw2_save_journal_count(const uw2_save *s, unsigned slot);

/* Journal record `i` (0..47): words {date, type, p0, p1, p2, p3}.
 * Returns 1 if the record exists and is not empty (date != 0xFFFF). */
int uw2_save_journal_entry(const uw2_save *s, unsigned slot, unsigned i,
                           unsigned out[6]);

/* Fame and rank of hero 0..5 (records of 14 B from +0x5B6). */
int uw2_save_fame(const uw2_save *s, unsigned slot, unsigned hero,
                  uw2_save_fame_info *out);

/* Port flags from the 130 × 20 table (0 — out of bounds). */
int uw2_save_port_flags(const uw2_save *s, unsigned slot, unsigned port,
                        uint8_t *flags);

/* Port record 20 B: name (up to 15 B, NUL-terminated), flags, X/Y. */
typedef struct {
    char     name[UW2_SAVE_PORT_NAME_LEN + 1u];
    uint8_t  flags;
    unsigned x;
    unsigned y;
} uw2_save_port_info;

int uw2_save_port(const uw2_save *s, unsigned slot, unsigned port,
                  uw2_save_port_info *out);

/* Port metadata record 37 B: economy, investments, market rates, market ID. */
typedef struct {
    unsigned economy;
    unsigned market_invest;
    unsigned industry;
    unsigned shipyard_invest;
    uint8_t  rates[UW2_SAVE_PM_RATES_N];
    unsigned market_id;
    unsigned price_index;      /* 50 + average of ten rates (0:0xB480) */
} uw2_save_portmeta_info;

/* Hero fleet: fleet number, occupied ship slots, "has cargo" and crew. */
typedef struct {
    unsigned fleet_id;          /* `protagonist[0x24]` from the slot */
    unsigned ships;            /* occupied slots (`[+8] & 0x30 == 0x10`) */
    unsigned cargo_ships;      /* ships that have at least one good */
    unsigned crew;             /* sailors of this fleet with duty != 0 */
    unsigned ids[UW2_SAVE_FLEET_SHIPS_N];   /* ship instance ids */
} uw2_save_fleet_info;

/* Read the fleet of hero `hero` (0..5) from the slot. */
int uw2_save_fleet(const uw2_save *s, unsigned slot, unsigned hero,
                   uw2_save_fleet_info *out);

/* Ship name from the used-ship yard record: `used` is the first byte of the record
 * (in our slot `+0x6E5C`), instance number = `used + 0x28`. */
int uw2_save_ship_name(const uw2_save *s, unsigned slot, unsigned used, char *out,
                       size_t out_n);

int uw2_save_portmeta(const uw2_save *s, unsigned slot, unsigned port,
                      uw2_save_portmeta_info *out);

/* Metadata bytes from the file header: slot port and hero protagonist. */
int uw2_save_header_port(const uw2_save *s, unsigned slot, unsigned *port);
int uw2_save_protagonist(const uw2_save *s, unsigned slot, unsigned *hero);

/* Tick -> hour and minute (minutes are multiples of 20, `ports.md`: t/3+11 mod 12 + 1). */
void uw2_save_tick_split(unsigned tick, unsigned *hour, unsigned *minute);

/* DISCOVERIES (`0:0x5A22` = `DS:0x7C9C + 7n` = slot `+0x6E74`, 100 records):
 * 1 — at least one discovery exists (Info tab condition, bit `0x08` of mask
 * `DS:0xA554`: `(flags+6 & 0xC0) == 0x40` and `(flags+6 & 0x20) != 0`),
 * 0 — no discoveries (the game sets the bit → the "Discovery" item is unavailable). */
int uw2_save_have_discovery(const uw2_save *s, unsigned slot);

/* Number of annotated records in the discovery table (for logs and tests). */
unsigned uw2_save_discovery_count(const uw2_save *s, unsigned slot);

#endif /* UW2_SAVE_H_INCLUDED */

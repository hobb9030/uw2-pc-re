/* uw2_building.h - entering a port building: greeting, GRAPH.DAT frame, main menu.
 *
 * Everything is taken from the code; a report with the commands — `notes/findings/port-screen.md` §41.
 *
 * Dispatcher `0x1B330` (far-call table `DS:0xA9F8`, 12 entries):
 * finds the building on the player's cell (`0x5D7E` → ZA_DAT), checks the schedule
 * (`0x1B372`), when the building is open:
 *   1B3F5  lcall 0,0x8D4E  — GRAPH.DAT frame: `0x58B7(0x68, 0x10, building+6)` =
 *           GRAPH.DAT #(building+6) 136×112 at (104,16); for a church with tileset
 *           2 (`0x2D5F9`: CHIP_NO.DAT[port] == 2 — mosque) frame 20
 *           (`0x14`)
 *   1B413  inc word [0x0E3E] — player one cell down (immediately, before the menu)
 *   1B505  lcall [DS:0xA9F8 + 4·building] — building handler:
 *           greeting `0x8D95(message, …)` = window (30,8) 30 columns ×
 *           0x80 (`0x707B`), text from column 32 to 56 (`0x87F8`/`0x87FA`);
 *           menu `0xFC4:0xB4A4(col=0x3C, y=0x68, bl=ITEMS, &struct)` =
 *           `0x2DFF:0x5E1A(MENU.DAT record, …)` → `0x13E31` (the same menu as
 *           the panel tabs); Esc/"0" exits, the choice goes through the far-call
 *           table (`DS:0xB4C6` at Market, etc.).
 *
 * Menu items by building (`MENU.DAT`, `bl` = number of items shown):
 *   Market 6 (4), Pub 15 (6), Shipyard 22 (6), Harbor 9 (3), Lodge 4 (3),
 *   Palace 16 (4: the fifth, "Secret Call", is not shown), Guild 1 (2),
 *   NPC house 24/25 (3/4), Bank 0 (4), Item Shop 5 (2), Church 7 (2),
 *   House of Fortune 17 (4).
 */
#ifndef UW2_BUILDING_H_INCLUDED
#define UW2_BUILDING_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_text.h"

#define UW2_BLD_COUNT         12u
/* `mov ax,0x3c` / `mov dx,0x68` before `0xFC4:0xB4A4` in all handlers */
#define UW2_BLD_MENU_COL      0x3Cu
#define UW2_BLD_MENU_Y        0x68u
#define UW2_BLD_MENU_COL_MAX  74u
#define UW2_BLD_MENU_W_PAD    4u     /* frame width = width + 4 columns  */
#define UW2_BLD_MENU_ROW      24u    /* item step 0x18                    */
#define UW2_BLD_VENDOR_W      0x88u  /* GRAPH.DAT frame 136×112              */
#define UW2_BLD_VENDOR_H      0x70u
#define UW2_BLD_VENDOR_BASE   6u     /* GRAPH.DAT = building + 6 (`lea bx,[si+6]`) */
#define UW2_BLD_VENDOR_MOSQUE 20u    /* `0x14` — mosque frame                */
#define UW2_BLD_MOSQUE_SET    2u     /* CHIP_NO.DAT[port] == 2 (`0x2D5F9`)  */
#define UW2_BLD_MOSQUE_MSGS   0x2C8u /* 712: mosque message = +712        */
#define UW2_BLD_ENTER_Y_INC   1u     /* `inc word [0x0E3E]`                 */
/* Building background `0x8C8F(1)` (before the `0x8D4E` frame → `0x58B7`): 1-bit
 * pattern from record 14 of DATA1.LZW. Sources: `0x3CA0` (tiles A/B, 512 and
 * 256 B) and `0x3DA0` (tile C, 256 B); the whole record — `0x3EA0` B. */
#define UW2_BLD_BG_DATA1_RECORD 14u
#define UW2_BLD_BG_RECORD_SIZE  0x3EA0u
#define UW2_BLD_BG_SRC_A        0x3CA0u
#define UW2_BLD_BG_SRC_C        0x3DA0u

#define UW2_BLD_NPC_COUNT     20u    /* `0x5962(0)` = DS:0x27EA, 0x18 B     */
#define UW2_BLD_NPC_SIZE      0x18u
#define UW2_BLD_NPC_PORT      0x17u
#define UW2_BLD_NPC_TYPE      0x13u
#define UW2_BLD_NPC_FLAGS     0x16u
#define UW2_BLD_NPC_CONTRACT  0x10u
#define UW2_BLD_NPC_MAX_TYPES 4u     /* table `DS:0xB9B2`: 4 calls        */

#define UW2_BLD_WAITRESS_N    30u    /* `0x5972(0)` = DS:0x29CA, 0x10 B      */
#define UW2_BLD_WAITRESS_SIZE 0x10u
#define UW2_BLD_WAITRESS_PORT 0x0Bu
#define UW2_BLD_WAITRESS_FLAGS 0x0Fu

#define UW2_BLD_PUB_TABLE     14u    /* `DS:0x9A4`: 14 pointer words (rum..sake) */

/* MESSAGE.DAT message numbers (raw indices; verified with `msgs.py`). */
#define UW2_BLD_MSG_MARKET_0    0u   /* «How may I help you?»                  */
#define UW2_BLD_MSG_MARKET_1    1u   /* «Hello, %s %s!» (fame >= 1000)         */
#define UW2_BLD_MSG_PUB_CARLOTTA 17u /* «Hello %s, would you like some %s?»    */
#define UW2_BLD_MSG_PUB_0       18u  /* «Hey sailor, you'll like our %s!»      */
#define UW2_BLD_MSG_SHIPYARD    77u
#define UW2_BLD_MSG_SHIPYARD_BAN 249u
#define UW2_BLD_MSG_HARBOR      56u
#define UW2_BLD_MSG_HARBOR_NATION 0x19Au /* 410 + nation ("King … is looking for you?") */
#define UW2_BLD_MSG_LODGE       66u
#define UW2_BLD_MSG_PALACE_HOSTILE 443u
#define UW2_BLD_MSG_PALACE_TITLED 444u
#define UW2_BLD_MSG_PALACE_UNTITLED 576u
#define UW2_BLD_MSG_PALACE_COMMONER 84u
#define UW2_BLD_MSG_GUILD       85u
#define UW2_BLD_MSG_BANK_VENICE 97u
#define UW2_BLD_MSG_BANK        98u
#define UW2_BLD_MSG_ITEMSHOP    235u
#define UW2_BLD_MSG_ITEMSHOP_SECRET 764u
#define UW2_BLD_MSG_CHURCH      91u
#define UW2_BLD_MSG_MOSQUE      803u
#define UW2_BLD_MSG_CHURCH_REJECT 90u
#define UW2_BLD_MSG_MOSQUE_REJECT 802u
#define UW2_BLD_MSG_FORTUNE     298u
#define UW2_BLD_MSG_NPC_LOCKED  933u
#define UW2_BLD_MSG_NPC_COLLECTOR 477u
#define UW2_BLD_MSG_NPC_COLLECTOR_CONTRACT 478u
#define UW2_BLD_MSG_NPC_CARTO    493u
#define UW2_BLD_MSG_NPC_CARTO_CONTRACT 494u
#define UW2_BLD_MSG_NPC_TEACHER 750u
#define UW2_BLD_MSG_NPC_RESIDENCE 743u

/* Everything the greeting/mask needs; fields from near data that the port
 * does not have yet are marked [G] and are zero (they do not set the mask bit). */
typedef struct {
    int      mosque;        /* tileset 2 (`0x2D5F9`: CHIP_NO[port] == 2) */
    unsigned port;
    unsigned hero;          /* 0..5 (`uw2_save_protagonist`)                  */
    unsigned port_nation;   /* `[port + 0x13] & 7`                            */
    unsigned hero_nation;   /* `[hero + 0x29] & 0xF`                         */
    unsigned trade_fame;    /* word +0 of the slot's fame record +0x5B6 + 14·hero  */
    unsigned hero_flags28;  /* byte +0x28 of the sailor record (Cartographer: 8)    */
    int      hero_female;   /* byte +0x29 & 0x10 (Pub: Carlotta does not talk)   */
    unsigned rank;          /* byte +0xD of the fame record: 0 — no title         */
    const char *first_name;
    const char *last_name;
    const char *title;      /* `DS:0xC710 + 9·rank` (9 B)                     */
    const char *pub_specialty; /* `DS:0x9A4` (12 strings: rum..fenny)           */
    int      have_fleet;    /* `0xFC4:0x2E8A` != 0                            */
    int      have_crew;     /* `0xFC4:0x12C01` != 0 (Fortune «Mates»)         */
    int      capital;       /* `0xFC4:0xB44C` (0x1B08C) != 0                  */
    int      ban;           /* `[0x0E34] & 2` (Shipyard 249)                  */
    int      used_ships;    /* number of Used Ship records != 0xFF (5 × 8 B)      */
    int      pub_carlotta;  /* `0x27D32` != 0                                 */
    int      pub_waitress;  /* `0x27D72` != 0                                 */
    unsigned tick;          /* time-of-day tick (`[0x737]`)                          */
    int      npc_found;
    unsigned npc_type;      /* 0x13: 0 Collector, 1 Cartographer, 2/3 …       */
    int      npc_contract;  /* `+0x16 & 0x10`                                 */
    int      story;         /* `[0x0F6A]`/`[0x0EE0]` != 0 — 0 in the port for now    */
    unsigned shared_section; /* shared story section, slot +0xBA           */
    unsigned shared_flags;   /* shared flags 16-23, slot +0xBE             */
    unsigned shared_var6;    /* shared variable 6, slot +0xD0              */
    int      pub_full;      /* `[0x0E34] & 1` — 0 in the port for now [G]            */
} uw2_bld_state;

/* MENU.DAT record of the building's main menu (0 — no such building). */
unsigned uw2_bld_menu_record(unsigned building);
/* How many items `bl` shows at `0xFC4:0xB4A4`. */
unsigned uw2_bld_menu_items(unsigned building);
/* GRAPH.DAT frame of the building: building + 6, 20 for a church-mosque. */
unsigned uw2_bld_vendor_graph(unsigned building, const uw2_bld_state *st);
/* Building entry background (`0x8C8F`, argument AX=1): 6×3 steps of three calls
 * A/B/C (64×64) in the area x 96..480, y 8..392 — only colors 0/1 (plane 0
 * mask, bytes 0x3CA0 / 0x3DA0 of record 14 of DATA1.LZW). Returns 1 if the
 * pattern was drawn. */
int uw2_bld_background_draw(uint8_t *canvas, int canvas_w, int canvas_h,
                            const uint8_t *record, size_t size);
/* Mask of unavailable items `DS:0xA554` (bit i = item i unavailable). */
unsigned uw2_bld_mask(unsigned building, const uw2_bld_state *st);
/* Greeting message number; 0 — no greeting. */
unsigned uw2_bld_greeting(unsigned building, const uw2_bld_state *st);
/* Refusal message after which the building closes (0 — none):
 * Shipyard 249, Church/Mosque 90/802, Palace 84, NPC house 933. */
unsigned uw2_bld_reject(unsigned building, const uw2_bld_state *st);
/* Greeting text: MESSAGE.DAT record, `%s` substituted, speaker label
 * `|Name|\n` stripped (`0x8D95` → `0x2DFF:0x5CAE`/`0x5CFA`). Returns out. */
char *uw2_bld_greet_text(const uw2_text_bank *msg, unsigned building,
                         const uw2_bld_state *st, char *out, size_t cap);
/* The port is the capital of one of the 6 nations: slot +0x04D6 + 0x20·nation + 0x0A
 * (country record; `0x5938`, `0x1B08C`). */
int uw2_bld_is_capital(const uint8_t *slot, unsigned port);
/* "Special NPC" record of this port from the image: DS:0x27EA (20 × 0x18),
 * `+0x17 == port`; type `+0x13`, contract flag `+0x16 & 0x10`. 1 — found. */
int uw2_bld_npc_record(const uint8_t *image, size_t image_size, unsigned port,
                       unsigned *type, int *contract);
/* "Alcoholic" specialty string of the bar from the image (DS:0x9A4: 14 pointers). */
const char *uw2_bld_pub_specialty(const uint8_t *image, size_t image_size,
                                  unsigned index);
/* Title for the palace greeting (DS:0xC710 + 9·rank, 9 B; in the image's BSS they are zeros,
 * the runtime source is not yet known to the port [G]). Copies up to 9 characters. */
const char *uw2_bld_title(const uint8_t *image, size_t image_size,
                          unsigned rank, char *out, size_t cap);
/* Carlotta/waitress in this port (table DS:0x29CA, 30 × 0x10):
 * `+0x0B == port`, `+0x0F & 8`; Carlotta also `& 0x40`. */
int uw2_bld_waitress(const uint8_t *image, size_t image_size, unsigned port,
                     int *carlotta, int *other);

#endif /* UW2_BUILDING_H_INCLUDED */

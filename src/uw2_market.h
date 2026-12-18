/* uw2_market.h - port market: Buy Goods / Sell Goods / Market Rate.
 *
 * [D] doc-first (session 25): the logic and states are implemented from the
 * documentation Johanli_161226/uncharted-waters-2-research/game-details/buildings.md,
 * section "Market command dialogue", and from the behavioral oracle
 * dialog-system/scripts/ordinary-dialogue.ts (marketGoods, marketBuyCommand,
 * marketSellCommand, marketRateCommand). Experimentally: spot-checked against our
 * MAIN.EXE (prices by list slot 0x248E3, list 0x24D36, trade 0x24B52,
 * rates 0x24AC3/0x253E6, availability 0x247B8, precheck 0x2480F), the full
 * screen/sequence — not yet. Marker in code — [D].
 *
 * Port metadata record layout: our base `+0x5968` = game bx (`0x59FE`),
 * in Johanli `PORT_METADATA_TABLE = 0x5966`, so their +2 = our +0.
 *   +0x00 Economy (u16)      +0x02 Market investment (u16)
 *   +0x04 Industry (u16)     +0x06 Shipyard investment (u16)
 *   +0x08..+0x0D Support     +0x0E..+0x17 ten rates
 *   +0x18 specialty base     +0x1A specialty id
 *   +0x1B specialty min Econ +0x21 market definition id
 *   +0x24 bar specialty
 */
#ifndef UW2_MARKET_H_INCLUDED
#define UW2_MARKET_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_text.h"

#define UW2_MK_GOODS           46u   /* goods (0..45)                       */
#define UW2_MK_CATEGORIES      10u
#define UW2_MK_MARKETS         13u
#define UW2_MK_LISTED          9u    /* slots in the market definition       */
#define UW2_MK_MAX_GOODS       10u   /* Buy list: 9 + specialty             */
#define UW2_MK_MAX_SHIPS       10u
#define UW2_MK_MAX_ROWS        8u    /* rows of the Market Rate table       */
#define UW2_MK_MAX_LABELS      12u
#define UW2_MK_LABEL           48u
#define UW2_MK_TEXT_MAX        512u

/* Kind of the current step (matches UW2_BA_KIND_* for simple proxying). */
#define UW2_MK_KIND_NONE   0
#define UW2_MK_KIND_MSG    1
#define UW2_MK_KIND_NUM    2
#define UW2_MK_KIND_VIEW   3
#define UW2_MK_KIND_YN     4
#define UW2_MK_KIND_LIST   5

/* Step outcome. */
#define UW2_MK_OUT_DONE    0u
#define UW2_MK_OUT_STILL   1u

/* Market commands (main menu item Market). */
#define UW2_MK_CMD_BUY     0u
#define UW2_MK_CMD_SELL    1u
#define UW2_MK_CMD_INVEST  2u
#define UW2_MK_CMD_RATE    3u

/* Offsets in the slot. */
#define UW2_MK_OFS_META      0x5968u
#define UW2_MK_META_SIZE     0x25u
#define UW2_MK_META_ECON     0x00u
#define UW2_MK_META_MARKET   0x02u
#define UW2_MK_META_IND      0x04u
#define UW2_MK_META_SHIPINV  0x06u
#define UW2_MK_META_RATES    0x0Eu
#define UW2_MK_META_SPECBASE 0x18u
#define UW2_MK_META_SPECID   0x1Au
#define UW2_MK_META_SPECMIN  0x1Bu
#define UW2_MK_META_MARKETID 0x21u

#define UW2_MK_OFS_GOLD      0x060Au
#define UW2_MK_OFS_ITEMS     0x1DC1u
#define UW2_MK_ITEMS         20u
#define UW2_MK_TAX_ITEM      0x23u   /* Tax Permit (P)..(H) = 0x23 + nation  */
#define UW2_MK_OFS_FAME      0x05B6u
#define UW2_MK_FAME_SIZE     14u
#define UW2_MK_FAME_RANK     0x0Du
#define UW2_MK_OFS_SAILOR    0x0612u
#define UW2_MK_SAILOR_SIZE   0x2Au
#define UW2_MK_SAILOR_SKILL  0x28u   /* bit 0 — Negotiation, bit 1 — Accounting */
#define UW2_MK_SAILOR_DUTY   0x26u
#define UW2_MK_SAILOR_NATION 0x29u
#define UW2_MK_SKILL_NEG     0x01u
#define UW2_MK_SKILL_ACC     0x02u
#define UW2_MK_DUTY_BOOK     4u
#define UW2_MK_OFS_ROSTER    0x1D85u
#define UW2_MK_ROSTER_N      30u
#define UW2_MK_ROSTER_END    0xFFu
#define UW2_MK_OFS_FLEETS    0x1DE0u
#define UW2_MK_FLEET_SIZE    0x85u
#define UW2_MK_FLEET_SHIPS   0x2Bu
#define UW2_MK_FLEET_SLOTS   10u
#define UW2_MK_SHIP_SLOT     9u
#define UW2_MK_SHIP_STATUS   0x08u
#define UW2_MK_SHIP_ON       0x10u
#define UW2_MK_SHIP_ON_MASK  0x30u
#define UW2_MK_SHIP_INST     0x07u
#define UW2_MK_OFS_PROV      0x423Eu
#define UW2_MK_PROV_SIZE     0x1Eu
#define UW2_MK_PROV_GOODS    0x16u
#define UW2_MK_PROV_CARGO_N  5u
#define UW2_MK_PROV_QTY      0x0Cu
#define UW2_MK_OFS_SHIPINST  0x47FCu
#define UW2_MK_SHIPINST_SIZE 0x18u
#define UW2_MK_SHIPINST_CAP  0x16u
#define UW2_MK_OFS_PORTS     0x4F40u
#define UW2_MK_PORT_SIZE     20u
#define UW2_MK_PORT_NATION   0x13u

/* Market definitions: `DATA1.015 0x67DC`, 13 records of 0x80 B. */
#define UW2_MK_DEFS_OFS      0x67DCu
#define UW2_MK_DEF_SIZE      0x80u
#define UW2_MK_DEF_BASE      0x00u    /* 46 words — sell price per good       */
#define UW2_MK_DEF_BUY       0x5Cu    /* 9 words — buy price per slot          */
#define UW2_MK_DEF_GOODS     0x6Eu    /* 9 bytes — slot goods, 0xFF — empty */
#define UW2_MK_DEF_MIN       0x77u    /* 9 bytes — min. Economy / 10          */

/* DS strings. */
#define UW2_MK_DS_GOODS      0x092Au  /* 46 word pointers to good names */
#define UW2_MK_DS_CATEGORY   0x0990u  /* 10 word pointers to categories      */
#define UW2_MK_NATION_PLURAL 0xB478u  /* good bytes with "are" (40, 44)      */
#define UW2_MK_DS_PLURAL_ARE 0xB45Cu  /* "are" */
#define UW2_MK_DS_PLURAL_IS  0xB460u  /* "is"  */
#define UW2_MK_DS_DASH       0xB485u  /* "---- " */
#define UW2_MK_DS_DASH2      0xB4B7u  /* " ----" */

/* MESSAGE.DAT message numbers. */
#define UW2_MK_MSG_ASK         3u
#define UW2_MK_MSG_SOLD_OUT    4u
#define UW2_MK_MSG_SPECIAL     5u
#define UW2_MK_MSG_OFFER       6u
#define UW2_MK_MSG_QTY         9u
#define UW2_MK_MSG_ACCEPT      10u
#define UW2_MK_MSG_LOW         11u
#define UW2_MK_MSG_COUNTER     12u
#define UW2_MK_MSG_NO_GOODS    21u
#define UW2_MK_MSG_NO_GOLD     22u
#define UW2_MK_MSG_BARGAIN     23u
#define UW2_MK_MSG_EXPENSIVE   24u
#define UW2_MK_MSG_OK_PRICE    25u
#define UW2_MK_MSG_NO_SPACE    26u
#define UW2_MK_MSG_NO_KINDS    27u
#define UW2_MK_MSG_NO_GOLD2    28u
#define UW2_MK_MSG_PRICE_YN    150u
#define UW2_MK_MSG_RATE_LINE   151u
#define UW2_MK_MSG_RATE_HEAD   379u
#define UW2_MK_MSG_BUY_HEAD    406u
#define UW2_MK_MSG_SELL_HEAD   407u
#define UW2_MK_MSG_SELL_ROW    408u
#define UW2_MK_MSG_TAX_YES     762u
#define UW2_MK_MSG_TAX_NO      763u
#define UW2_MK_MSG_NEG_SKILL   851u
#define UW2_MK_MSG_NEG_YIELD   852u

/* Good in the Buy list (or a Market Rate row). */
typedef struct {
    unsigned id;
    unsigned slot;          /* definition slot 0..8; specialty = the slot
                             * at which the scan stopped (usually 9)  */
    unsigned category;
    unsigned rate;
    unsigned requirement;   /* minimum Economy (already ×10)              */
    unsigned price;         /* buy price per lot (with tax)               */
    int      specialty;     /* 1 — specialty slot                         */
} uw2_mk_good;

/* Ship of the active fleet. */
typedef struct {
    unsigned slot;          /* ship slot index 0..9                       */
    unsigned capacity;
    unsigned used;
    unsigned free_space;
    int      has_empty;     /* there is an empty good slot                */
} uw2_mk_ship;

/* Environment: slot, image, data, and texts. */
typedef struct {
    uint8_t *slot;          /* save slot (write to it)                    */
    unsigned hero;
    unsigned port;
    unsigned port_nation;   /* `[port+0x13] & 7`                          */
    const uint8_t *image;
    size_t image_size;
    const uint8_t *data1_015; /* record 15 of DATA1.LZW (world template)   */
    size_t data1_015_size;
    const uw2_text_bank *msg;   /* MESSAGE.DAT                            */
    const uw2_text_bank *msg2;  /* MESSAGE2.DAT                           */
} uw2_mk_env;

/* Market visit state. */
typedef struct {
    int active;
    unsigned command;       /* UW2_MK_CMD_*                               */
    int kind;               /* UW2_MK_KIND_*                              */
    unsigned msg;           /* shown message number (0 — none)            */
    char text[UW2_MK_TEXT_MAX];
    uint32_t input_max;

    /* list (`KIND_LIST`) */
    unsigned list_type;     /* common list type: 1 Goods, 2 Ship, 4 …    */
    unsigned list_count;
    unsigned list_cursor;
    unsigned list_scroll;
    char list_labels[UW2_MK_MAX_LABELS][UW2_MK_LABEL];
    unsigned list_ids[UW2_MK_MAX_LABELS];

    /* table on parchment (`view_valid`; visible under the list too) */
    int view_valid;
    unsigned view_rows_n;
    char view_header[128];
    char view_rows[UW2_MK_MAX_ROWS][UW2_MK_LABEL + 24];

    /* internal */
    unsigned phase;
    unsigned goods_n;
    uw2_mk_good goods[UW2_MK_MAX_GOODS];
    unsigned sel_good;
    unsigned ship_n;
    uw2_mk_ship ships[UW2_MK_MAX_SHIPS];
    unsigned sel_ship;
    unsigned ask_price;
    unsigned price;
    unsigned neg_F;
    unsigned neg_T;
    unsigned neg_C;
    unsigned neg_sailor;
    int neg_book;           /* negotiator already switched to the accountant */

    /* sale */
    unsigned sell_ship;     /* index into ships[]                         */
    unsigned cargo_n;
    unsigned cargo_slot[5];
    unsigned cargo_price[5];
    unsigned cargo_qty[5];
    unsigned sel_cargo;

    /* market (Rate) */
    unsigned rate_cat;
    unsigned rate_page;
} uw2_mk_state;

void uw2_mk_reset(uw2_mk_state *mk);

/* Start a market command. Returns UW2_MK_OUT_*. With UW2_MK_OUT_DONE the
 * command is immediately finished (e.g., Buy without a ship — silently). */
unsigned uw2_mk_begin(uw2_mk_state *mk, const uw2_mk_env *env,
                      unsigned command);

/* Any key on a message/table. */
unsigned uw2_mk_advance(uw2_mk_state *mk, const uw2_mk_env *env);
/* Numeric input (0..input_max). */
unsigned uw2_mk_input(uw2_mk_state *mk, const uw2_mk_env *env, uint32_t value);
/* YES/NO answer (yes != 0). */
unsigned uw2_mk_answer(uw2_mk_state *mk, const uw2_mk_env *env, int yes);
/* List entry selection (index < 0 — cancel/Esc). */
unsigned uw2_mk_list_select(uw2_mk_state *mk, const uw2_mk_env *env, int index);
/* Cancel (Esc) at a step. */
unsigned uw2_mk_cancel(uw2_mk_state *mk, const uw2_mk_env *env);

/* Reference tables (for tests and UI). id: 0..45; category: 0..9. */
unsigned uw2_mk_category(unsigned goods_id);
const char *uw2_mk_goods_name(const uint8_t *image, size_t image_size,
                              unsigned id);
const char *uw2_mk_category_name(const uint8_t *image, size_t image_size,
                                 unsigned category);

/* Buy price of a good from the definition by list slot (0x248E3):
 * slot < 9 and def.goods[slot] != 0xFF — the slot price; otherwise the specialty.
 * taxfree != 0 removes the 20 % markup. 0 — no data. */
unsigned uw2_mk_buy_price(const uw2_mk_env *env, unsigned def_slot);
/* Sell price of a good (0x2518A): specialty = half the normal price. */
unsigned uw2_mk_sell_price(const uw2_mk_env *env, unsigned goods_id);

#endif /* UW2_MARKET_H_INCLUDED */

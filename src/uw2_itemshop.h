/* uw2_itemshop.h - Item Shop: Buy / Sell (doc-first [D], session 31).
 *
 * Specification: Johanli_161226/uncharted-waters-2-research/game-details/
 * buildings.md "Item Shop command dialogue", "Item Shop presentation" and
 * the behavioural oracle dialog-system/scripts/ordinary-dialogue.ts
 * (itemShopStock, itemShopBuyCommand, itemShopSellCommand). Experimentally:
 * the goods list was checked against our MAIN.EXE (image 0x12F4B / file 0x1854B:
 * at tick 6..8 FOUR bytes of the meta record are read, not only the secret one —
 * see notes/findings/johanli-crosscheck.md). The screen (card on parchment)
 * is functional, pixel layout [G].
 *
 * Slot: inventory +0x1DC1 (20 B, 0xFF — empty), item table +0x7130
 * (100 records of 0x16), gold +0x060A, port meta record +0x5968 + 0x25·port.
 */
#ifndef UW2_ITEMSHOP_H_INCLUDED
#define UW2_ITEMSHOP_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_item.h"
#include "uw2_text.h"

/* Step kind (matches UW2_BA_KIND_* for simple proxying). */
#define UW2_IS_KIND_NONE   0
#define UW2_IS_KIND_MSG    1
#define UW2_IS_KIND_NUM    2
#define UW2_IS_KIND_VIEW   3
#define UW2_IS_KIND_YN     4
#define UW2_IS_KIND_LIST   5

#define UW2_IS_OUT_DONE    0u
#define UW2_IS_OUT_STILL   1u

#define UW2_IS_CMD_BUY     0u
#define UW2_IS_CMD_SELL    1u

#define UW2_IS_MAX_LABELS  20u
#define UW2_IS_LABEL       32u
#define UW2_IS_TEXT_MAX    512u

#define UW2_IS_OFS_GOLD    0x060Au
#define UW2_IS_GOLD_MAX    600000000u
#define UW2_IS_OFS_META    0x5968u
#define UW2_IS_META_SIZE   0x25u
#define UW2_IS_META_ITEMS  0x1Fu   /* 3 ordinary goods: +0x1F..+0x21      */
#define UW2_IS_META_ITEMS_N 3u
#define UW2_IS_META_ITEMS_4 4u    /* tick 6..8: +0x1F..+0x22 (secret 4th) */
#define UW2_IS_LIST_TYPE   13u    /* `0x8D & 0x3F`                       */
#define UW2_IS_OFS_SAILOR  0x0612u
#define UW2_IS_SAILOR_SIZE 0x2Au
#define UW2_IS_SAILOR_CHARM 0x1Au
#define UW2_IS_SAILOR_LUCK  0x1Bu
#define UW2_IS_OFS_INVENTORY 0x1DC1u
#define UW2_IS_INVENTORY   UW2_IT_INVENTORY   /* 20 inventory bytes       */
#define UW2_IS_EMPTY       UW2_IT_EMPTY

/* MESSAGE.DAT messages (raw indices). */
#define UW2_IS_MSG_NO_GOLD   236u
#define UW2_IS_MSG_FULL      237u
#define UW2_IS_MSG_BUY_FIRST 238u
#define UW2_IS_MSG_POOR      239u
#define UW2_IS_MSG_OFFER     240u
#define UW2_IS_MSG_BUY_MORE  242u
#define UW2_IS_MSG_NO_ITEMS  243u
#define UW2_IS_MSG_SELL_FIRST 244u
#define UW2_IS_MSG_SELL_OFFER 245u
#define UW2_IS_MSG_COUNTER   246u
#define UW2_IS_MSG_SELL_MORE 248u
#define UW2_IS_MSG_DUP       332u
#define UW2_IS_MSG_EQUIPPED  333u
#define UW2_IS_MSG_REFUSE    929u

typedef struct {
    uint8_t *slot;
    unsigned hero;
    unsigned port;
    unsigned tick;             /* time-of-day tick 0..71 (slot +0x0009)  */
    const uw2_text_bank *msg;
    const uw2_text_bank *msg2;
    uint32_t *rng;
} uw2_is_env;

typedef struct {
    int active;
    unsigned command;
    int kind;
    unsigned msg;
    char text[UW2_IS_TEXT_MAX];
    unsigned list_type;
    unsigned list_count;
    unsigned list_cursor;
    unsigned list_scroll;
    char list_labels[UW2_IS_MAX_LABELS][UW2_IS_LABEL];
    unsigned list_ids[UW2_IS_MAX_LABELS];
    unsigned phase;
    unsigned prompt;           /* 238/242 for Buy, 244/248 for Sell      */
    unsigned item;             /* selected item number                   */
    unsigned price;            /* buy price (100 × u16 +0x12)            */
    unsigned offer;            /* current sell offer                     */
} uw2_is_state;

void uw2_is_reset(uw2_is_state *st);
unsigned uw2_is_begin(uw2_is_state *st, const uw2_is_env *e, unsigned command);
unsigned uw2_is_advance(uw2_is_state *st, const uw2_is_env *e);
unsigned uw2_is_answer(uw2_is_state *st, const uw2_is_env *e, int yes);
unsigned uw2_is_list_select(uw2_is_state *st, const uw2_is_env *e, int index);
unsigned uw2_is_cancel(uw2_is_state *st, const uw2_is_env *e);

/* Port goods list (for tests/debugging): 1 — record exists. */
int uw2_is_item_name(const uint8_t *slot, unsigned id, char *out, size_t cap);
unsigned uw2_is_item_price(const uint8_t *slot, unsigned id);
unsigned uw2_is_base_offer(const uint8_t *slot, unsigned id);

#endif /* UW2_ITEMSHOP_H_INCLUDED */

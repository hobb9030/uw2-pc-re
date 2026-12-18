/* uw2_harbor.h - Harbor: Supply (doc-first [D], session 25).
 *
 * Rules/formulas — buildings.md "Harbor command dialogue" → Supply
 * (0x2DC3F) and ordinary-dialogue.ts supplyCommand/supplyPrice.
 *
 * Ship/fleet — as in uw2_shipyard. Stocks in the supply record
 * (slot + 0x423E + fleet_slot*0x1E): +0 water u16, +2 food u16, +4 lumber,
 * +6 shot, +0x0C five cargos u16, +0x16 five presence bytes.
 * Water and food are stored in tenths; occupancy =
 * water/10 + food/10 + lumber + shot + five cargos.
 *
 * Port prices (regular, port<100): slot metarecord +0x5968+port*0x25;
 * in Johanli's model the base is 0x5966, so their +0x12/+0x19 are our
 * +0x10/+0x17: food/shot = base*(b+50)/100 (20/120), lumber (90) —
 * at +0x17. Loading: max = min(free, gold/price) for paid ones,
 * water is free. Unloading: max = current amount. Port UI —
 * functional Load/Unload submenus → ship → resource → quantity
 * (the grid geometry is not reproduced, [G]).
 */
#ifndef UW2_HARBOR_H_INCLUDED
#define UW2_HARBOR_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_text.h"

#define UW2_HB_KIND_NONE   0
#define UW2_HB_KIND_MSG    1
#define UW2_HB_KIND_NUM    2
#define UW2_HB_KIND_VIEW   3
#define UW2_HB_KIND_YN     4
#define UW2_HB_KIND_LIST   5
#define UW2_HB_KIND_CHOICE 6

#define UW2_HB_OUT_DONE    0u
#define UW2_HB_OUT_STILL   1u

#define UW2_HB_CMD_SUPPLY  1u
#define UW2_HB_CMD_MOOR    2u

#define UW2_HB_MAX_SHIPS   10u
#define UW2_HB_MAX_LABELS  10u
#define UW2_HB_LABEL       48u
#define UW2_HB_TEXT_MAX    512u

#define UW2_HB_OFS_GOLD      0x060Au
#define UW2_HB_OFS_SAILOR    0x0612u
#define UW2_HB_SAILOR_SIZE   0x2Au
#define UW2_HB_SAILOR_FLEET  0x24u
#define UW2_HB_OFS_FLEETS    0x1DE0u
#define UW2_HB_FLEET_SIZE    0x85u
#define UW2_HB_FLEET_SHIPS   0x2Bu
#define UW2_HB_SHIP_SLOT     9u
#define UW2_HB_SHIP_INST     7u
#define UW2_HB_SHIP_FLAGS    8u
#define UW2_HB_SHIP_ON       0x10u
#define UW2_HB_SHIP_ON_MASK  0x30u
#define UW2_HB_OFS_INST      0x47FCu
#define UW2_HB_INST_SIZE     0x18u
#define UW2_HB_INST_CAP      0x16u
#define UW2_HB_FLEET_LAST    70u

#define UW2_HB_OFS_SUPPLY    0x423Eu
#define UW2_HB_SUPPLY_SIZE   0x1Eu
#define UW2_HB_SUP_WATER     0u
#define UW2_HB_SUP_FOOD      2u
#define UW2_HB_SUP_LUMBER    4u
#define UW2_HB_SUP_SHOT      6u
#define UW2_HB_SUP_GOODS     0x0Cu
#define UW2_HB_SUP_HAVE      0x16u
#define UW2_HB_GOODS_N       5u

#define UW2_HB_OFS_META      0x5968u
#define UW2_HB_META_SIZE     0x25u
#define UW2_HB_META_FOODSHOT 0x10u   /* their +0x12 */
#define UW2_HB_META_LUMBER   0x17u   /* their +0x19 */

/* Reserve (docked) ships: 30 records of 9 B each; supply records — 10..39.
 * Sailor roster — 30 bytes; duty +0x26. */
#define UW2_HB_OF_RESERVE    0x46EEu
#define UW2_HB_RESERVE_N     30u
#define UW2_HB_SHIP_STATUS   0x08u
#define UW2_HB_SHIP_OFF      0x20u
#define UW2_HB_OF_MATE_ROSTER 0x1D85u
#define UW2_HB_MATE_ROSTER_N 30u
#define UW2_HB_SAILOR_DUTY   0x26u
#define UW2_HB_SAILORS       120u
#define UW2_HB_DUTY_CAPTAIN  2u
#define UW2_HB_DUTY_NAV      6u
#define UW2_HB_INST_MAXCREW  0x14u

#define UW2_HB_MSG_NO_GOLD   28u
#define UW2_HB_MSG_WATER     62u
#define UW2_HB_MSG_FOOD      63u
#define UW2_HB_MSG_LUMBER    64u
#define UW2_HB_MSG_SHOT      65u
#define UW2_HB_MSG_HDR       1394u   /* MESSAGE2 394: Water Food Lumber Shot */
#define UW2_HB_MSG_DUMP      1392u   /* MESSAGE2 392: How many %s ... (0-%ld) */
#define UW2_HB_MSG_MOOR_HDR  1395u   /* MESSAGE2 395: Moored Ships */
#define UW2_HB_MSG_MOOR_KEEP 276u
#define UW2_HB_MSG_MOOR_NONE 277u
#define UW2_HB_MSG_MOOR_ONLY 279u
#define UW2_HB_MSG_MOOR_WHICH 280u
#define UW2_HB_MSG_MOOR_MEN  281u
#define UW2_HB_MSG_MOOR_STORED 282u
#define UW2_HB_MSG_MOOR_NODOCK 283u
#define UW2_HB_MSG_MOOR_COMM 284u
#define UW2_HB_MSG_MOOR_NOMATE 285u
#define UW2_HB_MSG_MOOR_READY 286u
#define UW2_HB_MSG_MOOR_SWAP 287u
#define UW2_HB_MSG_MOOR_FULL 288u

#define UW2_HB_GOLD_MAX      600000000u

typedef struct {
    uint8_t *slot;
    unsigned hero;
    unsigned port;
    const uint8_t *image;
    size_t image_size;
    const uw2_text_bank *msg;
    const uw2_text_bank *msg2;
    const uw2_text_bank *menubank;
    uint32_t *rng;
} uw2_hb_env;

typedef struct {
    int active;
    unsigned command;
    int kind;
    unsigned msg;
    char text[UW2_HB_TEXT_MAX];
    uint32_t input_max;

    unsigned list_type, list_count, list_cursor, list_scroll;
    char list_labels[UW2_HB_MAX_LABELS][UW2_HB_LABEL];
    unsigned list_ids[UW2_HB_MAX_LABELS];

    unsigned choice_items;
    unsigned choice_epoch;
    unsigned phase;
    unsigned mode;            /* 0 — Load, 1 — Unload                     */
    unsigned ship_n;
    unsigned ship_slot[UW2_HB_MAX_SHIPS];
    unsigned selected_slot;
    unsigned resource;        /* 0 water, 1 food, 2 lumber, 3 shot             */
    unsigned price;
    unsigned maximum;
    unsigned mo_docked_n;
    unsigned mo_capacity;
    unsigned mo_selected_record;  /* reserve record 10..39               */
} uw2_hb_state;

void uw2_hb_reset(uw2_hb_state *hb);
unsigned uw2_hb_begin(uw2_hb_state *hb, const uw2_hb_env *env,
                      unsigned command);
unsigned uw2_hb_advance(uw2_hb_state *hb, const uw2_hb_env *env);
unsigned uw2_hb_input(uw2_hb_state *hb, const uw2_hb_env *env, uint32_t value);
unsigned uw2_hb_answer(uw2_hb_state *hb, const uw2_hb_env *env, int yes);
unsigned uw2_hb_list_select(uw2_hb_state *hb, const uw2_hb_env *env,
                            int index);
unsigned uw2_hb_choose(uw2_hb_state *hb, const uw2_hb_env *env, int index);
unsigned uw2_hb_cancel(uw2_hb_state *hb, const uw2_hb_env *env);

#endif /* UW2_HARBOR_H_INCLUDED */

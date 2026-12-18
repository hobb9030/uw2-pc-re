/* uw2_shipyard.h - Shipyard (doc-first [D], session 25).
 *
 * In this part: Repair (0x31EE4) per buildings.md "Shipyard command dialogue"
 * and the ordinary-dialogue.ts shipyardRepairCommand oracle.
 *
 * Hero's active fleet ship:
 *   fleet = slot + 0x1DE0 + fleet_id*0x85; ship slots +0x2B, 10×9 B;
 *   active if +8 & 0x30 == 0x10; +0 crew u16, +2 current strength,
 *   +3 maximum, +4 Tacking, +5 Power, +6 guns, +7 instance, +8 flags.
 *   Instance: +0 name (16), +0x11 type.
 *   Model stats: slot +0x4E14 + type*0x0C: +2 Tacking, +3 Power.
 *
 * Repair: units = max - cur - tack - power + model_tack + model_power;
 *   cost = 20*units; 204 — already in order; 205 — price and YES/NO; 206 — refusal;
 *   207 — not enough gold; 1047 (MESSAGE2 47) — done. After each
 *   result the ship list opens again; cancelling the list ends the
 *   command. The list — active ships, label "N: name".
 */
#ifndef UW2_SHIPYARD_H_INCLUDED
#define UW2_SHIPYARD_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_text.h"

#define UW2_SY_KIND_NONE   0
#define UW2_SY_KIND_MSG    1
#define UW2_SY_KIND_NUM    2
#define UW2_SY_KIND_VIEW   3
#define UW2_SY_KIND_YN     4
#define UW2_SY_KIND_LIST   5
#define UW2_SY_KIND_CHOICE 6
#define UW2_SY_KIND_TEXT   7

#define UW2_SY_OUT_DONE    0u
#define UW2_SY_OUT_STILL   1u

#define UW2_SY_CMD_REPAIR  2u
#define UW2_SY_CMD_SELL    3u
#define UW2_SY_CMD_REMODEL 4u

#define UW2_SY_MAX_SHIPS   10u
#define UW2_SY_MAX_LABELS  10u
#define UW2_SY_LABEL       48u
#define UW2_SY_TEXT_MAX    512u
#define UW2_SY_NAME_MAX    16u

/* Slot/fleet/ship. */
#define UW2_SY_OFS_GOLD      0x060Au
#define UW2_SY_OFS_SAILOR    0x0612u
#define UW2_SY_SAILOR_SIZE   0x2Au
#define UW2_SY_SAILOR_FLEET  0x24u
#define UW2_SY_OFS_FLEETS    0x1DE0u
#define UW2_SY_FLEET_SIZE    0x85u
#define UW2_SY_FLEET_SHIPS   0x2Bu
#define UW2_SY_SHIP_SLOT     9u
#define UW2_SY_SHIP_CREW     0u
#define UW2_SY_SHIP_CUR      2u
#define UW2_SY_SHIP_MAX      3u
#define UW2_SY_SHIP_TACK     4u
#define UW2_SY_SHIP_POWER    5u
#define UW2_SY_SHIP_GUNS     6u
#define UW2_SY_SHIP_INST     7u
#define UW2_SY_SHIP_FLAGS    8u
#define UW2_SY_SHIP_GUNTYPE_MASK 7u
#define UW2_SY_SHIP_ON       0x10u
#define UW2_SY_SHIP_ON_MASK  0x30u
#define UW2_SY_OFS_INST      0x47FCu
#define UW2_SY_INST_SIZE     0x18u
#define UW2_SY_INST_TYPE     0x11u
#define UW2_SY_OFS_MODEL     0x4E14u
#define UW2_SY_MODEL_SIZE    0x0Cu
#define UW2_SY_MODEL_TACK    2u
#define UW2_SY_MODEL_POWER   3u
#define UW2_SY_MODEL_BASE    0x0Au
#define UW2_SY_MODEL_MAXCREW 0x04u
#define UW2_SY_MODEL_MINCREW 0x05u
#define UW2_SY_MODEL_CAPACITY 0x06u
#define UW2_SY_MODEL_MAXGUNS 0x08u
#define UW2_SY_INST_BUNKS    0x14u
#define UW2_SY_INST_CAP      0x16u
#define UW2_SY_INST_MATERIAL 0x12u
#define UW2_SY_INSTANCES     40u
#define UW2_SY_GOLD_MAX      600000000u

/* Supply/cargo record of the active ship. */
#define UW2_SY_OFS_SUPPLY    0x423Eu
#define UW2_SY_SUPPLY_SIZE   0x1Eu
#define UW2_SY_SUP_WATER     0u
#define UW2_SY_SUP_FOOD      2u
#define UW2_SY_SUP_LUMBER    4u
#define UW2_SY_SUP_SHOT      6u
#define UW2_SY_SUP_GOODS     0x0Cu
#define UW2_SY_SUP_HAVE      0x16u
#define UW2_SY_SUP_FIGUREHEAD 0x1Du
#define UW2_SY_GOODS_N       5u
#define UW2_SY_SAILOR_DUTY   0x26u
#define UW2_SY_SAILOR_LUCK   0x1Bu
#define UW2_SY_SAILORS       120u
#define UW2_SY_DUTY_NAV      6u

/* Port metadata record (our base; 0x5966 in Johanli). */
#define UW2_SY_OFS_META      0x5968u
#define UW2_SY_META_SIZE     0x25u
#define UW2_SY_META_RATE0    0x0Eu
#define UW2_SY_META_RATES    10u

#define UW2_SY_FLEET_PIRATE0 60u
#define UW2_SY_FLEET_LAST    70u

#define UW2_SY_MSG_NO_WORK   204u
#define UW2_SY_MSG_COST      205u
#define UW2_SY_MSG_REFUSE    206u
#define UW2_SY_MSG_POOR      207u
#define UW2_SY_MSG_DONE      1047u  /* MESSAGE2 47 */
#define UW2_SY_MSG_SELL_ASK  200u
#define UW2_SY_MSG_SELL_OK   201u
#define UW2_SY_MSG_SELL_ONLY 208u
#define UW2_SY_MSG_SELL_FLAG 209u
#define UW2_SY_MSG_SELL_REPL 210u
#define UW2_SY_MSG_SELL_CARGO 211u
#define UW2_SY_MSG_SELL_CREW 212u
#define UW2_SY_MSG_SELL_OFFER 213u
#define UW2_SY_MSG_SELL_BYE  214u
#define UW2_SY_MSG_CARGO     20u
#define UW2_SY_MSG_BUNKS     258u
#define UW2_SY_MSG_GUNSPACE  259u
#define UW2_SY_MSG_OK        260u
#define UW2_SY_MSG_RARE      266u
#define UW2_SY_MSG_FIG_SHIP  267u
#define UW2_SY_MSG_TYPE      268u
#define UW2_SY_MSG_FIG_OFFER 269u
#define UW2_SY_MSG_GUN_SHIP  270u
#define UW2_SY_MSG_GUN_QTY   271u
#define UW2_SY_MSG_GUN_OFFER 272u
#define UW2_SY_MSG_LOAD_SHIP 273u
#define UW2_SY_MSG_LOAD_COST 274u
#define UW2_SY_MSG_RENAME    275u
#define UW2_SY_MSG_GUN_MORE  334u
#define UW2_SY_MSG_GUN_FULL  1020u
#define UW2_SY_MSG_GUN_NONE  1021u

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
} uw2_sy_env;

typedef struct {
    int active;
    unsigned command;
    int kind;
    unsigned msg;
    char text[UW2_SY_TEXT_MAX];
    uint32_t input_max;

    unsigned list_type, list_count, list_cursor, list_scroll;
    char list_labels[UW2_SY_MAX_LABELS][UW2_SY_LABEL];
    unsigned list_ids[UW2_SY_MAX_LABELS];
    unsigned choice_items, choice_epoch;
    char text_input[UW2_SY_NAME_MAX + 1u];
    unsigned text_len, text_max;

    unsigned phase, step;
    unsigned price;
    unsigned sell_replacement;  /* flagship replacement slot; 0xFF — none */
    unsigned remodel_choice;
    unsigned remodel_remaining;
    unsigned remodel_qty;
    unsigned remodel_bunks;
    unsigned remodel_gunspaces;
    unsigned remodel_msg_next;
    unsigned rare_angel, rare_goddess, rare_carronade;
    unsigned ship_n;
    unsigned ship_slot[UW2_SY_MAX_SHIPS];
    unsigned selected_slot;
} uw2_sy_state;

void uw2_sy_reset(uw2_sy_state *sy);
unsigned uw2_sy_begin(uw2_sy_state *sy, const uw2_sy_env *env,
                      unsigned command);
unsigned uw2_sy_advance(uw2_sy_state *sy, const uw2_sy_env *env);
unsigned uw2_sy_input(uw2_sy_state *sy, const uw2_sy_env *env, uint32_t value);
unsigned uw2_sy_answer(uw2_sy_state *sy, const uw2_sy_env *env, int yes);
unsigned uw2_sy_list_select(uw2_sy_state *sy, const uw2_sy_env *env,
                            int index);
unsigned uw2_sy_choose(uw2_sy_state *sy, const uw2_sy_env *env, int index);
unsigned uw2_sy_cancel(uw2_sy_state *sy, const uw2_sy_env *env);
unsigned uw2_sy_text_input(uw2_sy_state *sy, const uw2_sy_env *env, int ch);
unsigned uw2_sy_text_backspace(uw2_sy_state *sy, const uw2_sy_env *env);
unsigned uw2_sy_text_commit(uw2_sy_state *sy, const uw2_sy_env *env);
unsigned uw2_sy_text_cancel(uw2_sy_state *sy, const uw2_sy_env *env);

#endif /* UW2_SHIPYARD_H_INCLUDED */

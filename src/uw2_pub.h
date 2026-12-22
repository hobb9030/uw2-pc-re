/* uw2_pub.h - Pub and shared hiring (doc-first [D], session 25).
 *
 * Sources: Johanli_161226/.../game-details/buildings.md "Pub command
 * dialogue" (Recruit/Dismiss/Treat/Meet/Hire, shared hiring 0x26EEE, 0x2C116..),
 * sailors.md (sailor records, loyalty, hiring), the oracle
 * dialog-system/scripts/ordinary-dialogue.ts (localSailors,
 * sailorIntroduction, sailorHireCommand, pubRecruitCrewCommand,
 * pubTreatCommand, sailorTreatCommand).
 *
 * Spot-checked against our MAIN.EXE: intro 0x26843 (file 0x2BE43) — 41, then
 * 42 "I am" + 137/138 (arguments 137: name, class MENU 11, nation; in the oracle
 * nation and class are swapped), 43 for a wanderer; drink table DS:0x9A4 —
 * 14 pointers, prices DS:0x9C0 (14 bytes), not 12; for hiring/loyalty see
 * notes/findings/pub.md.
 *
 * Not ported in this part: Waitress (4) and Gamble (5); story/atmosphere
 * additions to Treat (king's invitation, rumors, advice) — [G].
 */
#ifndef UW2_PUB_H_INCLUDED
#define UW2_PUB_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_text.h"

#define UW2_PB_MAX_PATRONS 120u
#define UW2_PB_MAX_SHIPS   10u
#define UW2_PB_MAX_LABELS  120u
#define UW2_PB_LABEL       48u
#define UW2_PB_TEXT_MAX    512u

/* Step kind (matches UW2_BA_KIND_* for simple proxying). */
#define UW2_PB_KIND_NONE   0
#define UW2_PB_KIND_MSG    1
#define UW2_PB_KIND_NUM    2
#define UW2_PB_KIND_VIEW   3
#define UW2_PB_KIND_YN     4
#define UW2_PB_KIND_LIST   5
#define UW2_PB_KIND_CHOICE 6

#define UW2_PB_OUT_DONE    0u
#define UW2_PB_OUT_STILL   1u
/* Extension: explicit duel call from the patron submenu (the original hides Duel). */
#define UW2_PB_OUT_DUEL    2u

/* Pub menu items (MENU.DAT 15). */
#define UW2_PB_CMD_RECRUIT 0u
#define UW2_PB_CMD_DISMISS 1u
#define UW2_PB_CMD_TREAT   2u
#define UW2_PB_CMD_MEET    3u
#define UW2_PB_CMD_WAITRESS 4u
#define UW2_PB_CMD_GAMBLE  5u
#define UW2_PB_CMD_LODGE_HIRE 6u  /* shared hiring from Lodge Gossip (MENU 3 Hire) */

/* Waitress (waitresses.md, buildings.md Waitress; MENU 13/14/44/45). */
#define UW2_PB_OFS_WAITRESS   0x1BA2u
#define UW2_PB_WAITRESS_N     30u
#define UW2_PB_WAITRESS_SIZE  0x10u
#define UW2_PB_W_NAME         0x00u
#define UW2_PB_W_PORT         0x0Bu
#define UW2_PB_W_FAVOR        0x0Cu
#define UW2_PB_W_TARGET       0x0Du
#define UW2_PB_W_DAYS         0x0Eu
#define UW2_PB_W_FLAGS        0x0Fu
#define UW2_PB_W_F_ELIG       0x08u
#define UW2_PB_W_F_CARLOTTA   0x40u
#define UW2_PB_W_F_LOW        0x01u
#define UW2_PB_W_PREF_MASK    3u
#define UW2_PB_W_PREF_SHIFT   4u
#define UW2_PB_OFS_ITEMS      0x1DC1u
#define UW2_PB_ITEMS_N        20u
#define UW2_PB_OFS_ITEMTABLE  0x7130u
#define UW2_PB_ITEM_SIZE      0x16u
#define UW2_PB_ITEM_COUNT     100u
#define UW2_PB_ITEM_RATING    0x14u
#define UW2_PB_ITEM_FLAGS     0x15u
#define UW2_PB_ITEM_TYPE_MASK 0x0Fu
#define UW2_PB_ITEM_ACCESSORY 0x0Au
#define UW2_PB_ITEM_TREASURE  0x0Bu
#define UW2_PB_OFS_DISC       0x6E74u
#define UW2_PB_DISC_N         100u
#define UW2_PB_DISC_SIZE      7u
#define UW2_PB_DISC_DIFF      5u
#define UW2_PB_DISC_FLAGS     6u
#define UW2_PB_DISC_HIDDEN    0x80u
#define UW2_PB_DISC_KNOWN     0x20u
#define UW2_PB_OFS_STORY_SEC  0xBAu
#define UW2_PB_OFS_STORY_SUB  0xBBu
#define UW2_PB_DAY_WAITRESS   0x40u
#define UW2_PB_MENU_WAITRESS  14u
#define UW2_PB_MENU_ASK       13u
#define UW2_PB_MENU_CLASS0    44u
#define UW2_PB_MENU_CLASS1    45u
#define UW2_PB_MSG_WAIT_TIP   146u
#define UW2_PB_MSG_WAIT_POOR  147u
#define UW2_PB_MSG_STORY_NONE 312u
#define UW2_PB_MSG_STORY_OK   313u
#define UW2_PB_MSG_STORY_TYPE 314u  /* + (type & 7), up to 320 */
#define UW2_PB_MSG_GIFT_HAPPY 321u
#define UW2_PB_MSG_GIFT_ACC   322u
#define UW2_PB_MSG_GIFT_TRE   323u
#define UW2_PB_MSG_GIFT_EVERY 324u
#define UW2_PB_MSG_GIFT_KISS  325u
#define UW2_PB_MSG_GIFT_330   330u
#define UW2_PB_MSG_GIFT_331   331u
#define UW2_PB_MSG_ASK_INTRO  398u
#define UW2_PB_MSG_ASK_UNKNOWN 399u
#define UW2_PB_MSG_ASK_SECRET 403u
#define UW2_PB_MSG_ASK_PORT0  642u  /* + port */
#define UW2_PB_MSG_INV_BUSY   533u
#define UW2_PB_MSG_INV_COUNTRY 534u
#define UW2_PB_MSG_INV_CLASS  535u
#define UW2_PB_MSG_INV_DAYS   536u
#define UW2_PB_MSG_INV_YET    537u
#define UW2_PB_MSG_INV_DONE   538u

/* Slot. */
#define UW2_PB_OFS_GOLD      0x060Au
#define UW2_PB_OFS_FAME      0x05B6u
#define UW2_PB_FAME_SIZE     14u
#define UW2_PB_FAME_RANK     0x0Du
#define UW2_PB_OFS_SAILOR    0x0612u
#define UW2_PB_SAILOR_SIZE   0x2Au
#define UW2_PB_SAILOR_FIRST  0u
#define UW2_PB_SAILOR_LAST   9u
#define UW2_PB_SAILOR_ATTR   0x14u
#define UW2_PB_SAILOR_ATTR_N 8u
#define UW2_PB_SAILOR_NAVL   0x1Cu
#define UW2_PB_SAILOR_BATL   0x1Du
#define UW2_PB_SAILOR_LOYAL  0x23u
#define UW2_PB_SAILOR_FLEET  0x24u
#define UW2_PB_SAILOR_PORT   0x25u
#define UW2_PB_SAILOR_DUTY   0x26u
#define UW2_PB_SAILOR_PERS   0x27u
#define UW2_PB_SAILOR_STATUS 0x29u
#define UW2_PB_SAILOR_COUNT  120u
#define UW2_PB_SAILOR_CHARM  0x1Au
#define UW2_PB_SAILOR_LEADER 0x14u
#define UW2_PB_PERS_PUB      0x10u
#define UW2_PB_PERS_GROUP    0x40u
#define UW2_PB_STATUS_ELIG   0x20u
#define UW2_PB_OFS_FLEETS    0x1DE0u
#define UW2_PB_FLEET_SIZE    0x85u
#define UW2_PB_FLEET_SHIPS   0x2Bu
#define UW2_PB_SHIP_SLOT     9u
#define UW2_PB_SHIP_SIZE     0x18u
#define UW2_PB_SHIP_ON       0x10u
#define UW2_PB_SHIP_ON_MASK  0x30u
#define UW2_PB_OFS_SHIPINST  0x47FCu
#define UW2_PB_SHIP_BUNKS    0x14u
#define UW2_PB_OFS_PROV      0x423Eu
#define UW2_PB_PROV_SIZE     0x1Eu
#define UW2_PB_PROV_HEALTH   0x1Cu
#define UW2_PB_OFS_DAYFLAGS  0x0Cu
#define UW2_PB_DAY_RECRUIT   0x01u
#define UW2_PB_OFS_PORTMETA  0x4F40u
#define UW2_PB_PORT_SIZE     20u
#define UW2_PB_OFS_META      0x5968u
#define UW2_PB_META_SIZE     0x25u
#define UW2_PB_META_ECON     0x00u
#define UW2_PB_META_BAR      0x24u
#define UW2_PB_OFS_ROSTER    0x1D85u
#define UW2_PB_ROSTER_N      30u
#define UW2_PB_OFS_WAGES     0x1DA3u
#define UW2_PB_DUTY_NONE     0u
#define UW2_PB_DUTY_NAV      6u
#define UW2_PB_FLEET_LAST_PIRATE 70u
#define UW2_PB_FLEET_PIRATE0 60u
#define UW2_PB_GOLD_MAX      600000000u

/* DS tables of the image. */
#define UW2_PB_DS_ABILITIES  0x0372u  /* Leadership..Charm, 7 consecutive rows   */
#define UW2_PB_DS_DRINKS     0x09A4u  /* 14 pointer words                  */
#define UW2_PB_DS_DRINKPRICE 0x09C0u  /* 14 price bytes                         */
#define UW2_PB_DS_DRINKS_N   14u
#define UW2_PB_DS_ABILITY_N  7u
#define UW2_PB_DS_FLEETNATION 0x0A2Cu /* 0 Portugal .. 6 Piracy              */
#define UW2_PB_DS_DUTIES     0x0A1Eu  /* 0 empty, 1 Commodore .. 6 Navigator */
#define UW2_PB_DS_DUTY_N     7u
#define UW2_PB_MENU_FAME     10u      /* MENU.DAT 10: Merchant/Pirate/Adventurer */
#define UW2_PB_MENU_CLASS    11u      /* MENU.DAT 11: Fleet/Merchant Fleet/... */
#define UW2_PB_MENU_PATRON   12u      /* MENU.DAT 12: Treat/Gossip/Hire/Duel */
#define UW2_PB_PATRON_ITEMS  3u       /* original: Treat/Gossip/Hire; Duel hidden */

/* Message numbers. */
#define UW2_PB_MSG_REC_FULL   29u
#define UW2_PB_MSG_REC_POOR   30u
#define UW2_PB_MSG_NO_GOLD    28u
#define UW2_PB_MSG_REC_WARN   31u
#define UW2_PB_MSG_REC_ASK    32u
#define UW2_PB_MSG_REC_CALL   33u
#define UW2_PB_MSG_NOBODY     39u
#define UW2_PB_MSG_LOUNGE_TIP 38u
#define UW2_PB_MSG_REC_FULLMEN 121u
#define UW2_PB_MSG_REC_PART   122u
#define UW2_PB_MSG_REC_NONE   123u
#define UW2_PB_MSG_INTRO_PUB  41u
#define UW2_PB_MSG_INTRO_IAM  42u
#define UW2_PB_MSG_INTRO_VAG  43u
#define UW2_PB_MSG_INTRO_DUTY 137u
#define UW2_PB_MSG_INTRO_ROLE 138u
#define UW2_PB_MSG_OWN0       134u
#define UW2_PB_MSG_PIRATE0    859u
#define UW2_PB_MSG_TREAT_ME   44u
#define UW2_PB_MSG_TREAT_NO   45u
#define UW2_PB_MSG_TREAT_BRAG 46u
#define UW2_PB_MSG_TREAT_KNAP 139u
#define UW2_PB_MSG_TREAT_861  861u
#define UW2_PB_MSG_TREAT_NOGOLD 76u
#define UW2_PB_MSG_TREAT_P19  19u
#define UW2_PB_MSG_TREAT_FAME0 36u
#define UW2_PB_MSG_TREAT_FAME1 132u
#define UW2_PB_MSG_TREAT_FAME2 133u
#define UW2_PB_MSG_HIRE_PROMPT 48u
#define UW2_PB_MSG_HIRE_NOTJOB 49u
#define UW2_PB_MSG_HIRE_ROSTER 140u
#define UW2_PB_MSG_HIRE_LOY    141u
#define UW2_PB_MSG_HIRE_WAGE   142u
#define UW2_PB_MSG_HIRE_NO     143u
#define UW2_PB_MSG_HIRE_YES    144u
#define UW2_PB_MSG_HIRE_FAIL   145u
#define UW2_PB_MSG_DISMISS_ASK 858u
#define UW2_PB_MSG_DISMISS_YN  231u
#define UW2_PB_MSG_ASSIGN_857  857u
#define UW2_PB_MSG_MEET_DRINK  47u
#define UW2_PB_MSG_MEET_SAILOR 570u
#define UW2_PB_MSG_MEET_NONE   571u
#define UW2_PB_MSG_REC_AMOUNT  1374u  /* MESSAGE2 374 */

/* Pub visit (lives between commands while the building is open). */
typedef struct {
    unsigned enthusiasm;      /* E = floor(Charm/3) on entry, Treat raises it */
    int valid;
} uw2_pb_visit;

/* Environment: slot, data, texts, PRNG, visit state. */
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
    uw2_pb_visit *visit;
} uw2_pb_env;

typedef struct {
    int active;
    unsigned command;         /* UW2_PB_CMD_*                         */
    int kind;                 /* UW2_PB_KIND_*                        */
    unsigned msg;
    char text[UW2_PB_TEXT_MAX];
    uint32_t input_max;

    unsigned list_type, list_count, list_cursor, list_scroll;
    char list_labels[UW2_PB_MAX_LABELS][UW2_PB_LABEL];
    unsigned list_ids[UW2_PB_MAX_LABELS];

    unsigned choice_record, choice_items;
    unsigned choice_order;   /* 1 — nation names DS:0xA2C, otherwise MENU.DAT */
    unsigned choice_mask;    /* unavailable submenu items              */
    unsigned choice_epoch;   /* menu-open counter (cursor reset)   */

    unsigned phase, step;

    /* ships (hire/dismiss) */
    unsigned ship_n;
    unsigned ship_slot[UW2_PB_MAX_SHIPS];
    unsigned ship_old[UW2_PB_MAX_SHIPS];
    unsigned ship_bunks[UW2_PB_MAX_SHIPS];
    unsigned ship_crew[UW2_PB_MAX_SHIPS];
    unsigned sel_ship;
    unsigned pending_crew;
    unsigned free_capacity;
    unsigned price;
    unsigned available;
    unsigned maximum;
    unsigned hired;
    unsigned placing;

    /* patrons/hiring */
    unsigned patron_n;
    unsigned patron_ids[UW2_PB_MAX_PATRONS];
    unsigned patron;
    unsigned intro_after;     /* 0 — patron list, 1 — submenu     */
    unsigned intro_step;
    unsigned hire_result;     /* 0..3 — failures, 4 — success             */
    unsigned hire_wage;
    unsigned treat_step;
    unsigned treat_extra;     /* 1 — after answer 46/139              */
    char treat_best[24];
    int pub;                  /* 1 — Pub (loyalty >30), 0 — Lodge  */

    /* waitress */
    unsigned waitress;        /* record index 0..29                    */
    unsigned story_type;
    unsigned story_pref;
    unsigned gift_reaction;   /* 322/323/324 or 0                     */
    unsigned gift_kiss;       /* 1 — after gift 325                 */
    unsigned inv_nation;      /* selected investigation nation 0..6     */
} uw2_pb_state;

void uw2_pb_reset(uw2_pb_state *pb);
/* Start a Pub command. UW2_PB_OUT_* */
unsigned uw2_pb_begin(uw2_pb_state *pb, const uw2_pb_env *env,
                      unsigned command);
unsigned uw2_pb_advance(uw2_pb_state *pb, const uw2_pb_env *env);
unsigned uw2_pb_input(uw2_pb_state *pb, const uw2_pb_env *env, uint32_t value);
unsigned uw2_pb_answer(uw2_pb_state *pb, const uw2_pb_env *env, int yes);
unsigned uw2_pb_list_select(uw2_pb_state *pb, const uw2_pb_env *env,
                            int index);
unsigned uw2_pb_choose(uw2_pb_state *pb, const uw2_pb_env *env, int index);
unsigned uw2_pb_cancel(uw2_pb_state *pb, const uw2_pb_env *env);
/* Start shared hiring of the already selected sailor (Lodge Gossip→Hire). */
unsigned uw2_pb_begin_hire(uw2_pb_state *pb, const uw2_pb_env *env,
                           unsigned sailor, int pub);

/* Opt-in Pub Duel extension. Default 0 — the original 3 items;
 * the interactive city turns it on, headless tests see the original. */
void uw2_pb_set_duel_enabled(int enabled);
unsigned uw2_pb_patron_item_count(void);

/* Bar drink table (DS:0x9A4 — 14 names, DS:0x9C0 — 14 prices). */
const char *uw2_pb_drink_name(const uint8_t *image, size_t image_size,
                              unsigned index);
unsigned uw2_pb_drink_price(const uint8_t *image, size_t image_size,
                            unsigned index);

#endif /* UW2_PUB_H_INCLUDED */

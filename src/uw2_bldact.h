/* uw2_bldact.h - main building menu item actions (session 23).
 *
 * Everything is taken from the code; a report with the commands is in `notes/findings/port-screen.md` §42.
 *
 * What is already ported (church/mosque and bank + entrance reputation check):
 *   Church  `0x2D63C` (handler `DS:0xA9F8+40` = `0x1E5F:0xF0DF`):
 *     Pray   `0x2D4A8`: 92 + 712·mosque; the FIRST Pray per visit (flag
 *            `[0xC76C]`, set to 1 on entry `0x2D6D0`) gives Luck +=
 *            random(2), no higher than 100 (`0x4B54`), then the flag is 0.
 *     Donate `0x2D4F0`: 93 + 712·mosque (with 0 gold — 28 "no gold");
 *            input `0x5742(0, gold)`; 0/cancel — exit; otherwise
 *            q = gold / amount; q > 10 → 94, otherwise 95; in the 95 branch, if
 *            amount ≥ 100·(random(5)+1), Luck = min(100, Luck − q + 11);
 *            gold −= amount; message window and wait for a key.
 *     exit: 96 + 712·mosque.
 *   Bank    `0x29B46` (handler `0x1E5F:0xB556`):
 *     Deposit  `0x295F2`: gold ≤ 1000 → 100; balance ≥ 1 000 000 → 101;
 *              balance < 0 → 102; maximum = min(gold, 1 000 000 − balance);
 *              balance ≠ 0 → 103 (otherwise 104); 105 — input; 106; 103 (new
 *              balance); gold −= amount.
 *     Withdraw `0x29763`: balance ≤ 0 → 104; gold > 599 999 900 → 107;
 *              103; 108 — input ≤ balance; gold + amount > 600 000 000 → 109;
 *              110; 103 (remaining); gold += amount.
 *     Borrow   `0x2988F`: balance > 0 → 111; rank `Fame+0x0D`; credit:
 *              balance word > −100·rank² − 10, otherwise 113; gold ≥ 1 000 000
 *              → 112 (and still continues); credit = 10 000·rank² + balance +
 *              1 000 → 114; 115 — input; 116; 117; balance −= amount.
 *     Repay    `0x299F9`: balance ≥ 0 → 118; debt = −balance → 149; 119 —
 *              input ≤ min(debt, gold); 120; remaining debt → 149 and 117,
 *              otherwise 382; balance += amount.
 *     exit: 164.
 *   Entry   `0x1B472`..`0x1B4F9`: buildings 3/5/7/10 and nation 6 (pirates) skip the check;
 *     fame `Fame[+6+nation]` ≥ 0x50 — as well; otherwise
 *     `random(3) == 0` and `random(100) > fame+0x14` → `0x1B237` (839/840,
 *     the building handler is NOT called), otherwise 838 "Commodore, be careful.
 *     This is a %s port." (nation name `DS:0xA3A`) and the handler.
 *   Account: slot save +0x060E (word, hundreds) and +0x0610 (remainder):
 *     balance = word·100 + remainder; writing — `trunc(B/100)`, for B < 0 also
 *     −1 (floor), remainder = B − 100·word (0..100).
 *   Gold: slot +0x060A (32 bits); rank: `Fame+0x0D`; Luck: hero sailor
 *     +0x1B (`slot +0x0612 + 0x2A·hero`).
 */
#ifndef UW2_BLDACT_H_INCLUDED
#define UW2_BLDACT_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_market.h"
#include "uw2_pub.h"
#include "uw2_shipyard.h"
#include "uw2_harbor.h"
#include "uw2_itemshop.h"
#include "uw2_text.h"

#define UW2_BA_TEXT_MAX    512u

/* Current step type: a message waiting for a key or a numeric input. */
#define UW2_BA_KIND_NONE   0
#define UW2_BA_KIND_MSG    1
#define UW2_BA_KIND_NUM    2
#define UW2_BA_KIND_VIEW   3     /* its own action screen (Port Info etc.) */
#define UW2_BA_KIND_YN     4     /* YES/NO question (`0xFC4:0x4529`)          */
#define UW2_BA_KIND_CHOICE 5     /* submenu of names (Guild: 6 nations)        */
#define UW2_BA_KIND_LIST   6     /* list (Fortune Mates: type 9)           */
#define UW2_BA_KIND_TEXT   7     /* string input (Shipyard Rename)           */

/* Screens (kind == VIEW). */
#define UW2_BA_VIEW_NONE     0
#define UW2_BA_VIEW_PORTINFO 1   /* Lodge Port Info `0x2EA96`               */
#define UW2_BA_VIEW_GUILD_COUNTRY 2 /* Guild Country Info, screen 0x2D99D   */
#define UW2_BA_VIEW_MARKET   3   /* Market Rate: parchment with a table [D]    */

/* Mode: what is running. */
#define UW2_BA_MODE_NONE    0
#define UW2_BA_MODE_ITEM    1   /* building menu item                     */
#define UW2_BA_MODE_ENTRY   2   /* entry check message (838/839/840) */
#define UW2_BA_MODE_FAREWELL 3  /* farewell message on exit        */

/* Step outcome (returned by uw2_ba_advance/input/cancel). */
#define UW2_BA_OUT_DONE   0     /* action finished (back to the menu/greeting) */
#define UW2_BA_OUT_STILL  1     /* next step shown                        */
#define UW2_BA_OUT_CLOSE  2     /* close the building (entry brawl, farewell)       */
#define UW2_BA_OUT_GREETING 3   /* entry warning cleared — greeting+menu */
#define UW2_BA_OUT_DUEL   4     /* extension: a duel was requested (duel_sailor)    */

/* Entry check outcome. */
#define UW2_BA_ENTRY_NONE  0
#define UW2_BA_ENTRY_WARN  1    /* 838, then the building handler */
#define UW2_BA_ENTRY_BRAWL 2    /* 839/840, the handler is not called */

#define UW2_BA_DS_OFFSET   0x36570u
#define UW2_BA_DS_NATIONS  0x0A3Au   /* 7 pointer words (DS:0xA3A) */
#define UW2_BA_NATION_N    7u

/* Slot: offsets (the same as in uw2_save.h). */
#define UW2_BA_OFS_GOLD    0x060Au
#define UW2_BA_OFS_ACCT_W  0x060Eu
#define UW2_BA_OFS_ACCT_R  0x0610u
#define UW2_BA_OFS_FAME    0x05B6u
#define UW2_BA_FAME_SIZE   14u
#define UW2_BA_FAME_RANK   0x0Du
#define UW2_BA_FAME_NATION 6u        /* fame by nation +0x06.. */
#define UW2_BA_OFS_SAILOR  0x0612u
#define UW2_BA_SAILOR_SIZE 0x2Au
#define UW2_BA_SAILOR_LUCK 0x1Bu
#define UW2_BA_SAILOR_LAST 9u
#define UW2_BA_OFS_PORTMETA 0x5968u  /* 130 x 0x25 (37) — port metarecords  */
#define UW2_BA_PORTMETA_SIZE 0x25u
#define UW2_BA_OFS_COUNTRY  0x04D6u  /* 6 country records of 0x20             */
#define UW2_BA_COUNTRY_SIZE 0x20u
#define UW2_BA_OFS_ROSTER   0x1D85u  /* 30 sailor bytes `DS:0x2BAD`        */
#define UW2_BA_ROSTER_SIZE  30u
#define UW2_BA_LIST_TYPE_MATES 9u    /* list type `0x89 & 0x3F`            */
#define UW2_BA_LIST_TYPE_GOSSIP 6u   /* Lodge Gossip list `0x86 & 0x3F`   */
#define UW2_BA_DS_DRINKS    0x09A4u  /* 14 pointers: drink names     */
#define UW2_BA_DS_DRINKS_N  14u
#define UW2_BA_DS_DUTIES    0x0A1Eu  /* 7 pointers: positions              */
#define UW2_BA_MENU_GOSSIP  3u       /* MENU.DAT: Meet / Hire / Duel         */
#define UW2_BA_GOSSIP_ITEMS 2u       /* only Meet / Hire are shown      */
#define UW2_BA_SAILOR_COUNT 120u
#define UW2_BA_SAILOR_PORT  0x25u
#define UW2_BA_SAILOR_FLEET 0x24u
#define UW2_BA_SAILOR_DUTY  0x26u
#define UW2_BA_SAILOR_PERS  0x27u
#define UW2_BA_SAILOR_STATUS 0x29u
#define UW2_BA_FLEET_LAST_PIRATE 0x46u
#define UW2_BA_LIST_ACTION_MATES 0u
#define UW2_BA_LIST_ACTION_GOSSIP 1u
#define UW2_BA_CHOICE_GUILD 0u
#define UW2_BA_CHOICE_GOSSIP 1u
#define UW2_BA_CHOICE_MENU 2u    /* menu from MENU.DAT: choice_record/choice_items */
#define UW2_BA_CHOICE_ORDER 3u   /* nation names DS:0xA2C: choice_items (6/7) */
#define UW2_BA_CHOICE_LABELS 4u  /* prepared labels in list_labels (Harbor) */

#define UW2_BA_LIST_LABELS 120u
#define UW2_BA_LIST_IDS    120u
#define UW2_BA_LIST_LABEL  48u
#define UW2_BA_PORTMETA_SUPPORT 8u   /* 6 Support bytes by nation            */

/* MESSAGE.DAT message numbers (raw indices; verified with `msgs.py`). */
#define UW2_BA_MSG_NO_GOLD        28u
#define UW2_BA_MSG_INVEST_CAPITAL 2u     /* «You can't invest in %s …»        */
#define UW2_BA_MSG_INVEST_MAX     7u
#define UW2_BA_MSG_INVEST_WELCOME 8u
#define UW2_BA_MSG_INVEST_BYE     13u
#define UW2_BA_MSG_INVEST_SMALL   14u    /* 1..499                            */
#define UW2_BA_MSG_INVEST_MED     15u    /* 500..9999                         */
#define UW2_BA_MSG_INVEST_BIG     16u    /* ≥ 10000                           */
#define UW2_BA_MSG_CHURCH_PRAY    92u
#define UW2_BA_MSG_CHURCH_PROMPT  93u
#define UW2_BA_MSG_CHURCH_SMALL   94u
#define UW2_BA_MSG_CHURCH_LARGE   95u
#define UW2_BA_MSG_CHURCH_BYE     96u
#define UW2_BA_MSG_MOSQUE_OFFSET  712u   /* 0x2C8: mosque = church + 712 */
#define UW2_BA_MSG_BANK_DEP_GOLD  100u   /* «You don't have any gold…»   */
#define UW2_BA_MSG_BANK_DEP_MAX   101u
#define UW2_BA_MSG_BANK_DEP_DEBT  102u
#define UW2_BA_MSG_BANK_BALANCE   103u
#define UW2_BA_MSG_BANK_EMPTY     104u
#define UW2_BA_MSG_BANK_DEP_ASK   105u
#define UW2_BA_MSG_BANK_DEP_OK    106u
#define UW2_BA_MSG_BANK_WD_RICH   107u
#define UW2_BA_MSG_BANK_WD_ASK    108u
#define UW2_BA_MSG_BANK_WD_CARRY  109u
#define UW2_BA_MSG_BANK_WD_OK     110u
#define UW2_BA_MSG_BANK_BOR_SAV   111u
#define UW2_BA_MSG_BANK_BOR_RICH  112u
#define UW2_BA_MSG_BANK_BOR_CREDIT 113u
#define UW2_BA_MSG_BANK_BOR_LINE  114u
#define UW2_BA_MSG_BANK_BOR_ASK   115u
#define UW2_BA_MSG_BANK_BOR_OK    116u
#define UW2_BA_MSG_BANK_BOR_WARN  117u
#define UW2_BA_MSG_BANK_REP_NONE  118u
#define UW2_BA_MSG_BANK_REP_ASK   119u
#define UW2_BA_MSG_BANK_REP_OK    120u
#define UW2_BA_MSG_BANK_DEBT      149u
#define UW2_BA_MSG_BANK_BYE       164u
#define UW2_BA_MSG_BANK_REP_PAID  382u
#define UW2_BA_MSG_ENTRY_WARN     838u
#define UW2_BA_MSG_ENTRY_BRAWL    839u
#define UW2_BA_MSG_ENTRY_BRAWL2   840u
#define UW2_BA_MSG_FORTUNE_ASK    299u   /* «It will cost you 50 gold…»       */
#define UW2_BA_MSG_FORTUNE_POOR   300u
#define UW2_BA_MSG_FORTUNE_SEAT   301u
#define UW2_BA_MSG_FORTUNE_LIFE   302u   /* 302 + Luck/25 (302..306)          */
#define UW2_BA_MSG_FORTUNE_NAV    545u   /* «You need %d more experience…»    */
#define UW2_BA_MSG_FORTUNE_BAT    546u
#define UW2_BA_MSG_FORTUNE_FAME   547u
#define UW2_BA_MSG_FORTUNE_NOBLE  754u
#define UW2_BA_MSG_FORTUNE_LOVE   326u  /* «It seems a girl called %s…»     */
#define UW2_BA_MSG_FORTUNE_LOVE2  327u  /* 50..79 favor                     */
#define UW2_BA_MSG_FORTUNE_LOVE3  328u  /* 0..49 favor                      */
#define UW2_BA_MSG_FORTUNE_NOLOVE 329u  /* no suitable waitress        */
#define UW2_BA_MSG_GUILD_ASK      162u  /* «Which country…»                 */
#define UW2_BA_MSG_GUILD_PAY      86u   /* «Will you pay 100 gold…»         */
#define UW2_BA_MSG_GUILD_NO       87u
#define UW2_BA_MSG_GUILD_POOR     163u
#define UW2_BA_MSG_GUILD_TARGET   88u   /* «It seems %s is out to get %s.»  */
#define UW2_BA_MSG_GUILD_WARN     853u  /* «Watch out for %s…»              */
#define UW2_BA_MSG_GUILD_PIRATES  1367u /* MESSAGE2 367: «…cracking down…»  */
#define UW2_BA_MSG_GUILD_FLEET    89u   /* «A merchant fleet is going…»     */
#define UW2_BA_GUILD_FEE          100u
#define UW2_BA_MSG_PALACE_GOLD_NONE 461u /* «His Majesty thinks you can…»    */
#define UW2_BA_MSG_PALACE_GOLD_GIVE 462u /* «…assistance of %d000 gold…»     */
#define UW2_BA_MSG_PALACE_GOLD_BYE  463u /* «Serve well for the glory…»      */
#define UW2_BA_MSG_GOLD_MAX         530u /* «We can't carry any more gold.»  */
#define UW2_BA_COUNTRY_AID          0x05u /* royal aid, thousands of gold */
#define UW2_BA_COUNTRY_TARGET       0x02u /* target nation; 7 -> 6 on Defect   */
#define UW2_BA_PALACE_CMD_GOLD      2u    /* Palace: Meet/Defect/Gold/Ship   */
#define UW2_BA_PALACE_CMD_DEFECT    1u
#define UW2_BA_MSG_PALACE_DEFECT_ASK 458u /* «Is it really true…»            */
#define UW2_BA_MSG_PALACE_DEFECT_NO  459u
#define UW2_BA_MSG_PALACE_DEFECT_YES 460u
#define UW2_BA_OFS_FLEETS           0x1DE0u
#define UW2_BA_FLEET_SIZE           0x85u
#define UW2_BA_FLEET_HOME           0x26u
#define UW2_BA_FLEET_COUNT          70u
#define UW2_BA_GOLD_CAP             600000000u
#define UW2_BA_MSG_MATES_ASK      792u  /* «Whose fortune shall I tell?»    */
#define UW2_BA_MSG_MATES_LUCK     78u   /* 78..82: Luck/25                  */
#define UW2_BA_MSG_MATES_LOYAL    793u  /* 793..797: Loyalty/25             */
#define UW2_BA_MATES_BAND         25u
#define UW2_BA_MATES_BANDS        5u
#define UW2_BA_ROSTER_LAST        0xFFu
#define UW2_BA_MSG_GOSSIP_NOBODY  67u   /* spokesman: nobody there            */
#define UW2_BA_MSG_GOSSIP_PUB     68u   /* there are sailors in the Pub               */
#define UW2_BA_MSG_GOSSIP_FLEET   69u   /* 69..71: hero's fleet (random(3))   */
#define UW2_BA_MSG_GOSSIP_ASK     72u   /* «What do you want with me?»      */
#define UW2_BA_MSG_GOSSIP_COMMODORE 73u
#define UW2_BA_MSG_GOSSIP_OFFICER 74u
#define UW2_BA_MSG_GOSSIP_VAGABOND 75u
#define UW2_BA_MSG_GOSSIP_PIRATE  859u  /* 859..860: pirate (60..69)         */
#define UW2_BA_MSG_MEET_DRINK     47u   /* «Do you like this port's %s?»    */
#define UW2_BA_MSG_MEET_SAILOR    570u
#define UW2_BA_MSG_MEET_NONE      571u
#define UW2_BA_FORTUNE_FEE        50u
#define UW2_BA_INVEST_MAX         50000u /* 0xC350                            */
#define UW2_BA_INVEST_SMALL       500u   /* 0x1F4                             */
#define UW2_BA_INVEST_MED         10000u /* 0x2710                            */
#define UW2_BA_META_ECON          0x00u  /* word: Economy (Market)           */
#define UW2_BA_META_MARKET_INV    0x02u  /* word: accumulated Market Invest    */
#define UW2_BA_META_IND           0x04u  /* word: Industry (Shipyard)        */
#define UW2_BA_META_SHIP_INV      0x06u  /* word: accumulated Shipyard Invest  */
#define UW2_BA_DS_TITLE_TABLE     0xB94Au /* 10 words — Fame for rank       */
#define UW2_BA_TITLE_RANKS        10u

/* DS strings for Lodge Port Info (0x2EA96): label, line format, «Ally». */
#define UW2_BA_DS_ORDERS        0x0A2Cu /* 7 words: Portugal … Holland, Piracy */
#define UW2_BA_DS_SUPPORT_LABEL 0xB634u /* "\x1bC1Support\x1bC0"              */
#define UW2_BA_DS_SUPPORT_FMT   0xB642u /* "%-14s %3d%%"                       */
#define UW2_BA_DS_ALLY          0xB64Eu /* "\x1bC2Ally\x1bC0"                  */

/* Limits/formulas — from the code bytes. */
#define UW2_BA_DEP_GOLD_MIN   1000u      /* gold ≤ 1000 → rejection (100)  */
#define UW2_BA_BANK_MAX       1000000    /* maximum savings / debt  */
#define UW2_BA_BANK_MAX_WORD  10000      /* 10000 hundreds = 1 000 000      */
#define UW2_BA_BANK_CREDIT    10000      /* 10 000·rank² + balance + 1000 */
#define UW2_BA_BANK_CREDIT0   1000
#define UW2_BA_GOLD_MAX       600000000  /* 0x23C34600                   */
#define UW2_BA_WD_GOLD_MAX    599999900  /* 0x23C3459C                   */
#define UW2_BA_GOLD_RICH      1000000    /* 0xF4240                      */
#define UW2_BA_LUCK_MAX       100u

/* Visit context: the save slot and what the actions need. */
typedef struct {
    uint8_t *slot;            /* slot base 0x7CC8 (records are written into it)  */
    unsigned hero;            /* 0..5 — the slot's protagonist                */
    unsigned building;        /* 0..11                                   */
    unsigned port;
    unsigned tick;            /* time-of-day tick 0..71 (slot +0x0009)          */
    unsigned mosque;          /* 0/1 (`0xC1E4`)                          */
    unsigned port_nation;     /* `[port record +0x13] & 7`              */
    int      pray_flag;       /* `[0xC76C]`: 1 on entering the church       */
    const uw2_text_bank *msg; /* MESSAGE.DAT                             */
    const uw2_text_bank *msg2;/* MESSAGE2.DAT (1000+)                    */
    const uint8_t *image;     /* MAIN.EXE image                          */
    size_t image_size;
    uint32_t *rng;            /* PRNG state `[0xC1CC]`               */
    const uw2_text_bank *menubank; /* MENU.DAT (fleet classes, Meet/Hire) */
    const uint8_t *data1_015; /* record 15 of DATA1.LZW: market definitions  */
    size_t data1_015_size;
} uw2_ba_ctx;

/* State of the current action (drawn via text/kind). */
typedef struct {
    int      mode;            /* UW2_BA_MODE_*                           */
    int      active;          /* 1 — a step exists (text is shown)             */
    int      kind;            /* UW2_BA_KIND_*                           */
    unsigned item;            /* selected item (0..)                   */
    int      step;            /* scenario step                            */
    unsigned msg;             /* number of the shown message             */
    char     text[UW2_BA_TEXT_MAX];
    uint32_t input_max;       /* numeric input limit                  */
    uint32_t pending;         /* accepted amount                          */
    uint32_t limit;           /* limit/credit                           */
    int32_t  acct0;           /* balance at the start of the action               */
    int32_t  newbal;          /* new balance                            */
    int      view;            /* UW2_BA_VIEW_* (for kind == VIEW)        */
    unsigned nation;          /* selected nation (Guild Country Info)    */
    unsigned list_count;      /* list: number of entries                   */
    uint8_t  list_ids[UW2_BA_LIST_IDS]; /* list: sailor numbers         */
    unsigned list_cursor;     /* list: window cursor                     */
    unsigned list_scroll;     /* list: first visible row           */
    unsigned list_type;       /* list type (6 Gossip / 9 Mates)         */
    unsigned list_action;     /* UW2_BA_LIST_ACTION_*                    */
    unsigned list_sailor;     /* Gossip: selected sailor                */
    unsigned choice_kind;     /* UW2_BA_CHOICE_*                         */
    unsigned choice_record;   /* UW2_BA_CHOICE_MENU: MENU.DAT record     */
    unsigned choice_items;    /* UW2_BA_CHOICE_MENU: number of items       */
    unsigned choice_mask;     /* unavailable items (Ask Info etc.)    */
    unsigned choice_epoch;    /* menu open counter (cursor in main)    */
    char     text_input[UW2_SY_NAME_MAX + 1u];
    unsigned text_max;
    int      list_labeled;    /* list with prepared labels (market)     */
    char     list_labels[UW2_BA_LIST_LABELS][UW2_BA_LIST_LABEL];
    uw2_mk_state mk;          /* market: Buy/Sell/Rate [D]                */
    uw2_pb_state pb;          /* Pub: Recruit/Dismiss/Treat/Meet [D]     */
    uw2_pb_visit pb_visit;    /* Pub visit enthusiasm (between commands)  */
    uw2_sy_state sy;          /* Shipyard: Repair [D]                    */
    uw2_hb_state hb;          /* Harbor: Supply [D]                      */
    uw2_is_state is;          /* Item Shop: Buy/Sell [D]                 */
    int      close_now;       /* the action closes the building immediately (Check In) */
    int      time_changed;    /* time/date changed (Check In) — [D]  */
    unsigned duel_sailor;     /* Pub Duel extension: selected patron; 0..119 */
} uw2_ba_state;

/* Reset the action state. */
void uw2_ba_reset(uw2_ba_state *st);

/* `0x4B66` + `0x4B98`: `random(n)` (n == 0 — no number is drawn). */
uint32_t uw2_ba_random(uint32_t *rng, unsigned bound);

/* Gold/account/rank/Luck/Fame from the slot. */
uint32_t uw2_ba_gold(const uint8_t *slot);
void uw2_ba_gold_store(uint8_t *slot, uint32_t gold);
int32_t uw2_ba_account(const uint8_t *slot);
void uw2_ba_account_store(uint8_t *slot, int32_t balance);
unsigned uw2_ba_rank(const uint8_t *slot, unsigned hero);
unsigned uw2_ba_luck(const uint8_t *slot, unsigned hero);
void uw2_ba_luck_store(uint8_t *slot, unsigned hero, unsigned luck);
unsigned uw2_ba_fame_nation(const uint8_t *slot, unsigned hero, unsigned nation);
/* Hero's first/last name (9 bytes) with a null — copy to out. */
void uw2_ba_name(const uint8_t *slot, unsigned hero, int surname, char *out,
                 size_t cap);

/* Nation name from `DS:0xA3A` (0 Portuguese … 6 Pirate) — pointer into the image. */
const char *uw2_ba_nation_name(const uint8_t *image, size_t image_size,
                               unsigned nation);
/* DS string by offset (`DS:` inside the image) — pointer into the image. */
const char *uw2_ba_ds_cstr(const uint8_t *image, size_t image_size,
                           unsigned ds);
/* Which nation's capital the port is: 0..5 or -1 (`0x1B08C`: country record +0x0A). */
int uw2_ba_capital_nation(const uint8_t *slot, unsigned port);
/* Port name from the slot's port record (+0x4F40 + 20·port + 4) — pointer into the slot. */
const char *uw2_ba_port_name(const uint8_t *slot, unsigned port);
/* Name from the pointer-word table `DS:0xA2C` (0 Portugal … 5 Holland, 6 Piracy). */
const char *uw2_ba_order_name(const uint8_t *image, size_t image_size,
                              unsigned nation);
/* Port Support (slot metarecord `+0x5968 + 0x25·port + 8 + nation`). */
unsigned uw2_ba_lodge_support(const uint8_t *slot, unsigned port,
                              unsigned nation);
/* Waitress for Fortune Love (`0x2DE2D`): the first DS:0x29CA record (30×0x10),
 * whose port matches, flag 8 is set, and 0x40 (Carlotta) is not. 1 — found;
 * name — name (up to 11 bytes), favor — byte +0x0C. */
int uw2_ba_love_waitress(const uint8_t *image, size_t image_size, unsigned port,
                         char *name, size_t cap, unsigned *favor);

/* Entry check `0x1B472`..`0x1B4F9`: draws 2 (random(3)) and on zero one more
 * random(100). `msg` — 838 for WARN or 839 for BRAWL. */
int uw2_ba_entry_check(const uw2_ba_ctx *c, unsigned *msg);

/* Run entry check messages: WARN → 838 (after a key — greeting),
 * BRAWL → 839, then 840 (after a key — close the building). 1 — started. */
int uw2_ba_entry_begin(uw2_ba_state *st, const uw2_ba_ctx *c, int result);

/* Start the action of menu item `item` (church 0/1, bank 0..3).
 * 1 — the action started, 0 — the item is not ported yet. */
int uw2_ba_item_begin(uw2_ba_state *st, uw2_ba_ctx *c, unsigned item);

/* Farewell on exit (church 96/808, bank 164). 1 — the message was shown. */
int uw2_ba_farewell_begin(uw2_ba_state *st, const uw2_ba_ctx *c);

/* Any key on the shown message. Returns UW2_BA_OUT_*. */
int uw2_ba_advance(uw2_ba_state *st, const uw2_ba_ctx *c);

/* Number `value` accepted (0..input_max) at the UW2_BA_KIND_NUM step. */
int uw2_ba_input(uw2_ba_state *st, const uw2_ba_ctx *c, uint32_t value);

/* String input (kind == TEXT): character, Backspace, Enter, Esc. */
int uw2_ba_text_input(uw2_ba_state *st, const uw2_ba_ctx *c, int ch);
int uw2_ba_text_backspace(uw2_ba_state *st, const uw2_ba_ctx *c);
int uw2_ba_text_commit(uw2_ba_state *st, const uw2_ba_ctx *c);
int uw2_ba_text_cancel(uw2_ba_state *st, const uw2_ba_ctx *c);

/* YES/NO answer (yes = 1) at the UW2_BA_KIND_YN step. Returns UW2_BA_OUT_*. */
int uw2_ba_answer(uw2_ba_state *st, const uw2_ba_ctx *c, int yes);

/* Choice in the UW2_BA_KIND_CHOICE submenu (Guild: 0..5 — nation; <0 — cancel). */
int uw2_ba_choose(uw2_ba_state *st, const uw2_ba_ctx *c, int index);

/* Selection of an entry in the `UW2_BA_KIND_LIST` list (index <0 — cancel/Esc). */
int uw2_ba_list_select(uw2_ba_state *st, const uw2_ba_ctx *c, int index);

/* Slot's country record (+0x4D6 + 0x20·nation): byte/word at an offset. */
unsigned uw2_ba_country_byte(const uint8_t *slot, unsigned nation,
                             unsigned off);
unsigned uw2_ba_country_word(const uint8_t *slot, unsigned nation,
                             unsigned off);

/* Cancel numeric input (Esc) — the action ends. */
int uw2_ba_cancel(uw2_ba_state *st, const uw2_ba_ctx *c);

#endif /* UW2_BLDACT_H_INCLUDED */

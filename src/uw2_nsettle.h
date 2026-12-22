/* uw2_nsettle.h — naval battle settlement: experience, recording ship state to
 * the slot, removal of sunk ships, fleet loss/recalculation, gold/item,
 * prizes and capture, surrender.
 *
 * Behavior: `naval-battle.md` §How a battle ends / After the battle / Spoils
 * of victory; quick skeleton — `naval_turn.gd` (`settle`,
 * `finish_settlement`) and `naval_prize.gd`. Discrepancies are checked against MAIN.EXE:
 * 0x16040 (experience/cleanup), 0x15302 (fleet loss), 0x15361 (capture),
 * 0x154D8/0x15573 (prize candidates and cargo). The module works with the raw slot
 * and `uw2_nbattle`.
 */
#ifndef UW2_NSETTLE_H_INCLUDED
#define UW2_NSETTLE_H_INCLUDED

#include <stdint.h>

#include "uw2_nbattle.h"

#define UW2_NS_PRIZE_ITEM_NONE  0xFFu
#define UW2_NS_CARGO_NONE       0xFFu
#define UW2_NS_NO_FLEET         0xFFFFFFFFu

typedef struct {
    unsigned water;            /* in cargo units (tenths)                  */
    unsigned food;             /* in cargo units                           */
    unsigned lumber;           /* units                                    */
    unsigned shot;             /* shots                                    */
    unsigned cargo;            /* commodity units; 0 when cargo_id == 0xFF */
} uw2_nsettle_stock;

typedef struct {
    int      settled;
    int      finalized;
    unsigned result;           /* battle outcome code UW2_NB_OUT_*         */
    int      victory;          /* 2, 4 or 6                                */
    int      retreat;          /* 3 or 9                                   */
    int      game_over;        /* 5 or 7                                   */
    unsigned player_fleet;
    unsigned enemy_fleet;      /* UW2_NS_NO_FLEET if there is no fleet     */
    unsigned enemy_nation;     /* enemy_fleet / 10                         */
    unsigned enemy_admiral;
    unsigned enemy_admiral_level;
    unsigned enemy_hull_total; /* B: sum of enemy max_hull at start        */
    unsigned victory_experience;
    unsigned prize_gold;       /* (F + 1) * 100                            */
    unsigned prize_item;       /* 0..255 or UW2_NS_PRIZE_ITEM_NONE         */
    int      prize_item_taken;
    unsigned candidates[UW2_NB_MAX_SHIPS]; /* indices into b->ships[]     */
    unsigned candidate_count;
    uint8_t  candidate_captured[UW2_NB_MAX_SHIPS];
    uint8_t  candidate_status[UW2_NB_MAX_SHIPS]; /* enemy slot's original +8 */
    unsigned captured_count;
    unsigned surviving_enemy;  /* T: enemies with durability != 0          */
    unsigned active_player_ships;
    unsigned free_captains;
    unsigned capture_limit;    /* K: min(10-active, free, candidates)      */
    unsigned cargo_id;
    unsigned cargo_per_ship;   /* commodity per candidate                  */
    uw2_nsettle_stock stock;
    int      journal_written;
    unsigned journal_index;
    unsigned punishment;       /* 0 none, 1 exile (568), 2 disgrace (569)  */
} uw2_nsettle;

/* Zero the result and set "empty" values. Call before apply. */
void uw2_nsettle_init(uw2_nsettle *out);

/* Apply the battle outcome to the slot: write durability/crew/shots, remove
 * the player's sunk ships, award experience, grant gold/item, compute cargo
 * and capture candidates, add the journal and write the battle time.
 * Fleet closing/recalculation is in uw2_nsettle_finish. Returns 1. */
int uw2_nsettle_apply(uw2_nsettle *out, uw2_nbattle *b, uint8_t *slot,
                      unsigned hero, uint32_t *rng);

/* Close settlement after captures/cargo distribution: recalculate fleet strength,
 * disband losing computer fleets (flagship lost, duel 6, admiral missing
 * bit 0x20), free the admiral (port random(42)), return the fleet home
 * after surrender. Returns 1 on success. */
int uw2_nsettle_finish(uw2_nsettle *out, uw2_nbattle *b, uint8_t *slot,
                       unsigned hero, uint32_t *rng);

/* Capture candidate `candidate_index` (index in out->candidates) with
 * captain `captain` and name `name`. Returns 1 on success. */
int uw2_nsettle_capture(uw2_nsettle *out, uw2_nbattle *b, uint8_t *slot,
                        unsigned hero, unsigned candidate_index,
                        unsigned captain, const char *name);

/* Free captains for capture: the hero (if not commanding a ship),
 * then roster sailors with duty > 2. Returns the number of ids in out. */
unsigned uw2_nsettle_free_captains(const uint8_t *slot, unsigned hero,
                                   unsigned fleet, uint8_t *out,
                                   unsigned cap);

/* Battle experience for one sailor: overall level/experience + battle gains
 * (Courage random(3), Swordplay random(2)) for each new level.
 * Returns the number of new levels. */
unsigned uw2_nsettle_award_battle(uint8_t *slot, unsigned sailor,
                                  unsigned award, uint32_t *rng);

/* Experience for a hit on a ship: 10, or 10 × max_hull if the target is sunk
 * or depopulated. Returns the experience awarded. */
unsigned uw2_nsettle_award_attack(uint8_t *slot, unsigned sailor,
                                  unsigned target_max_hull,
                                  int target_finished, uint32_t *rng);

/* Surrender before battle: the national fleet takes 1/3 of gold and goods; a pirate —
 * all goods and adjusts gold by thresholds 1000/10000. Returns
 * the message number (825/827/828/829) or 0 on error. */
unsigned uw2_nsettle_surrender(uint8_t *slot, unsigned hero, int pirate);

#endif /* UW2_NSETTLE_H_INCLUDED */

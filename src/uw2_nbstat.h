/* uw2_nbstat.h — post-battle consequences after settlement: Piracy Fame, Relations,
 * personal Friendship and exile/shame (friendship.md §Naval-victory rules,
 * fame/piracy-fame.md §Naval victories).
 *
 * The module works on the raw save slot. For even outcomes (2,4,6,8):
 *   1) Piracy Fame (only 2/4/6): 200 + outcome factor × diplomatic
 *      factor × min(BL,15) × min(BL,30), cap 50,000. The class for Fame
 *      is computed from Relation BEFORE the penalty; class 2/3/4 → multiplier 2/3/4,
 *      player's pirate affiliation → separate ×3;
 *   2) Relation home→target −(3..7), target→home = same value, clamp 0;
 *   3) personal Friendship: the class is computed from Relation AFTER the penalty;
 *      target-Friendship −floor(scale × (10..14) / 30), except for a pirate target;
 *      home-Friendship ±multiplier × (5..9) for another nation; for own
 *      nation an additional −(10..14) and exile (≤40) / shame
 *      (41..70 with rank) thresholds;
 *      a pirate protagonist stops after the target penalty.
 *
 * Exile/shame also reset shared story script 0 (section/subsection
 * in slot +0xBA/+0xBB) and flags 16–18 (low three bits of slot +0xBE);
 * the UI shows messages 568/569.
 */
#ifndef UW2_NBSTAT_H_INCLUDED
#define UW2_NBSTAT_H_INCLUDED

#include <stdint.h>

#define UW2_NBSTAT_FAME_MAX 50000u
#define UW2_NBSTAT_PUNISH_NONE   0u
#define UW2_NBSTAT_PUNISH_EXILE  1u
#define UW2_NBSTAT_PUNISH_SHAME  2u

/* Apply post-battle consequences. Returns 1 if the outcome is even and the rules
 * were applied, 0 for odd outcomes/error. enemy_battle_level — Battle Level
 * of the defeated captain (for Fame). */
int uw2_nbstat_apply(uint8_t *slot, unsigned hero, unsigned enemy_nation,
                     unsigned result, unsigned enemy_battle_level,
                     uint32_t *rng);

/* Same with the punishment message: 1 — exile (568), 2 — shame (569). */
int uw2_nbstat_apply_ex(uint8_t *slot, unsigned hero, unsigned enemy_nation,
                        unsigned result, unsigned enemy_battle_level,
                        uint32_t *rng, unsigned *punishment);

/* Hero's current affiliation (low nibble `+0x29`). */
unsigned uw2_nbstat_home(const uint8_t *slot, unsigned hero);

/* Whether the hero has the national Letter of Marque (item 0x1D + home). */
int uw2_nbstat_has_marque(const uint8_t *slot, unsigned home);

/* Diplomatic class 0..6 (friendship.md §Diplomatic class). */
unsigned uw2_nbstat_class(const uint8_t *slot, unsigned home, unsigned target,
                          unsigned relation_raw);

#endif /* UW2_NBSTAT_H_INCLUDED */

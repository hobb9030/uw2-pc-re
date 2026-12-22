/* uw2_storyduel.h — story duel `E8 <sailor>` from the script (sys8).
 *
 * Specification — `dueling.md` §Scripted duels / §After the duel and
 * `dialog-system/scripts/REVERSE_ENGINEERING.md` §Duel and event-art evidence.
 * The protagonist is the caller, the balance starts at 100; after the duel the
 * script reads system value 6 (balance). Reward 0x17ECF: 10× the enemy's Battle
 * Level for a win (200), 3× for a loss/timeout, then Swordplay and
 * Courage +random(3) if there was a new level or the enemy's Swordplay is not lower.
 *
 * Here the duel runs without a window (both sides are driven by `uw2_duel_cpu_move`) so
 * `--play` can execute a script with `E8`; the interactive UI is `[G]`.
 */
#ifndef UW2_STORYDUEL_H_INCLUDED
#define UW2_STORYDUEL_H_INCLUDED

#include <stdint.h>

typedef struct {
    unsigned balance;      /* 0..200, protagonist's points */
    unsigned exchanges;    /* how many exchanges have passed */
    unsigned experience;   /* battle experience awarded */
    int won;               /* 1 — balance 200 (victory) */
} uw2_story_duel_result;

/* Run the story duel of hero `hero` against sailor `opponent` and write
 * the changes of the hero's battle stats to the slot. Returns 1 on success. */
int uw2_story_duel_run(uint8_t *slot, unsigned hero, unsigned opponent,
                       uint32_t *rng, uw2_story_duel_result *out);

#endif /* UW2_STORYDUEL_H_INCLUDED */

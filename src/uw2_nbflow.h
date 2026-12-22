/* uw2_nbflow.h — naval battle turn dispatcher.
 *
 * The player controls only their flagship; all other ships (including
 * the player's escorts) are run by `uw2_nai`. The controller:
 *   - keeps the `uw2_nbattle` queue and stops on the player's flagship;
 *   - awards battle experience for hits by the player's fleet ships;
 *   - applies `uw2_nsettle` after the end;
 *   - sends Signal (Plan) commands for escort orders.
 */
#ifndef UW2_NBFLOW_H_INCLUDED
#define UW2_NBFLOW_H_INCLUDED

#include <stdint.h>

#include "uw2_nai.h"
#include "uw2_nbattle.h"
#include "uw2_nsettle.h"

typedef struct {
    uw2_nbattle *b;
    uint8_t     *slot;
    uint32_t    *rng;
    unsigned     hero;
    unsigned     player_side;
    unsigned     player_fleet;
    unsigned     player_flagship;
    int          started;
    int          settled;
    int          finalized;
    int          duel_pending;      /* awaiting duel resolution              */
    int          duel_by_player;    /* 1 — player challenged, 0 — enemy       */
    unsigned     duel_opponent;     /* enemy flagship index in ships[]        */
    uw2_nsettle  settle;
    uw2_nai_result last_ai;
} uw2_nbflow;

int uw2_nbflow_start(uw2_nbflow *f, uw2_nbattle *b, uint8_t *slot,
                     unsigned hero, uint32_t *rng);

int uw2_nbflow_over(const uw2_nbflow *f);
int uw2_nbflow_player_turn(const uw2_nbflow *f);
unsigned uw2_nbflow_actor(const uw2_nbflow *f);

/* Run AI turns until the player's flagship comes up or the battle ends.
 * Returns the number of AI turns. */
unsigned uw2_nbflow_ai_until_player(uw2_nbflow *f);

/* Player flagship attack (fire or boarding by range). Does not end the
 * turn — the caller decides when to call end_turn. Returns 1 on a hit. */
int uw2_nbflow_player_attack(uw2_nbflow *f, unsigned target);

/* Player move: build a route to destination and stand at its end. */
int uw2_nbflow_player_move(uw2_nbflow *f, int destination);
/* Build a route without immediate relocation: steps 1..count-1 can be
 * applied one at a time via apply_step (screen animation). */
int uw2_nbflow_player_route(uw2_nbflow *f, int destination,
                            uw2_nb_path *out);
int uw2_nbflow_player_apply_step(uw2_nbflow *f, const uw2_nb_path *path,
                                 unsigned index);
/* Pivot 60 degrees in place (-1 left, +1 right). */
int uw2_nbflow_player_pivot(uw2_nbflow *f, int direction);
/* Mark reachable movement cells (1 in cells[cell]); return their count. */
unsigned uw2_nbflow_reachable(uw2_nbflow *f, uint8_t cells[UW2_NB_CELLS]);

/* End the player's turn and run the AI until its next flagship/end. */
int uw2_nbflow_player_end_turn(uw2_nbflow *f);
/* Only end the player's turn (without AI) — for the step-by-step screen. */
int uw2_nbflow_player_end_turn_only(uw2_nbflow *f);
/* One AI turn (not the player's flagship). 0 — player's turn or battle over. */
int uw2_nbflow_ai_step(uw2_nbflow *f);

/* Surrender/flee from the edge (like Escape in battle). */
int uw2_nbflow_player_withdraw(uw2_nbflow *f);

/* Plan: toggle the flagship's orders bit (0x08 Flee, 0x04 Fight Back,
 * 0x01 Chase/Defend) and broadcast orders to escorts. */
void uw2_nbflow_toggle_signal(uw2_nbflow *f, unsigned bit);
void uw2_nbflow_broadcast_signal(uw2_nbflow *f);

/* Order: orders to a specific own escort. */
int uw2_nbflow_player_order_tactic(uw2_nbflow *f, unsigned ship, int attack);
int uw2_nbflow_player_order_method(uw2_nbflow *f, unsigned ship, int fire);
int uw2_nbflow_player_order_target(uw2_nbflow *f, unsigned ship, int target);

/* Duel in a naval battle (`dueling.md` "Starting a duel during a naval battle",
 * `naval-battle.md` §Enemy duel challenges / §How a battle ends).
 *
 * Condition for a player challenge: it is currently the player's flagship turn,
 * the target is an enemy flagship (main or auxiliary side) on an adjacent hex.
 * `uw2_nbflow_player_can_challenge` — no roll; `..._challenge` makes the
 * roll 0x10098 (crew_player + random(Luck) >= crew_enemy). On success
 * a pending duel is set; on failure the caller storms as usual
 * (the PRNG is already spent, as in the original). */
int uw2_nbflow_player_can_challenge(const uw2_nbflow *f, unsigned target);
int uw2_nbflow_player_challenge(uw2_nbflow *f, unsigned target);
int uw2_nbflow_duel_pending(const uw2_nbflow *f);
int uw2_nbflow_duel_by_player(const uw2_nbflow *f);
/* Enemy flagship (from the player's point of view) — index in ships[]. */
unsigned uw2_nbflow_duel_opponent(const uw2_nbflow *f);
/* Protagonist's initial balance 0..200 (0x100B9/0x13D81 with captain memory). */
unsigned uw2_nbflow_duel_balance(const uw2_nbflow *f);
/* 1 — the enemy acts first (enemy challenge 0x13D81). */
int uw2_nbflow_duel_opponent_first(const uw2_nbflow *f);
/* Duel outcome: balance — protagonist points 0..200. Awards duel experience
 * (10× enemy level for a win, 3× otherwise), writes the sailor to the slot,
 * updates the flagship's cached battle fields and applies `uw2_nb_duel_resolve`.
 * The enemy's turn after the duel ends here; the caller ends the player's turn.
 * Returns 1 if the outcome is decided (0/200) or the auxiliary flagship's crew
 * is zeroed; 0 — timeout (the battle continues, balance preserved). */
int uw2_nbflow_duel_finish(uw2_nbflow *f, unsigned balance);

/* Automated run (for tests/autobattle): the AI plays for the player's
 * flagship too. Returns the number of actions. */
unsigned uw2_nbflow_auto_play(uw2_nbflow *f, unsigned max_actions);

/* Battle settlement and closing. */
int uw2_nbflow_settle(uw2_nbflow *f);
int uw2_nbflow_finalize(uw2_nbflow *f);

#endif /* UW2_NBFLOW_H_INCLUDED */

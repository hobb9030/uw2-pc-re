/* uw2_duel.h — captain's duel (scale 0..200, 20 exchanges).
 *
 * Behavioural specification: `daikoukai2-starter-godot001/src/duel.gd`,
 * verified against `Johanli_161226/.../game-details/dueling.md`. The module is pure:
 * it knows neither SDL nor the slot; fighter data is filled by `uw2_bdata`.
 *
 * Field names deliberately differ from the starter dictionary:
 *   starter.strength   = Swordplay (`+0x19`);
 *   starter.sword_level= Battle Level (`+0x1D`);
 *   challenge_stat     = Luck (`+0x1B`).
 */
#ifndef UW2_DUEL_H_INCLUDED
#define UW2_DUEL_H_INCLUDED

#include <stdint.h>

#define UW2_DUEL_LIMIT        20u
#define UW2_DUEL_MAX_BALANCE  200u
#define UW2_DUEL_EVEN         100u
#define UW2_DUEL_FIGHTERS     2u

typedef struct {
    unsigned sailor_id;            /* 0..119; 0xFFFFFFFF — synthetic fighter */
    unsigned battle_level;         /* +0x1D (starter.sword_level) */
    unsigned battle_experience;    /* u16 +0x20 (starter.sword_experience) */
    unsigned swordplay;            /* +0x19 (starter.strength) */
    unsigned courage;              /* +0x18 */
    unsigned leadership;           /* +0x14 */
    unsigned seamanship;           /* +0x15 */
    unsigned knowledge;            /* +0x16 */
    unsigned intuition;            /* +0x17 */
    unsigned charm;                /* +0x1A */
    unsigned luck;                 /* +0x1B (challenge_stat) */
    unsigned navigation_level;     /* +0x1C */
    unsigned navigation_experience;/* u16 +0x1E */
    unsigned skills;               /* +0x28 */
    unsigned weapon;               /* rating of the equipped weapon; 0 — none */
    unsigned weapon_kind;          /* 0 straight/none, 1 fencing, 2 curved, 3 heavy */
    unsigned armor;                /* rating of the equipped armor; 0 — none */
    unsigned weapon_id;            /* item number; 0xFF — none/synthetic */
    unsigned armor_id;
} uw2_duel_fighter;

typedef struct {
    uw2_duel_fighter fighter[UW2_DUEL_FIGHTERS]; /* 0 — protagonist, 1 — opponent */
    unsigned previous[UW2_DUEL_FIGHTERS];        /* previous move, initially 1 */
    unsigned turn;                               /* exchanges made */
    unsigned balance;                            /* protagonist points 0..200 */
    unsigned first_side;                         /* 0 or 1 */
    uint32_t *rng;
} uw2_duel_state;

/* Initialisation. opening_balance — 100 for a story duel/start;
 * for a naval battle continuation the saved balance may be passed. */
void uw2_duel_init(uw2_duel_state *d, const uw2_duel_fighter *player,
                   const uw2_duel_fighter *opponent, uint32_t *rng,
                   int opponent_first, unsigned opening_balance);

int uw2_duel_finished(const uw2_duel_state *d);
unsigned uw2_duel_attacking_side(const uw2_duel_state *d);
/* attack/defense: 0 Thrust/Parry, 1 Slash/Block, 2 Strike/Dodge. */
int uw2_duel_play(uw2_duel_state *d, unsigned attack, unsigned defense);
/* AI move: 0/1/2; always spends one random(10), like the original. */
unsigned uw2_duel_cpu_move(const uw2_duel_state *d, unsigned side);

/* Port LCG: random(0) = 0 and does not advance the state. */
unsigned uw2_duel_random(uint32_t *rng, unsigned bound);

/* Battle level experience: 30*min(level,18)^2, 16-bit word and signed comparison. */
unsigned uw2_duel_experience_threshold(unsigned level);
unsigned uw2_duel_add_experience(uw2_duel_fighter *fighter, unsigned award,
                                 uint32_t *rng);
/* Naval award: 10×level for a win, 3× for a loss/timeout; then
 * Swordplay/Courage + random(3), if a new level was reached or the enemy's Swordplay
 * is not less than the player's Swordplay. Returns the experience awarded. */
unsigned uw2_duel_award_naval_experience(uw2_duel_fighter *player,
                                         unsigned enemy_level,
                                         unsigned enemy_swordplay, int won,
                                         uint32_t *rng);

/* Duel start in naval combat (0x10098 / 0x12A61). */
int uw2_duel_player_can_challenge(unsigned player_crew, unsigned player_luck,
                                  unsigned enemy_crew, uint32_t *rng);
int uw2_duel_enemy_can_challenge(unsigned enemy_swordplay,
                                 unsigned enemy_luck,
                                 unsigned player_swordplay,
                                 unsigned player_crew, uint32_t *rng);

/* NPC equipment by Battle/Navigation Level (0x178CC), see dueling.md. */
void uw2_duel_generate_npc_equipment(uw2_duel_fighter *fighter);

#endif /* UW2_DUEL_H_INCLUDED */

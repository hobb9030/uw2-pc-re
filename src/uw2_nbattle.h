/* uw2_nbattle.h — naval combat core: 52x48 hexes, 4 sides, turns, fire,
 * boarding and duel checks.
 *
 * Behavioural specification: `daikoukai2-starter-godot001/src/naval_combat.gd`,
 * `naval_turn.gd`, `naval_opponent.gd` and `game-details/naval-battle.md`.
 * The module is pure: it knows nothing about SDL, the save slot or the plot;
 * fighter data is filled by a future adapter (uw2_bdata/fleets). All 16-bit
 * truncations of the original are preserved, including the boarding product
 * before division by 100.
 */
#ifndef UW2_NBATTLE_H_INCLUDED
#define UW2_NBATTLE_H_INCLUDED

#include <stdint.h>

#define UW2_NB_W              52u
#define UW2_NB_H              48u
#define UW2_NB_CELLS          (UW2_NB_W * UW2_NB_H)
#define UW2_NB_SIDES          4u
#define UW2_NB_MAX_SHIPS      40u
#define UW2_NB_MAX_ORDER      40u
#define UW2_NB_NIGHTFALL      63u
#define UW2_NB_TURN_THRESHOLD 50u
#define UW2_NB_MAX_HELM       100u
#define UW2_NB_PATH_MAX       10u
#define UW2_NB_GUN_TYPES      8u

/* Outcome codes (DS:0xA075 / naval-battle.md). */
#define UW2_NB_OUT_NONE               0u
#define UW2_NB_OUT_NIGHTFALL          1u
#define UW2_NB_OUT_ENEMY_WITHDREW     2u
#define UW2_NB_OUT_PLAYER_WITHDREW    3u
#define UW2_NB_OUT_ENEMY_FLAGSHIP_LOST 4u
#define UW2_NB_OUT_PLAYER_FLAGSHIP_LOST 5u
#define UW2_NB_OUT_DUEL_WON           6u
#define UW2_NB_OUT_DUEL_LOST          7u
#define UW2_NB_OUT_INTERRUPTED        8u
#define UW2_NB_OUT_SURRENDERED        9u

typedef struct {
    unsigned captain_id;       /* captain's sailor number (for duel memory) */
    unsigned fleet_id;         /* 0..69; 0xFFFFFFFF — player fleet          */
    unsigned side;             /* 0 player, 1 enemy, 2 ally, 3 enemy ally   */
    unsigned slot;             /* ship slot 0..9                            */
    unsigned instance_id;      /* ship instance (sprite/name)               */
    unsigned battle_no;        /* number in battle: 0 — flagship, then list */
    int      flagship;         /* 1 — flagship of the side                  */
    int      cell;             /* y * 52 + x                               */
    unsigned facing;           /* 0..5, as in the original                 */

    unsigned hull;             /* current hull                              */
    unsigned max_hull;         /* maximum hull                              */
    unsigned design_hull;      /* model hull (for the 1/4 threshold)        */
    unsigned crew;             /* current crew                              */
    unsigned crew_capacity;    /* maximum for the morale check              */
    unsigned guns;             /* number of guns                            */
    unsigned gun_type;         /* 0..7, low 3 bits +0x08                    */
    unsigned ammo;             /* shots                                     */

    unsigned drive;            /* Power (+0x05): cost of a straight step    */
    unsigned turning;          /* Tacking (+0x04): turning speed            */
    int      oared;            /* 1 — oared (sprite: set +2)                */
    unsigned model_tack;       /* model Tacking (for the panel)             */
    unsigned model_power;      /* model Power (for the panel)               */
    unsigned helm;             /* turn charge 0..100                        */

    unsigned skill;            /* captain's Seamanship                      */
    unsigned level;            /* captain's Navigation Level                */
    unsigned strength;         /* Swordplay for fire/duel (pooled on flagship) */
    unsigned base_strength;    /* captain's own Swordplay                   */
    unsigned leadership;       /* Leadership for fire (pooled on flagship)  */
    unsigned combat_level;     /* Battle Level for fire (pooled on flagship) */
    unsigned captain_level;    /* captain's own Battle Level                */
    unsigned challenge_stat;   /* Luck                                      */
    unsigned gunnery;          /* 0/1                                       */
    unsigned boarding_power;   /* M, cached at deployment                   */
    unsigned fighting_percent; /* share of crew in battle, %                */
    unsigned signal_flags;     /* signal flags of the flagship              */
    unsigned orders;           /* orders byte +0x0C                         */
    int      target;           /* target ship with `orders & 0x80`; -1 none */
    int      withdrawn;        /* left the battle                           */
    int      retreating;       /* retreating (morale)                       */
    int      prefer_guns;      /* AI: prefers fire to boarding              */
} uw2_nb_ship;

typedef struct {
    uint8_t terrain[UW2_NB_CELLS]; /* low 5 bits — tile, 0x80 — land */
    unsigned wind_strength;    /* 1..8 */
    unsigned wind_dir;         /* 0..5 — where it blows */

    uw2_nb_ship ships[UW2_NB_MAX_SHIPS];
    unsigned ship_count;
    unsigned order[UW2_NB_MAX_ORDER]; /* ships[] indices in turn order */
    unsigned order_count;
    unsigned index;            /* current actor in order[] */
    unsigned period;           /* 20-minute tick; 63 — sunset */
    unsigned turn_no;          /* tick number, from 1 */
    unsigned outcome;          /* UW2_NB_OUT_* */

    unsigned side_ids[UW2_NB_SIDES]; /* fleet ids of the sides (for the adapter) */
    unsigned enemy_hull_sum;   /* sum of enemies' max_hull (experience/trophies) */
    unsigned enemy_admiral_level;
    int      incoming;         /* 1 — enemy initiated the battle (order 1,0,3,2) */
    int      script_only;      /* scripted battle without an enemy flagship */
    int      prebattle_ended;  /* battle ended before the turn (offer/flee/surrender):
                                * no battle experience is awarded (base −1) */
    unsigned last_duelist;     /* captain_id of the last duelist */
    unsigned duel_balance;     /* balance from the player's point of view */

    uint32_t *rng;             /* port PRNG; NULL — no random numbers */
} uw2_nbattle;

typedef struct {
    int      cell;
    unsigned facing;
    unsigned helm;
    unsigned points;
} uw2_nb_move_state;

typedef struct {
    uw2_nb_move_state step[UW2_NB_PATH_MAX + 1u];
    unsigned count;
} uw2_nb_path;

void uw2_nb_init(uw2_nbattle *b, uint32_t *rng, unsigned period,
                 int incoming);
/* 6x6 sample (1 — land, 0 — sea) around the defending fleet. */
void uw2_nb_generate_map(uint8_t terrain[UW2_NB_CELLS],
                         const uint8_t sample[36], uint32_t *rng);
void uw2_nb_roll_wind(uw2_nbattle *b);

/* Hex geometry (vertical offset, odd columns lower). */
int      uw2_nb_neighbor_cell(int cell, unsigned facing);
unsigned uw2_nb_distance(int a, int b);
int      uw2_nb_cell_land(const uw2_nbattle *b, int cell);

int      uw2_nb_ship_active(const uw2_nb_ship *s);
int      uw2_nb_occupied(const uw2_nbattle *b, int cell);

int      uw2_nb_can_fire(const uw2_nb_ship *ship, int origin, int target,
                         unsigned facing);
/* Same without checking the shooter's crew/hull: the original AI counts
 * fire and exposure from sunken/departed ships too (0x131C8/0x13131). */
int      uw2_nb_can_fire_raw(const uw2_nb_ship *ship, int origin, int target,
                             unsigned facing);
unsigned uw2_nb_gun_range(unsigned gun_type);
unsigned uw2_nb_firepower(unsigned gun_type, unsigned distance);
unsigned uw2_nb_boarding_power(const uw2_nb_ship *ship, unsigned multiplier);
int      uw2_nb_fire(uw2_nbattle *b, unsigned attacker, unsigned target);
int      uw2_nb_board(uw2_nbattle *b, unsigned attacker, unsigned target);
int      uw2_nb_attack(uw2_nbattle *b, unsigned target);

void     uw2_nb_mp(const uw2_nb_ship *s, unsigned wind_strength,
                   unsigned *out_mp);
unsigned uw2_nb_next_helm(const uw2_nb_ship *s, unsigned current_helm);
int      uw2_nb_start_path(uw2_nbattle *b, uw2_nb_path *path);
unsigned uw2_nb_step_options(uw2_nbattle *b, const uw2_nb_move_state *state,
                             uw2_nb_move_state out[3]);
int      uw2_nb_append_path(uw2_nbattle *b, uw2_nb_path *path, int cell);
int      uw2_nb_commit_path(uw2_nbattle *b, uw2_nb_path *path);
unsigned uw2_nb_pivots(const uw2_nbattle *b, int choices[2]);
int      uw2_nb_pivot(uw2_nbattle *b, int direction);

unsigned uw2_nb_targets(uw2_nbattle *b, unsigned out[UW2_NB_MAX_SHIPS]);
unsigned uw2_nb_active_escorts(uw2_nbattle *b,
                               unsigned out[UW2_NB_MAX_SHIPS]);
int      uw2_nb_can_withdraw(const uw2_nbattle *b);

/* Turn order: flagships first, then slots; inter-fleet alternation. */
void     uw2_nb_build_order(uw2_nbattle *b);
void     uw2_nb_check_flagships(uw2_nbattle *b);
int      uw2_nb_advance(uw2_nbattle *b);
int      uw2_nb_end_turn(uw2_nbattle *b);

/* Duel challenge checks (0x10098 / 0x12A61) and its outcome. */
int      uw2_nb_player_can_challenge(uw2_nbattle *b, unsigned target);
int      uw2_nb_enemy_can_challenge(uw2_nbattle *b, unsigned attacker);
unsigned uw2_nb_duel_opening_balance(const uw2_nbattle *b,
                                     unsigned opponent);
/* opponent — the enemy flagship from the player's point of view. For an enemy
 * challenge this is the attacking enemy flagship itself (actor remains the
 * current ship order[index]); for the player initiator — the enemy flagship.
 * Returns 1 for a decisive outcome (0/200) and applies side 3 rules. */
int      uw2_nb_duel_resolve(uw2_nbattle *b, unsigned opponent,
                             unsigned balance);

#endif /* UW2_NBATTLE_H_INCLUDED */

/* uw2_nai.h — the original's naval AI: three maps (attack, exposure, candidates),
 * destination selection, a route with the needed facing and one attack after the move.
 *
 * Specification: `Johanli_161226/.../game-details/naval-battle.md`
 * ("Computer-controlled ships"), quick scaffold —
 * `daikoukai2-starter-godot001/src/naval_opponent.gd`.
 * The addresses below are file offsets in MAIN.EXE from the research; they are listed in
 * `notes/findings/naval-ai.md`. The module is pure: no SDL or slot.
 */
#ifndef UW2_NAI_H_INCLUDED
#define UW2_NAI_H_INCLUDED

#include <stdint.h>

#include "uw2_nbattle.h"

#define UW2_NAI_ATTACK_NONE  0u
#define UW2_NAI_ATTACK_FIRE  1u
#define UW2_NAI_ATTACK_BOARD 2u
#define UW2_NAI_ATTACK_DUEL  3u
#define UW2_NAI_TARGET_NONE  0xFFFFFFFFu

/* Result of building the maps. The maps are one byte per hex, as in the original:
 * attack/exposure wrap into a byte, facing — 0..5 or -1. */
typedef struct {
    unsigned actor;
    unsigned orders;
    unsigned fire_mode;        /* 1 — Fire (`orders & 0x10`), 0 — Rush    */
    unsigned gun_range;        /* R: range of own guns (0 without guns)    */
    int      start_cell;
    int      target_cell;      /* movement target (flagship/order), -1 none */
    int      destination;      /* selected hex, -1 — no candidates        */
    uint8_t  attack[UW2_NB_CELLS];
    int8_t   facing[UW2_NB_CELLS];
    uint8_t  candidate[UW2_NB_CELLS];
    uint8_t  exposure[UW2_NB_CELLS];
} uw2_nai_plan;

typedef struct {
    unsigned actor;
    int      start_cell;
    int      end_cell;
    unsigned facing;
    unsigned orders;
    int      moved;
    int      pivoted;
    int      withdrew;
    unsigned attack;           /* UW2_NAI_ATTACK_*                        */
    unsigned target;           /* ships[] index or UW2_NAI_TARGET_NONE     */
    unsigned crew_loss;        /* target's crew loss after the attack      */
    unsigned hull_loss;        /* target's hull loss after the attack      */
} uw2_nai_result;

/* Build the maps and choose the destination for the current actor
 * (`b->order[b->index]`). Does not change the battle state and does not touch the PRNG. */
int uw2_nai_build(uw2_nbattle *b, uw2_nai_plan *out);

/* Run the computer's turn: morale/withdrawal, a route or a pivot in place,
 * then an attack (or a duel challenge). Returns 1 if anything was done. */
int uw2_nai_play(uw2_nbattle *b, uw2_nai_result *out);

#endif /* UW2_NAI_H_INCLUDED */

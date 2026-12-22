/* uw2_nbdata.h — assembling a naval battle from the save slot.
 *
 * Main sides: the protagonist's fleet (side 0) and the selected active
 * NPC fleet (side 1). Supporting fleets (2/3) are chosen by `uw2_nbsupport`
 * and the adapter assembles/places them there too; the storyline script_only mode is left
 * for later. The 6×6 world sample is passed by the caller: it is built by
 * `uw2_sea_battle_sample` around the defending fleet's center.
 */
#ifndef UW2_NBDATA_H_INCLUDED
#define UW2_NBDATA_H_INCLUDED

#include <stdint.h>

#include "uw2_nbattle.h"

/* Assemble a battle. incoming=0 — the player attacks (map center = enemy),
 * incoming=1 — the enemy attacks (map center = player). Returns 1 on success. */
int uw2_nbdata_build(uw2_nbattle *b, const uint8_t *slot, unsigned hero,
                     unsigned enemy_fleet, unsigned period, int incoming,
                     const uint8_t sample[36], uint32_t *rng);

#endif /* UW2_NBDATA_H_INCLUDED */

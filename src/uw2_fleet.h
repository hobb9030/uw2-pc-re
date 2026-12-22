/* uw2_fleet.h - NPC fleets: activity, speed, simple movement toward a target and
 * detection of a fleet near the player (first step, without a route graph).
 *
 * Fleet records live in our slot: 70 records of 0x85 bytes at +0x1DE0.
 * Offsets come from `game-details/npc/fleet-objectives.md`,
 * `fleet-navigation.md` and `daikoukai2-starter/tools/fleet_routes.py`.
 * This is an approximation [G]: long-term routing (622-node graph,
 * local 72x72 waypoints, strategic orders) has not been ported.
 */
#ifndef UW2_FLEET_H_INCLUDED
#define UW2_FLEET_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_sea.h"

#define UW2_FLEET_COUNT        70u
#define UW2_FLEET_SIZE         0x85u
#define UW2_FLEET_SHIPS        0x2Bu
#define UW2_FLEET_SHIP_SLOT    9u
#define UW2_FLEET_OFS_X        0x00u
#define UW2_FLEET_OFS_Y        0x02u
#define UW2_FLEET_OFS_TX       0x04u
#define UW2_FLEET_OFS_TY       0x06u
#define UW2_FLEET_OFS_ACC_X    0x18u
#define UW2_FLEET_OFS_ACC_Y    0x19u
#define UW2_FLEET_OFS_HEADING  0x1Au
#define UW2_FLEET_OFS_ORDER    0x1Bu
#define UW2_FLEET_OFS_FLAGS    0x29u
#define UW2_FLEET_OFS_ADMIRAL  0x2Au
#define UW2_FLEET_ACTIVE       0x01u
#define UW2_FLEET_DOCKED       0x10u
#define UW2_FLEET_NONE         0xFFFFFFFFu

/* The fleet is active and not docked. */
int uw2_fleet_active(const uint8_t *slot, unsigned id);

uint8_t *uw2_fleet_record(uint8_t *slot, unsigned id);
const uint8_t *uw2_fleet_record_const(const uint8_t *slot, unsigned id);

/* Speed (without current) in half-knots by the starter's NPC fleet formula:
 * minimum over ships, admiral level/Seamanship bonuses, Tacking on a
 * head wind. The current adds a movement step. */
unsigned uw2_fleet_speed(const uint8_t *slot, unsigned id,
                         const uw2_sea_assets *a, unsigned heading);

/* Advance all active NPC fleets by one tick toward their current target
 * (`+0x04/+0x06`). The hero's own fleet is skipped. */
void uw2_fleet_tick(uint8_t *slot, unsigned player_hero,
                    const uw2_sea_assets *a, uint32_t *rng);

/* First by id active NPC fleet within 2 cells on both axes of the
 * player's fleet; UW2_FLEET_NONE — none. */
unsigned uw2_fleet_near(const uint8_t *slot, unsigned player_hero);

#endif /* UW2_FLEET_H_INCLUDED */

/* uw2_nbsupport.h — selection of support fleets in naval combat (sides 2/3).
 *
 * Behaviour: `naval-battle.md` §Fleets that join a battle (`0x163E8`,
 * `0x162CA`). Up to four fleets participate: side 0 — protagonist's fleet,
 * 1 — main enemy, 2 — player's ally, 3 — support enemy.
 * Candidate: active, not in port (`+0x29 & 0x11 == 0x01`), not the two fighting
 * fleets, duty in block 5..9 (convoy/voyage), within 2 cells on
 * both axes from the player's fleet. Nation — `fleet_id / 10`. The first candidate of the
 * defender's nation supports the defender, the first candidate of the
 * attacker's nation — the attacker; a candidate of the defender's nation also passes
 * to the attacker's check after the defence choice. When the player belongs to
 * piracy (nation 6), no support arrives.
 */
#ifndef UW2_NBSUPPORT_H_INCLUDED
#define UW2_NBSUPPORT_H_INCLUDED

#include <stdint.h>

#define UW2_NBSUP_NO_FLEET     0xFFFFFFFFu
#define UW2_NBSUP_MSG_DEFENDER 779u  /* "%s %s will support the defending side." */
#define UW2_NBSUP_MSG_ATTACKER 780u  /* "%s %s will support the attacking side."  */

/* Choose support fleets. incoming=0 — the player attacks (the enemy
 * defends), incoming=1 — the enemy attacks (the player defends). Returns
 * player_support (side 2) and enemy_support (side 3) — fleet id or
 * UW2_NBSUP_NO_FLEET. Returns 1 on success (including with no support). */
int uw2_nbsupport_choose(const uint8_t *slot, unsigned hero,
                         unsigned player_fleet, unsigned enemy_fleet,
                         int incoming, unsigned *player_support,
                         unsigned *enemy_support);

#endif /* UW2_NBSUPPORT_H_INCLUDED */

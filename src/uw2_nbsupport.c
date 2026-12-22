/* uw2_nbsupport.c — selection of auxiliary fleets (see uw2_nbsupport.h). */
#include "uw2_nbsupport.h"

#include "uw2_fleet.h"
#include "uw2_save.h"

static unsigned sup_rd16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

int uw2_nbsupport_choose(const uint8_t *slot, unsigned hero,
                         unsigned player_fleet, unsigned enemy_fleet,
                         int incoming, unsigned *player_support,
                         unsigned *enemy_support)
{
    const uint8_t *hero_rec;
    const uint8_t *player_rec;
    unsigned px;
    unsigned py;
    unsigned attacker;
    unsigned defender;
    unsigned attacker_nation;
    unsigned defender_nation;
    int have_attacker = 0;
    int have_defender = 0;

    if (player_support != NULL) {
        *player_support = UW2_NBSUP_NO_FLEET;
    }
    if (enemy_support != NULL) {
        *enemy_support = UW2_NBSUP_NO_FLEET;
    }
    if (slot == NULL || hero >= UW2_SAVE_SAILORS ||
        player_fleet >= 70u || enemy_fleet >= 70u ||
        player_fleet == enemy_fleet) {
        return 0;
    }
    hero_rec = slot + UW2_SAVE_OFS_SAILORS +
               (size_t)hero * UW2_SAVE_SAILOR_SIZE;
    /* Player affiliation: nation in the low nibble of `+0x29`; 6 — Piracy. */
    if (((unsigned)hero_rec[0x29] & 0x0Fu) == 6u) {
        return 1;
    }
    player_rec = slot + UW2_SAVE_OFS_FLEETS +
                 (size_t)player_fleet * UW2_SAVE_FLEET_SIZE;
    px = sup_rd16(player_rec + UW2_FLEET_OFS_X);
    py = sup_rd16(player_rec + UW2_FLEET_OFS_Y);
    if (incoming != 0) {
        attacker = enemy_fleet;
        defender = player_fleet;
    } else {
        attacker = player_fleet;
        defender = enemy_fleet;
    }
    attacker_nation = attacker / 10u;
    defender_nation = defender / 10u;

    for (unsigned id = 0u; id < 70u; id++) {
        const uint8_t *rec;
        unsigned flags;
        unsigned pos;
        unsigned cx;
        unsigned cy;
        unsigned nation;
        unsigned dx;
        unsigned dy;

        if (id == player_fleet || id == enemy_fleet) {
            continue;
        }
        rec = slot + UW2_SAVE_OFS_FLEETS + (size_t)id * UW2_SAVE_FLEET_SIZE;
        flags = (unsigned)rec[UW2_FLEET_OFS_FLAGS];
        if ((flags & (UW2_FLEET_ACTIVE | UW2_FLEET_DOCKED)) !=
            UW2_FLEET_ACTIVE) {
            continue;
        }
        pos = id % 10u;
        if (pos < 5u) {                 /* merchant 1..4, base 0 do not join */
            continue;
        }
        cx = sup_rd16(rec + UW2_FLEET_OFS_X);
        cy = sup_rd16(rec + UW2_FLEET_OFS_Y);
        dx = (cx >= px) ? (cx - px) : (px - cx);
        dy = (cy >= py) ? (cy - py) : (py - cy);
        if (dx > 2u || dy > 2u) {
            continue;
        }
        nation = id / 10u;
        if (!have_defender && nation == defender_nation) {
            unsigned *out = (defender == player_fleet) ? player_support
                                                       : enemy_support;

            if (out != NULL) {
                *out = id;
            }
            have_defender = 1;
        } else if (!have_attacker && nation == attacker_nation) {
            unsigned *out = (attacker == player_fleet) ? player_support
                                                       : enemy_support;

            if (out != NULL) {
                *out = id;
            }
            have_attacker = 1;
        }
    }
    return 1;
}

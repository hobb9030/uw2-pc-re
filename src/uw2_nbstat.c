/* uw2_nbstat.c — consequences of a naval battle (see uw2_nbstat.h). */
#include "uw2_nbstat.h"

#include <string.h>

#include "uw2_duel.h"
#include "uw2_save.h"

#define NBSTAT_NATION_OFS    0x04D6u
#define NBSTAT_NATION_SIZE   0x20u
#define NBSTAT_NATIONS       7u
#define NBSTAT_FAME_OFS      0x05B6u
#define NBSTAT_FAME_SIZE     14u
#define NBSTAT_FAME_PIRACY   2u
#define NBSTAT_RANK          0x0Du
#define NBSTAT_FRIEND        6u
#define NBSTAT_RELATION      0x0Bu
#define NBSTAT_STATUS        0x12u
#define NBSTAT_SAILOR_FLEET  0x24u
#define NBSTAT_SAILOR_NATION 0x29u
#define NBSTAT_MARQUE_BASE   0x1Du
#define NBSTAT_SHARED_SECTION 0xBAu
#define NBSTAT_SHARED_SUBSEC  0xBBu
#define NBSTAT_SHARED_FLAGS   0xBEu  /* flags 16–23: 0x01, 0x02, 0x04 */

static unsigned st_rd16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static void st_wr16(uint8_t *p, unsigned v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static uint8_t *st_nation(uint8_t *slot, unsigned nation)
{
    if (slot == NULL || nation >= NBSTAT_NATIONS) {
        return NULL;
    }
    return slot + NBSTAT_NATION_OFS + (size_t)nation * NBSTAT_NATION_SIZE;
}

unsigned uw2_nbstat_home(const uint8_t *slot, unsigned hero)
{
    if (slot == NULL || hero >= UW2_SAVE_SAILORS) {
        return NBSTAT_NATIONS;
    }
    return (unsigned)slot[UW2_SAVE_OFS_SAILORS +
                         (size_t)hero * UW2_SAVE_SAILOR_SIZE +
                         NBSTAT_SAILOR_NATION] & 0x0Fu;
}

int uw2_nbstat_has_marque(const uint8_t *slot, unsigned home)
{
    const unsigned item = NBSTAT_MARQUE_BASE + home;

    if (slot == NULL || home >= NBSTAT_NATIONS) {
        return 0;
    }
    for (unsigned i = 0u; i < UW2_SAVE_ITEMS; i++) {
        if ((unsigned)slot[UW2_SAVE_OFS_ITEMS + i] == item) {
            return 1;
        }
    }
    return 0;
}

unsigned uw2_nbstat_class(const uint8_t *slot, unsigned home, unsigned target,
                          unsigned relation_raw)
{
    const uint8_t *hr;
    const uint8_t *tr;
    unsigned cls = 0u;

    if (slot == NULL || home >= NBSTAT_NATIONS || target >= NBSTAT_NATIONS) {
        return 0u;
    }
    hr = slot + NBSTAT_NATION_OFS + (size_t)home * NBSTAT_NATION_SIZE;
    tr = slot + NBSTAT_NATION_OFS + (size_t)target * NBSTAT_NATION_SIZE;
    if (!uw2_nbstat_has_marque(slot, home)) {
        return 0u;
    }
    cls = 1u;
    if (relation_raw <= 40u) {
        cls = 2u;
    }
    if ((tr[NBSTAT_STATUS + home] & 0x10u) != 0u) {
        cls = 3u;
    }
    if ((unsigned)hr[0x02] == target) {
        cls = 4u;
    }
    if (relation_raw >= 60u) {
        cls = 5u;
    }
    if ((hr[NBSTAT_STATUS + target] & 0x20u) != 0u) {
        cls = 6u;
    }
    return cls;
}

static void st_reset_shared_story(uint8_t *slot)
{
    slot[NBSTAT_SHARED_SECTION] = 0u;
    slot[NBSTAT_SHARED_SUBSEC] = 0u;
    slot[NBSTAT_SHARED_FLAGS] &= (uint8_t)~0x07u;
}

int uw2_nbstat_apply_ex(uint8_t *slot, unsigned hero, unsigned enemy_nation,
                        unsigned result, unsigned enemy_battle_level,
                        uint32_t *rng, unsigned *punishment)
{
    static const unsigned dipl_factor[7] = { 1u, 1u, 2u, 3u, 4u, 1u, 1u };
    static const unsigned target_scale[7] = { 30u, 30u, 10u, 6u, 3u, 90u, 60u };
    static const int home_mult[7] = { 1, 1, 2, 3, 4, -1, -1 };
    uint8_t *frec;
    uint8_t *hr;
    uint8_t *tr;
    uint8_t *hsp;
    unsigned home;
    unsigned relation;
    unsigned punish = UW2_NBSTAT_PUNISH_NONE;

    if (punishment != NULL) {
        *punishment = UW2_NBSTAT_PUNISH_NONE;
    }
    if (slot == NULL || rng == NULL || hero >= UW2_SAVE_FAME_HEROES ||
        enemy_nation >= NBSTAT_NATIONS) {
        return 0;
    }
    if ((result & 1u) != 0u) {
        return 0;
    }
    home = uw2_nbstat_home(slot, hero);
    if (home >= NBSTAT_NATIONS) {
        return 0;
    }
    frec = slot + NBSTAT_FAME_OFS + (size_t)hero * NBSTAT_FAME_SIZE;
    hr = st_nation(slot, home);
    tr = st_nation(slot, enemy_nation);
    hsp = slot + UW2_SAVE_OFS_SAILORS +
          (size_t)hero * UW2_SAVE_SAILOR_SIZE;

    /* 1. Piracy Fame: only 2, 4, 6; class by Relation BEFORE the penalty. */
    if (result == 2u || result == 4u || result == 6u) {
        const unsigned rel_start = hr[NBSTAT_RELATION + enemy_nation];
        const unsigned cls =
            uw2_nbstat_class(slot, home, enemy_nation, rel_start);
        const unsigned dipl = (home == 6u) ? 3u : dipl_factor[cls];
        const unsigned factor = (result == 2u) ? 1u : 3u;
        const unsigned l15 = (enemy_battle_level < 15u) ? enemy_battle_level
                                                        : 15u;
        const unsigned l30 = (enemy_battle_level < 30u) ? enemy_battle_level
                                                        : 30u;
        const unsigned add = 200u + factor * dipl * l15 * l30;
        unsigned fame = st_rd16(frec + NBSTAT_FAME_PIRACY) + add;

        if (fame > UW2_NBSTAT_FAME_MAX) {
            fame = UW2_NBSTAT_FAME_MAX;
        }
        st_wr16(frec + NBSTAT_FAME_PIRACY, fame);
    }

    /* 2. Relation: home→target −(3..7), then target→home = same. */
    {
        const unsigned loss = uw2_duel_random(rng, 5u) + 3u;
        unsigned rel = (unsigned)hr[NBSTAT_RELATION + enemy_nation];

        rel = (loss >= rel) ? 0u : (rel - loss);
        hr[NBSTAT_RELATION + enemy_nation] = (uint8_t)rel;
        tr[NBSTAT_RELATION + home] = (uint8_t)rel;
        relation = rel;
    }

    /* 3. Friendship: class by Relation AFTER the penalty. */
    {
        const unsigned cls =
            uw2_nbstat_class(slot, home, enemy_nation, relation);
        const unsigned roll = uw2_duel_random(rng, 5u) + 10u;

        if (enemy_nation != 6u) {
            const unsigned loss = (target_scale[cls] * roll) / 30u;
            unsigned fr = frec[NBSTAT_FRIEND + enemy_nation];

            frec[NBSTAT_FRIEND + enemy_nation] =
                (uint8_t)((loss >= fr) ? 0u : (fr - loss));
        }
        if (home != 6u) {
            if (enemy_nation != home) {
                const unsigned roll2 = uw2_duel_random(rng, 5u) + 5u;
                int cur = frec[NBSTAT_FRIEND + home];

                cur += (home_mult[cls] < 0) ? -(int)roll2
                                            : home_mult[cls] * (int)roll2;
                if (cur < 0) {
                    cur = 0;
                }
                if (cur > 200) {
                    cur = 200;
                }
                frec[NBSTAT_FRIEND + home] = (uint8_t)cur;
            } else {
                const unsigned extra = uw2_duel_random(rng, 5u) + 10u;
                unsigned fr = frec[NBSTAT_FRIEND + home];

                fr = (extra >= fr) ? 0u : (fr - extra);
                frec[NBSTAT_FRIEND + home] = (uint8_t)fr;
                if (fr <= 40u) {
                    /* exile: remove the rank and switch to piracy */
                    frec[NBSTAT_RANK] = 0u;
                    hsp[NBSTAT_SAILOR_NATION] =
                        (uint8_t)((hsp[NBSTAT_SAILOR_NATION] & 0xF0u) | 6u);
                    st_reset_shared_story(slot);
                    punish = UW2_NBSTAT_PUNISH_EXILE;
                } else if (fr <= 70u && frec[NBSTAT_RANK] != 0u) {
                    /* disgrace: remove the rank, keep affiliation */
                    frec[NBSTAT_RANK] = 0u;
                    st_reset_shared_story(slot);
                    punish = UW2_NBSTAT_PUNISH_SHAME;
                }
            }
        }
    }
    if (punishment != NULL) {
        *punishment = punish;
    }
    return 1;
}

int uw2_nbstat_apply(uint8_t *slot, unsigned hero, unsigned enemy_nation,
                     unsigned result, unsigned enemy_battle_level,
                     uint32_t *rng)
{
    return uw2_nbstat_apply_ex(slot, hero, enemy_nation, result,
                               enemy_battle_level, rng, NULL);
}

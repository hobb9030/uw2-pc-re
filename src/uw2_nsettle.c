/* uw2_nsettle.c — naval battle settlement.
 *
 * Checked against MAIN.EXE: 0x16040 (experience, returning shots, cleanup of the
 * player's sunk ships), 0x15302 (fleet loss), 0x15361 (capture),
 * 0x154D8/0x15573 (prize candidates and cargo), 0x13C92 (surrender). Addresses are
 * file addresses; image = file − 0x5600.
 */
#include "uw2_nsettle.h"

#include <stddef.h>
#include <string.h>

#include "uw2_bdata.h"
#include "uw2_duel.h"
#include "uw2_nbstat.h"
#include "uw2_save.h"
#include "uw2_sea.h"

#define NS_INSTANCE_RECORDS    65u  /* (0x4E14 - 0x47FC) / 0x18 */
#define NS_CAPTURE_INSTANCES   40u  /* 0xFD61: cmp byte [bp-1], 28h */
#define NS_JOURNAL_BATTLE      2u
#define NS_JOURNAL_FREE        0xFFFFu
#define NS_FLEET_ITEM          0x1Du
#define NS_FLEET_ORDER         0x1Bu
#define NS_FLEET_ARGUMENT      0x1Cu
#define NS_FLEET_CARGO         0x21u
#define NS_FLEET_CARGO_QTY     0x22u
#define NS_FLEET_TREASURY      0x24u
#define NS_FLEET_HOME          0x26u
#define NS_FLEET_STRENGTH      0x28u
#define NS_FLEET_FLAGS         0x29u
#define NS_FLEET_ADMIRAL       0x2Au
#define NS_FLEET_ACTIVE        0x01u
#define NS_FLEET_STORY         0x40u
#define NS_SAILOR_PORTRAIT     0x13u
#define NS_SAILOR_DUTY         0x26u
#define NS_SAILOR_FLEET        0x24u
#define NS_SAILOR_PORT         0x25u
#define NS_SAILOR_FLAGS        0x29u
#define NS_SAILOR_CAPTAIN      2u
#define NS_SAILOR_DUTY_OFF     6u
#define NS_ROSTER_OFS          0x1D85u
#define NS_ROSTER_N            30u
#define NS_CARGO_TYPES         8u

static unsigned ns_rd16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static uint32_t ns_rd32(const uint8_t *p)
{
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static void ns_wr16(uint8_t *p, unsigned v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static void ns_wr32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static uint8_t *ns_sailor(uint8_t *slot, unsigned id)
{
    if (slot == NULL || id >= UW2_SAVE_SAILORS) {
        return NULL;
    }
    return slot + UW2_SAVE_OFS_SAILORS +
           (size_t)id * UW2_SAVE_SAILOR_SIZE;
}

static uint8_t *ns_fleet(uint8_t *slot, unsigned id)
{
    if (slot == NULL || id >= UW2_SAVE_FLEETS) {
        return NULL;
    }
    return slot + UW2_SAVE_OFS_FLEETS +
           (size_t)id * UW2_SAVE_FLEET_SIZE;
}

static uint8_t *ns_ship(uint8_t *fleet, unsigned ship)
{
    if (fleet == NULL || ship >= UW2_SAVE_FLEET_SHIPS_N) {
        return NULL;
    }
    return fleet + UW2_SAVE_FLEET_SHIPS +
           (size_t)ship * UW2_SAVE_SHIP_SLOT;
}

static uint8_t *ns_supply(uint8_t *slot, unsigned ship)
{
    if (slot == NULL || ship >= UW2_SAVE_PROVISIONS) {
        return NULL;
    }
    return slot + UW2_SAVE_OFS_PROVISIONS +
           (size_t)ship * UW2_SAVE_PROVISION_SIZE;
}

static uint8_t *ns_instance(uint8_t *slot, unsigned id)
{
    if (slot == NULL || id >= NS_INSTANCE_RECORDS) {
        return NULL;
    }
    return slot + UW2_SAVE_OFS_SHIPINST +
           (size_t)id * UW2_SAVE_SHIPINST_SIZE;
}

static int ns_ship_on(const uint8_t *ship)
{
    return ship != NULL &&
           (ship[UW2_SAVE_SHIP_STATUS] & UW2_SAVE_SHIP_ON_MASK) ==
               UW2_SAVE_SHIP_ON;
}

static unsigned ns_fleet_active_count(uint8_t *slot, unsigned fleet)
{
    uint8_t *fl = ns_fleet(slot, fleet);
    unsigned n = 0u;

    if (fl == NULL) {
        return 0u;
    }
    for (unsigned i = 0u; i < UW2_SAVE_FLEET_SHIPS_N; i++) {
        if (ns_ship_on(ns_ship(fl, i))) {
            n++;
        }
    }
    return n;
}

/* 0x1D40F: fleet strength = ceil(sum of active ships' current durability / 5). */
static unsigned ns_fleet_strength(uint8_t *slot, unsigned fleet)
{
    uint8_t *fl = ns_fleet(slot, fleet);
    unsigned total = 0u;

    if (fl == NULL) {
        return 0u;
    }
    for (unsigned i = 0u; i < UW2_SAVE_FLEET_SHIPS_N; i++) {
        uint8_t *sl = ns_ship(fl, i);

        if (ns_ship_on(sl)) {
            total += (unsigned)sl[UW2_SEA_SHIP_DURABILITY];
        }
    }
    return ((total + 4u) / 5u) & 0xFFu;
}

static int ns_hero_commands(uint8_t *slot, unsigned hero, unsigned fleet)
{
    uint8_t *fl = ns_fleet(slot, fleet);

    if (fl == NULL) {
        return 0;
    }
    for (unsigned i = 0u; i < UW2_SAVE_FLEET_SHIPS_N; i++) {
        uint8_t *pr;

        if (!ns_ship_on(ns_ship(fl, i))) {
            continue;
        }
        pr = ns_supply(slot, i);
        if (pr != NULL && (unsigned)pr[UW2_SEA_SUP_CAPTAIN] == hero) {
            return 1;
        }
    }
    return 0;
}

/* 0x18229: the protagonist if not commanding a ship, then roster sailors
 * with duty above 2 (3..6). */
static unsigned ns_free_captains(uint8_t *slot, unsigned hero,
                                 unsigned fleet)
{
    unsigned n = 0u;
    const uint8_t *roster;

    if (slot == NULL) {
        return 0u;
    }
    if (!ns_hero_commands(slot, hero, fleet)) {
        n++;
    }
    roster = slot + NS_ROSTER_OFS;
    for (unsigned i = 0u; i < NS_ROSTER_N; i++) {
        uint8_t *sp;
        const unsigned id = (unsigned)roster[i];

        if (id == 0xFFu || id >= UW2_SAVE_SAILORS) {
            continue;
        }
        sp = ns_sailor(slot, id);
        if (sp != NULL && (unsigned)sp[NS_SAILOR_DUTY] > 2u) {
            n++;
        }
    }
    return n;
}

static int ns_captain_is_free(uint8_t *slot, unsigned hero,
                              unsigned fleet, unsigned captain)
{
    uint8_t *sp;
    const uint8_t *roster;

    if (slot == NULL || captain >= UW2_SAVE_SAILORS) {
        return 0;
    }
    if (captain == hero) {
        return !ns_hero_commands(slot, hero, fleet);
    }
    sp = ns_sailor(slot, captain);
    if (sp == NULL || (unsigned)sp[NS_SAILOR_DUTY] <= 2u) {
        return 0;
    }
    roster = slot + NS_ROSTER_OFS;
    for (unsigned i = 0u; i < NS_ROSTER_N; i++) {
        if ((unsigned)roster[i] == captain) {
            return 1;
        }
    }
    return 0;
}

unsigned uw2_nsettle_free_captains(const uint8_t *slot, unsigned hero,
                                   unsigned fleet, uint8_t *out,
                                   unsigned cap)
{
    const uint8_t *roster;
    unsigned n = 0u;

    if (slot == NULL || out == NULL || fleet >= UW2_SAVE_FLEETS ||
        hero >= UW2_SAVE_SAILORS) {
        return 0u;
    }
    if (ns_captain_is_free((uint8_t *)slot, hero, fleet, hero) && n < cap) {
        out[n++] = (uint8_t)hero;
    }
    roster = slot + NS_ROSTER_OFS;
    for (unsigned i = 0u; i < NS_ROSTER_N; i++) {
        const unsigned id = (unsigned)roster[i];

        if (id == 0xFFu || id >= UW2_SAVE_SAILORS || id == hero) {
            continue;
        }
        if (ns_captain_is_free((uint8_t *)slot, hero, fleet, id) && n < cap) {
            out[n++] = (uint8_t)id;
        }
    }
    return n;
}

/* 0xBD45: window 13×12 centered on the player's flagship, corners 0..39 / 0..36. */
static int ns_in_battle_view(int cell, int flagship_cell)
{
    const int fx = flagship_cell % (int)UW2_NB_W;
    const int fy = flagship_cell / (int)UW2_NB_W;
    const int cx = cell % (int)UW2_NB_W;
    const int cy = cell / (int)UW2_NB_W;
    int ox = fx - 6;
    int oy = fy - 6;

    if (ox < 0) {
        ox = 0;
    }
    if (ox > (int)UW2_NB_W - 13) {
        ox = (int)UW2_NB_W - 13;
    }
    if (oy < 0) {
        oy = 0;
    }
    if (oy > (int)UW2_NB_H - 12) {
        oy = (int)UW2_NB_H - 12;
    }
    return cx >= ox && cx < ox + 13 && cy >= oy && cy < oy + 12;
}

static const uw2_nb_ship *ns_player_flagship(const uw2_nbattle *b,
                                             unsigned player_fleet)
{
    const uw2_nb_ship *fallback = NULL;

    for (unsigned i = 0u; i < b->ship_count; i++) {
        const uw2_nb_ship *s = &b->ships[i];

        if (s->fleet_id == player_fleet && s->flagship) {
            return s;
        }
        if (s->side == 0u && s->flagship) {
            fallback = s;
        }
    }
    return fallback;
}

static void ns_write_ship(uint8_t *slot, const uw2_nb_ship *ship,
                          unsigned player_fleet)
{
    uint8_t *fl;
    uint8_t *sl;

    if (slot == NULL || ship == NULL || ship->fleet_id >= UW2_SAVE_FLEETS) {
        return;
    }
    fl = ns_fleet(slot, ship->fleet_id);
    sl = ns_ship(fl, ship->slot);
    if (sl == NULL) {
        return;
    }
    ns_wr16(sl + UW2_SEA_SHIP_CREW, ship->crew & 0xFFFFu);
    sl[UW2_SEA_SHIP_DURABILITY] = (uint8_t)ship->hull;
    sl[UW2_SEA_SHIP_MAX_DURABILITY] = (uint8_t)ship->max_hull;
    sl[UW2_SEA_SHIP_TACK] = (uint8_t)ship->turning;
    sl[UW2_SEA_SHIP_POWER] = (uint8_t)ship->drive;
    sl[UW2_SEA_SHIP_GUNS] = (uint8_t)ship->guns;

    if (ship->fleet_id == player_fleet) {
        uint8_t *pr = ns_supply(slot, ship->slot);

        if (pr != NULL) {
            ns_wr16(pr + UW2_SEA_SUP_SHOT, ship->ammo & 0xFFFFu);
        }
    }
}

/* 0x5B3F: completely clear the player's ship slot. */
static void ns_clear_player_ship(uint8_t *slot, unsigned fleet,
                                 unsigned ship_index, unsigned hero)
{
    uint8_t *fl = ns_fleet(slot, fleet);
    uint8_t *sl = ns_ship(fl, ship_index);
    uint8_t *pr = ns_supply(slot, ship_index);
    uint8_t *inst;
    unsigned captain;

    if (sl == NULL || pr == NULL) {
        return;
    }
    captain = (unsigned)pr[UW2_SEA_SUP_CAPTAIN];
    if (captain < UW2_SAVE_SAILORS && captain != hero) {
        uint8_t *sp = ns_sailor(slot, captain);

        if (sp != NULL) {
            sp[NS_SAILOR_DUTY] = NS_SAILOR_DUTY_OFF;
        }
    }
    inst = ns_instance(slot, (unsigned)sl[UW2_SAVE_SHIP_INSTANCE]);
    if (inst != NULL) {
        inst[0x11] = 0xFFu;
        inst[0x12] = 0u;
        inst[0x13] = 0u;
        ns_wr16(inst + 0x14, 0u);
        ns_wr16(inst + 0x16, 0u);
    }
    sl[0] = 0u;
    sl[1] = 0u;
    sl[2] = 0xFFu;
    sl[3] = 0xFFu;
    sl[4] = 0xFFu;
    sl[5] = 0xFFu;
    sl[6] = 0xFFu;
    sl[UW2_SAVE_SHIP_STATUS] = 0u;

    ns_wr16(pr + 0x00u, 0u);
    ns_wr16(pr + 0x02u, 0u);
    ns_wr16(pr + 0x04u, 0u);
    ns_wr16(pr + 0x06u, 0u);
    pr[0x08] = 0x19u;
    pr[0x0A] = 0u;
    pr[0x0B] = 0u;
    for (unsigned k = 0u; k < UW2_SAVE_PROV_GOODS_N; k++) {
        ns_wr16(pr + 0x0C + 2u * k, 0u);
        pr[UW2_SAVE_PROV_GOODS + k] = 0xFFu;
    }
    pr[UW2_SEA_SUP_CAPTAIN] = 0xFFu;
    pr[0x1C] = 0u;
    pr[0x1D] = 0u;
}

static int ns_add_capped(unsigned value, unsigned roll)
{
    unsigned v = value + roll;

    return (int)((v > 100u) ? 100u : v);
}

static void ns_write_sailor_combat(uint8_t *slot, unsigned sailor,
                                   const uw2_duel_fighter *f)
{
    uint8_t *sp = ns_sailor(slot, sailor);

    if (sp == NULL || f == NULL) {
        return;
    }
    sp[0x14] = (uint8_t)f->leadership;
    sp[0x15] = (uint8_t)f->seamanship;
    sp[0x16] = (uint8_t)f->knowledge;
    sp[0x17] = (uint8_t)f->intuition;
    sp[0x18] = (uint8_t)f->courage;
    sp[0x19] = (uint8_t)f->swordplay;
    sp[0x1D] = (uint8_t)f->battle_level;
    ns_wr16(sp + 0x20, f->battle_experience & 0xFFFFu);
}

unsigned uw2_nsettle_award_battle(uint8_t *slot, unsigned sailor,
                                  unsigned award, uint32_t *rng)
{
    uw2_duel_fighter fighter;
    unsigned promotions;

    if (!uw2_bdata_read_sailor(slot, sailor, &fighter)) {
        return 0u;
    }
    promotions = uw2_duel_add_experience(&fighter, award, rng);
    for (unsigned i = 0u; i < promotions; i++) {
        fighter.courage = (unsigned)ns_add_capped(
            fighter.courage, uw2_duel_random(rng, 3u));
        fighter.swordplay = (unsigned)ns_add_capped(
            fighter.swordplay, uw2_duel_random(rng, 2u));
    }
    ns_write_sailor_combat(slot, sailor, &fighter);
    return promotions;
}

unsigned uw2_nsettle_award_attack(uint8_t *slot, unsigned sailor,
                                  unsigned target_max_hull,
                                  int target_finished, uint32_t *rng)
{
    const unsigned award = target_finished
                               ? 10u * target_max_hull
                               : 10u;

    if (slot == NULL || sailor >= UW2_SAVE_SAILORS) {
        return 0u;
    }
    (void)uw2_nsettle_award_battle(slot, sailor, award, rng);
    return award;
}

static void ns_clear_goods(uint8_t *pr)
{
    for (unsigned k = 0u; k < UW2_SAVE_PROV_GOODS_N; k++) {
        ns_wr16(pr + 0x0C + 2u * k, 0u);
        pr[UW2_SAVE_PROV_GOODS + k] = 0xFFu;
    }
}

unsigned uw2_nsettle_surrender(uint8_t *slot, unsigned hero, int pirate)
{
    uint8_t *hero_sp;
    unsigned fleet;

    if (slot == NULL || hero >= UW2_SAVE_SAILORS) {
        return 0u;
    }
    hero_sp = ns_sailor(slot, hero);
    if (hero_sp == NULL) {
        return 0u;
    }
    fleet = (unsigned)hero_sp[NS_SAILOR_FLEET];
    if (ns_fleet(slot, fleet) == NULL) {
        return 0u;
    }

    {
        const uint32_t cash = ns_rd32(slot + UW2_SAVE_OFS_GOLD);
        unsigned message = 825u;

        if (pirate) {
            const int32_t signed_cash = (int32_t)cash;

            if (signed_cash < 1000) {
                ns_wr32(slot + UW2_SAVE_OFS_GOLD,
                        (uint32_t)(cash + 1000u));
                message = 827u;
            } else if (signed_cash < 10000) {
                message = 828u;
            } else {
                ns_wr32(slot + UW2_SAVE_OFS_GOLD, 5000u);
                message = 829u;
            }
        } else {
            ns_wr32(slot + UW2_SAVE_OFS_GOLD,
                    (uint32_t)(((uint64_t)cash * 2u) / 3u));
        }

        for (unsigned i = 0u; i < UW2_SAVE_FLEET_SHIPS_N; i++) {
            uint8_t *pr;

            if (!ns_ship_on(ns_ship(ns_fleet(slot, fleet), i))) {
                continue;
            }
            pr = ns_supply(slot, i);
            if (pr == NULL) {
                continue;
            }
            if (pirate) {
                ns_clear_goods(pr);
            } else {
                for (unsigned k = 0u; k < UW2_SAVE_PROV_GOODS_N; k++) {
                    unsigned qty =
                        ns_rd16(pr + 0x0C + 2u * k);
                    unsigned remaining = (qty * 2u) / 3u;

                    ns_wr16(pr + 0x0C + 2u * k, remaining);
                    if (remaining == 0u) {
                        pr[UW2_SAVE_PROV_GOODS + k] = 0xFFu;
                    }
                }
            }
        }
        return message;
    }
}

static int ns_journal_add(uint8_t *slot, unsigned fleet, unsigned phrase,
                          unsigned *index_out)
{
    uint8_t *base;
    unsigned index = UW2_SAVE_JOURNAL_N;

    if (slot == NULL || fleet >= UW2_SAVE_FLEETS) {
        return 0;
    }
    base = slot + UW2_SAVE_OFS_JOURNAL;
    for (unsigned i = 0u; i < UW2_SAVE_JOURNAL_N; i++) {
        if (ns_rd16(base + i * UW2_SAVE_JOURNAL_SIZE) ==
            NS_JOURNAL_FREE) {
            index = i;
            break;
        }
    }
    if (index == UW2_SAVE_JOURNAL_N) {
        memmove(base, base + UW2_SAVE_JOURNAL_SIZE,
                (size_t)(UW2_SAVE_JOURNAL_N - 1u) *
                    UW2_SAVE_JOURNAL_SIZE);
        index = UW2_SAVE_JOURNAL_N - 1u;
    }
    {
        uint8_t *r = base + (size_t)index * UW2_SAVE_JOURNAL_SIZE;
        const unsigned date =
            ((unsigned)slot[UW2_SAVE_OFS_YEAR] * 12u +
             (unsigned)slot[UW2_SAVE_OFS_MONTH]) * 31u +
            (unsigned)slot[UW2_SAVE_OFS_DAY];

        ns_wr16(r + 0, date);
        ns_wr16(r + 2, NS_JOURNAL_BATTLE);
        ns_wr16(r + 4, fleet);
        ns_wr16(r + 6, phrase);
        ns_wr16(r + 8, 0u);
        ns_wr16(r + 10, 0u);
        r[12] = 0xFFu;
        r[13] = 0xFFu;
        r[14] = 0xFFu;
        r[15] = 0xFFu;
    }
    if (index_out != NULL) {
        *index_out = index;
    }
    return 1;
}

static void ns_award_prizes(uw2_nsettle *out, uint8_t *slot)
{
    uint8_t *fl;
    unsigned gold_units;
    unsigned money;
    uint32_t gold;

    if (slot == NULL || out == NULL ||
        (out->result != UW2_NB_OUT_ENEMY_FLAGSHIP_LOST &&
         out->result != UW2_NB_OUT_DUEL_WON) ||
        out->enemy_fleet == UW2_NS_NO_FLEET) {
        return;
    }
    fl = ns_fleet(slot, out->enemy_fleet);
    if (fl == NULL) {
        return;
    }
    gold_units = ns_rd16(fl + NS_FLEET_TREASURY);
    money = ((gold_units + 1u) & 0xFFFFu) * 100u;
    out->prize_gold = money;
    gold = ns_rd32(slot + UW2_SAVE_OFS_GOLD);
    ns_wr32(slot + UW2_SAVE_OFS_GOLD, gold + (uint32_t)money);

    out->prize_item = (unsigned)fl[NS_FLEET_ITEM];
    if (out->prize_item != UW2_NS_PRIZE_ITEM_NONE) {
        for (unsigned i = 0u; i < UW2_SAVE_ITEMS; i++) {
            if (slot[UW2_SAVE_OFS_ITEMS + i] == 0xFFu) {
                slot[UW2_SAVE_OFS_ITEMS + i] =
                    (uint8_t)out->prize_item;
                out->prize_item_taken = 1;
                break;
            }
        }
    }
}

static void ns_candidate_holds(uw2_nsettle *out, uint8_t *slot,
                               const uw2_nbattle *b, unsigned *capacity,
                               unsigned *holds, unsigned *ammo)
{
    unsigned cap = 0u;

    for (unsigned i = 0u; i < out->candidate_count; i++) {
        const uw2_nb_ship *s = &b->ships[out->candidates[i]];
        uint8_t *fl = ns_fleet(slot, s->fleet_id);
        uint8_t *sl = ns_ship(fl, s->slot);
        uint8_t *inst = sl != NULL
                            ? ns_instance(slot,
                                          (unsigned)sl[UW2_SAVE_SHIP_INSTANCE])
                            : NULL;
        unsigned hold = inst != NULL
                            ? ns_rd16(inst + 0x16)
                            : 0u;

        if (holds != NULL) {
            holds[i] = hold;
        }
        if (ammo != NULL) {
            ammo[i] = s->ammo & 0xFFFFu;
        }
        cap += hold;
    }
    if (capacity != NULL) {
        *capacity = cap;
    }
}

static void ns_build_stock(uw2_nsettle *out, const uw2_nbattle *b,
                           uint8_t *slot, uint32_t *rng)
{
    uint8_t *fl;
    unsigned cargo_id;
    unsigned qty;
    unsigned goods_total = 0u;
    unsigned per_ship = 0u;
    unsigned capacity = 0u;
    unsigned T;
    unsigned cand;
    unsigned holds[UW2_NB_MAX_SHIPS];
    unsigned ammo[UW2_NB_MAX_SHIPS];

    out->cargo_id = UW2_NS_CARGO_NONE;
    out->cargo_per_ship = 0u;
    memset(&out->stock, 0, sizeof out->stock);
    if (out->enemy_fleet == UW2_NS_NO_FLEET || out->candidate_count == 0u ||
        (out->result != UW2_NB_OUT_ENEMY_FLAGSHIP_LOST &&
         out->result != UW2_NB_OUT_DUEL_WON)) {
        return;
    }
    fl = ns_fleet(slot, out->enemy_fleet);
    if (fl == NULL) {
        return;
    }
    cargo_id = (unsigned)fl[NS_FLEET_CARGO];
    qty = ns_rd16(fl + NS_FLEET_CARGO_QTY);
    cand = out->candidate_count;
    T = out->surviving_enemy;
    if (T == 0u) {
        return;
    }
    ns_candidate_holds(out, slot, b, &capacity, holds, ammo);

    if (cargo_id != UW2_NS_CARGO_NONE) {
        goods_total = (unsigned)(((uint64_t)qty * cand) / T) & 0xFFFFu;
        ns_wr16(fl + NS_FLEET_CARGO_QTY, goods_total);
    } else {
        const unsigned roll2 = uw2_duel_random(rng, 2u);

        if (roll2 != 0u &&
            (out->enemy_fleet % 10u) >= 1u &&
            (out->enemy_fleet % 10u) <= 4u) {
            unsigned roll10 = uw2_duel_random(rng, 10u);

            if (roll10 != 0u) {
                cargo_id = 10u + uw2_duel_random(rng, 6u);
                goods_total = capacity / 5u;
            } else {
                cargo_id = 26u + uw2_duel_random(rng, 7u);
                goods_total = (capacity / 4u) / 5u;
            }
            fl[NS_FLEET_CARGO] = (uint8_t)cargo_id;
            ns_wr16(fl + NS_FLEET_CARGO_QTY, goods_total & 0xFFFFu);
        } else {
            ns_wr16(fl + NS_FLEET_CARGO_QTY, 0u);
        }
    }

    if (cargo_id != UW2_NS_CARGO_NONE) {
        per_ship = (goods_total & 0xFFFFu) / cand;
    }
    out->cargo_id = cargo_id;
    out->cargo_per_ship = per_ship;
    out->stock.cargo = per_ship * cand;

    for (unsigned i = 0u; i < cand; i++) {
        unsigned room;
        unsigned roll;
        const unsigned hold = holds[i];
        const unsigned shots = ammo[i];

        room = (hold - shots - per_ship) & 0xFFFFu;
        roll = uw2_duel_random(rng, 5u);
        out->stock.water += (((30u + roll) * room) & 0xFFFFu) / 100u;
        roll = uw2_duel_random(rng, 5u);
        out->stock.food += (((30u + roll) * room) & 0xFFFFu) / 100u;
        roll = uw2_duel_random(rng, 2u);
        out->stock.lumber += (((2u + roll) * room) & 0xFFFFu) / 100u;
        out->stock.shot += shots;
    }
}

void uw2_nsettle_init(uw2_nsettle *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof *out);
    out->player_fleet = UW2_NS_NO_FLEET;
    out->enemy_fleet = UW2_NS_NO_FLEET;
    out->enemy_admiral = 0xFFu;
    out->prize_item = UW2_NS_PRIZE_ITEM_NONE;
    out->cargo_id = UW2_NS_CARGO_NONE;
}

int uw2_nsettle_apply(uw2_nsettle *out, uw2_nbattle *b, uint8_t *slot,
                      unsigned hero, uint32_t *rng)
{
    uint8_t *hero_sp;
    unsigned player_fleet;
    unsigned enemy_fleet = UW2_NS_NO_FLEET;
    const uw2_nb_ship *flagship;
    unsigned hull_total = 0u;
    unsigned xp = 0u;

    (void)rng;
    if (out == NULL || b == NULL || slot == NULL || hero >= UW2_SAVE_SAILORS ||
        out->settled || b->outcome == UW2_NB_OUT_NONE) {
        return 0;
    }
    hero_sp = ns_sailor(slot, hero);
    if (hero_sp == NULL) {
        return 0;
    }
    player_fleet = (unsigned)hero_sp[NS_SAILOR_FLEET];
    if (player_fleet >= UW2_SAVE_FLEETS) {
        player_fleet = b->side_ids[0];
    }
    if (player_fleet >= UW2_SAVE_FLEETS) {
        return 0;
    }
    if (b->side_ids[1] < UW2_SAVE_FLEETS) {
        enemy_fleet = b->side_ids[1];
    } else {
        for (unsigned i = 0u; i < b->ship_count; i++) {
            if (b->ships[i].side == 1u &&
                b->ships[i].fleet_id < UW2_SAVE_FLEETS) {
                enemy_fleet = b->ships[i].fleet_id;
                break;
            }
        }
    }
    flagship = ns_player_flagship(b, player_fleet);
    if (flagship == NULL) {
        return 0;
    }

    out->result = b->outcome;
    out->victory = (out->result == UW2_NB_OUT_ENEMY_WITHDREW ||
                    out->result == UW2_NB_OUT_ENEMY_FLAGSHIP_LOST ||
                    out->result == UW2_NB_OUT_DUEL_WON) ? 1 : 0;
    out->retreat = (out->result == UW2_NB_OUT_PLAYER_WITHDREW ||
                    out->result == UW2_NB_OUT_SURRENDERED) ? 1 : 0;
    out->game_over = (out->result == UW2_NB_OUT_PLAYER_FLAGSHIP_LOST ||
                      out->result == UW2_NB_OUT_DUEL_LOST) ? 1 : 0;
    out->player_fleet = player_fleet;
    out->enemy_fleet = enemy_fleet;
    out->enemy_nation = enemy_fleet / 10u;
    if (enemy_fleet < UW2_SAVE_FLEETS) {
        uint8_t *efl = ns_fleet(slot, enemy_fleet);

        if (efl != NULL) {
            out->enemy_admiral = (unsigned)efl[NS_FLEET_ADMIRAL];
        }
    }
    out->enemy_admiral_level = b->enemy_admiral_level;
    if (out->enemy_admiral_level == 0u &&
        out->enemy_admiral < UW2_SAVE_SAILORS) {
        uint8_t *asp = ns_sailor(slot, out->enemy_admiral);

        if (asp != NULL) {
            out->enemy_admiral_level = (unsigned)asp[0x1D];
        }
    }

    for (unsigned i = 0u; i < b->ship_count; i++) {
        ns_write_ship(slot, &b->ships[i], player_fleet);
    }
    if (!out->game_over) {
        for (unsigned i = 0u; i < b->ship_count; i++) {
            if (b->ships[i].fleet_id == player_fleet &&
                b->ships[i].hull == 0u) {
                ns_clear_player_ship(slot, player_fleet,
                                     b->ships[i].slot, hero);
            }
        }
    }

    for (unsigned i = 0u; i < b->ship_count; i++) {
        if ((b->ships[i].side & 1u) != (flagship->side & 1u)) {
            hull_total += b->ships[i].max_hull;
        }
    }
    out->enemy_hull_total = hull_total;
    out->victory_experience = 0u;
    if (!out->game_over && (out->result & 1u) == 0u &&
        !b->prebattle_ended) {
        if (out->result == UW2_NB_OUT_ENEMY_WITHDREW ||
            out->result == UW2_NB_OUT_ENEMY_FLAGSHIP_LOST ||
            out->result == UW2_NB_OUT_DUEL_WON) {
            xp = hull_total / 5u;
        }
        out->victory_experience = xp;
        if (xp > 0u) {
            uint8_t *pfl = ns_fleet(slot, player_fleet);

            for (unsigned i = 0u; i < UW2_SAVE_FLEET_SHIPS_N; i++) {
                uint8_t *pr;
                unsigned captain;

                if (!ns_ship_on(ns_ship(pfl, i))) {
                    continue;
                }
                pr = ns_supply(slot, i);
                if (pr == NULL) {
                    continue;
                }
                captain = (unsigned)pr[UW2_SEA_SUP_CAPTAIN];
                if (captain < UW2_SAVE_SAILORS) {
                    (void)uw2_nsettle_award_battle(slot, captain, xp, rng);
                }
            }
        }
    }

    out->active_player_ships = ns_fleet_active_count(slot, player_fleet);
    out->free_captains = ns_free_captains(slot, hero, player_fleet);
    out->candidate_count = 0u;
    out->surviving_enemy = 0u;
    if (out->result == UW2_NB_OUT_ENEMY_FLAGSHIP_LOST ||
        out->result == UW2_NB_OUT_DUEL_WON) {
        uint8_t *efl = ns_fleet(slot, enemy_fleet);

        if (enemy_fleet < UW2_SAVE_FLEETS && efl != NULL) {
            for (unsigned i = 0u; i < b->ship_count; i++) {
                const uw2_nb_ship *s = &b->ships[i];
                uint8_t *sl;

                if (s->fleet_id != enemy_fleet || s->hull == 0u) {
                    continue;
                }
                out->surviving_enemy++;
                if (!ns_in_battle_view(s->cell, flagship->cell) ||
                    out->candidate_count >= UW2_NB_MAX_SHIPS) {
                    continue;
                }
                out->candidates[out->candidate_count] = i;
                out->candidate_captured[out->candidate_count] = 0u;
                sl = ns_ship(efl, s->slot);
                out->candidate_status[out->candidate_count] =
                    sl != NULL ? sl[UW2_SAVE_SHIP_STATUS] : 0u;
                out->candidate_count++;
            }
        }
        {
            unsigned room;
            unsigned free_captains = out->free_captains;
            unsigned k = out->candidate_count;

            if (free_captains < k) {
                k = free_captains;
            }
            room = (out->active_player_ships < 10u)
                       ? 10u - out->active_player_ships
                       : 0u;
            if (room < k) {
                k = room;
            }
            out->capture_limit = k;
        }
    } else {
        out->capture_limit = 0u;
    }

    (void)ns_award_prizes(out, slot);
    ns_build_stock(out, b, slot, rng);

    {
        unsigned phrase;
        int add = 0;

        if (out->result == UW2_NB_OUT_NIGHTFALL) {
            phrase = 1u;
            add = 1;
        } else if (out->result == UW2_NB_OUT_ENEMY_WITHDREW ||
                   out->result == UW2_NB_OUT_ENEMY_FLAGSHIP_LOST ||
                   out->result == UW2_NB_OUT_DUEL_WON) {
            phrase = 0u;
            add = 1;
        } else if (out->result == UW2_NB_OUT_PLAYER_WITHDREW ||
                   out->result == UW2_NB_OUT_SURRENDERED) {
            phrase = 2u;
            add = 1;
        }
        if (add && enemy_fleet < UW2_SAVE_FLEETS) {
            out->journal_written = ns_journal_add(
                slot, enemy_fleet, phrase, &out->journal_index);
        }
    }
    /* Battle consequences (even outcomes): Piracy Fame, Relations, Friendship,
     * exile/disgrace — `uw2_nbstat` (friendship.md §Naval-victory rules).
     * At the end, so as not to shift the prize/cargo PRNG sequence. */
    (void)uw2_nbstat_apply_ex(slot, hero, out->enemy_nation, out->result,
                              out->enemy_admiral_level, rng,
                              &out->punishment);
    slot[UW2_SAVE_OFS_TICK] = (uint8_t)(b->period & 0xFFu);
    out->settled = 1;
    return 1;
}

int uw2_nsettle_finish(uw2_nsettle *out, uw2_nbattle *b, uint8_t *slot,
                       unsigned hero, uint32_t *rng)
{
    unsigned fleets[UW2_NB_MAX_SHIPS + 4u];
    unsigned nf = 0u;

    if (out == NULL || b == NULL || slot == NULL ||
        !out->settled || out->finalized || hero >= UW2_SAVE_SAILORS) {
        return 0;
    }
    if (out->game_over) {
        out->finalized = 1;
        return 1;
    }
    for (unsigned i = 0u; i < b->ship_count; i++) {
        const unsigned fid = b->ships[i].fleet_id;
        int found = 0;

        if (fid >= UW2_SAVE_FLEETS || fid == out->player_fleet) {
            continue;
        }
        for (unsigned k = 0u; k < nf; k++) {
            if (fleets[k] == fid) {
                found = 1;
                break;
            }
        }
        if (!found && nf < UW2_NB_MAX_SHIPS + 4u) {
            fleets[nf++] = fid;
        }
    }
    if (out->enemy_fleet < UW2_SAVE_FLEETS &&
        out->enemy_fleet != out->player_fleet) {
        int found = 0;

        for (unsigned k = 0u; k < nf; k++) {
            if (fleets[k] == out->enemy_fleet) {
                found = 1;
                break;
            }
        }
        if (!found && nf < UW2_NB_MAX_SHIPS + 4u) {
            fleets[nf++] = out->enemy_fleet;
        }
    }

    /* Sunk ships of computer fleets lose only their slot status. */
    for (unsigned i = 0u; i < b->ship_count; i++) {
        const uw2_nb_ship *s = &b->ships[i];

        if (s->fleet_id >= UW2_SAVE_FLEETS ||
            s->fleet_id == out->player_fleet || s->hull != 0u) {
            continue;
        }
        {
            uint8_t *fl = ns_fleet(slot, s->fleet_id);
            uint8_t *sl = ns_ship(fl, s->slot);

            if (sl != NULL) {
                sl[UW2_SAVE_SHIP_STATUS] = 0u;
            }
        }
    }

    for (unsigned k = 0u; k < nf; k++) {
        const unsigned fid = fleets[k];
        uint8_t *fl = ns_fleet(slot, fid);
        unsigned admiral;
        int lost = 0;

        if (fl == NULL) {
            continue;
        }
        admiral = (unsigned)fl[NS_FLEET_ADMIRAL];
        if (out->result == UW2_NB_OUT_DUEL_WON) {
            lost = 1;
        }
        for (unsigned i = 0u; i < b->ship_count; i++) {
            const uw2_nb_ship *s = &b->ships[i];

            if (s->fleet_id == fid && s->flagship &&
                (s->crew == 0u || s->hull == 0u)) {
                lost = 1;
            }
        }
        if (admiral < UW2_SAVE_SAILORS) {
            uint8_t *asp = ns_sailor(slot, admiral);

            if (asp != NULL && (asp[NS_SAILOR_FLAGS] & 0x20u) == 0u) {
                lost = 1;
            }
        }
        if (lost) {
            fl[NS_FLEET_STRENGTH] = 0u;
            fl[NS_FLEET_FLAGS] &= (uint8_t)~NS_FLEET_ACTIVE;
            fl[NS_FLEET_ADMIRAL] = 0xFFu;
            for (unsigned i = 0u; i < UW2_SAVE_FLEET_SHIPS_N; i++) {
                uint8_t *sl = ns_ship(fl, i);

                if (sl != NULL) {
                    sl[UW2_SAVE_SHIP_STATUS] = 0u;
                }
            }
            if (admiral < UW2_SAVE_SAILORS) {
                uint8_t *asp = ns_sailor(slot, admiral);

                if (asp != NULL) {
                    asp[NS_SAILOR_DUTY] = 0u;
                    asp[NS_SAILOR_FLEET] = 0xFFu;
                    asp[NS_SAILOR_PORT] =
                        (uint8_t)uw2_duel_random(rng, 42u);
                    if ((asp[NS_SAILOR_PORTRAIT] & 0xC0u) != 0u) {
                        asp[NS_SAILOR_FLAGS] &= (uint8_t)~0x20u;
                    }
                }
            }
        } else {
            fl[NS_FLEET_STRENGTH] = (uint8_t)ns_fleet_strength(slot, fid);
            if (out->result == UW2_NB_OUT_SURRENDERED &&
                fid == out->enemy_fleet &&
                (fl[NS_FLEET_FLAGS] & NS_FLEET_STORY) == 0u &&
                (unsigned)fl[NS_FLEET_ORDER] != 7u) {
                unsigned home = (unsigned)fl[NS_FLEET_HOME];

                if (home < 130u) {
                    uint8_t *port = slot + UW2_SAVE_OFS_PORTS +
                                    (size_t)home * UW2_SEA_PORT_SIZE;

                    fl[NS_FLEET_ORDER] = 0u;
                    fl[NS_FLEET_ARGUMENT] = (uint8_t)home;
                    ns_wr16(fl + UW2_SEA_FLEET_TX,
                            ns_rd16(port + UW2_SEA_PORT_X));
                    ns_wr16(fl + UW2_SEA_FLEET_TY,
                            ns_rd16(port + UW2_SEA_PORT_Y));
                }
            }
        }
    }
    {
        uint8_t *pfl = ns_fleet(slot, out->player_fleet);

        if (pfl != NULL) {
            pfl[NS_FLEET_STRENGTH] =
                (uint8_t)ns_fleet_strength(slot, out->player_fleet);
        }
    }
    out->finalized = 1;
    return 1;
}

int uw2_nsettle_capture(uw2_nsettle *out, uw2_nbattle *b, uint8_t *slot,
                        unsigned hero, unsigned candidate_index,
                        unsigned captain, const char *name)
{
    uint8_t *pfl;
    uint8_t *efl;
    uint8_t *esl;
    uint8_t *einst;
    uint8_t *nsl;
    uint8_t *npr;
    uint8_t *ninst;
    unsigned enemy_ship;
    unsigned free_ship = UW2_SAVE_FLEET_SHIPS_N;
    unsigned free_inst = NS_CAPTURE_INSTANCES;
    unsigned crew;
    size_t name_len;

    if (out == NULL || b == NULL || slot == NULL || hero >= UW2_SAVE_SAILORS ||
        !out->settled || name == NULL || name[0] == '\0' ||
        candidate_index >= out->candidate_count ||
        out->candidate_captured[candidate_index] != 0u ||
        out->captured_count >= out->capture_limit ||
        !ns_captain_is_free(slot, hero, out->player_fleet, captain)) {
        return 0;
    }
    enemy_ship = out->candidates[candidate_index];
    if (enemy_ship >= b->ship_count ||
        b->ships[enemy_ship].hull == 0u ||
        out->enemy_fleet == UW2_NS_NO_FLEET) {
        return 0;
    }
    pfl = ns_fleet(slot, out->player_fleet);
    efl = ns_fleet(slot, out->enemy_fleet);
    if (pfl == NULL || efl == NULL) {
        return 0;
    }
    esl = ns_ship(efl, b->ships[enemy_ship].slot);
    if (esl == NULL) {
        return 0;
    }
    einst = ns_instance(slot, (unsigned)esl[UW2_SAVE_SHIP_INSTANCE]);
    if (einst == NULL) {
        return 0;
    }
    for (unsigned i = 0u; i < UW2_SAVE_FLEET_SHIPS_N; i++) {
        uint8_t *sl = ns_ship(pfl, i);

        if (sl != NULL && (sl[UW2_SAVE_SHIP_STATUS] & 0x30u) == 0u) {
            free_ship = i;
            break;
        }
    }
    if (free_ship >= UW2_SAVE_FLEET_SHIPS_N) {
        return 0;
    }
    for (unsigned i = 0u; i < NS_CAPTURE_INSTANCES; i++) {
        uint8_t *inst = ns_instance(slot, i);

        if (inst != NULL && inst[0x11] == 0xFFu) {
            free_inst = i;
            break;
        }
    }
    if (free_inst >= NS_CAPTURE_INSTANCES) {
        return 0;
    }
    nsl = ns_ship(pfl, free_ship);
    npr = ns_supply(slot, free_ship);
    ninst = ns_instance(slot, free_inst);
    if (nsl == NULL || npr == NULL || ninst == NULL) {
        return 0;
    }

    crew = (b->ships[enemy_ship].crew / 10u);
    {
        const unsigned bunks = ns_rd16(einst + 0x14);

        if (crew > bunks) {
            crew = bunks;
        }
    }

    memset(ninst, 0, 0x18u);
    name_len = strlen(name);
    if (name_len > 15u) {
        name_len = 15u;
    }
    memcpy(ninst, name, name_len);
    ninst[0x11] = einst[0x11];
    ninst[0x12] = einst[0x12];
    ninst[0x13] = einst[0x13];
    ns_wr16(ninst + 0x14, ns_rd16(einst + 0x14));
    ns_wr16(ninst + 0x16, ns_rd16(einst + 0x16));

    ns_wr16(nsl + 0x00, crew);
    nsl[0x02] = esl[0x02];
    nsl[0x03] = esl[0x03];
    nsl[0x04] = esl[0x04];
    nsl[0x05] = esl[0x05];
    nsl[0x06] = esl[0x06];
    nsl[0x07] = (uint8_t)free_inst;
    nsl[0x08] = out->candidate_status[candidate_index];

    ns_wr16(npr + 0x00, 0u);
    ns_wr16(npr + 0x02, 0u);
    ns_wr16(npr + 0x04, 0u);
    ns_wr16(npr + 0x06, 0u);
    npr[0x08] = 25u;
    npr[0x09] = 50u;
    npr[0x0A] = 0u;
    npr[0x0B] = 0u;
    ns_clear_goods(npr);
    npr[UW2_SEA_SUP_CAPTAIN] = (uint8_t)captain;
    npr[0x1C] = 60u;
    /* npr[0x1D] — the figure — is not touched. */

    {
        uint8_t *csp = ns_sailor(slot, captain);

        if (csp == NULL) {
            return 0;
        }
        csp[NS_SAILOR_DUTY] = NS_SAILOR_CAPTAIN;
    }
    out->candidate_captured[candidate_index] = 1u;
    out->captured_count++;
    if (out->active_player_ships < 0xFFFFFFFFu) {
        out->active_player_ships++;
    }
    if (out->free_captains > 0u) {
        out->free_captains--;
    }
    return 1;
}

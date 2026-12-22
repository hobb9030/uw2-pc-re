/* uw2_nbdata.c — save slot adapter for the naval battle.
 *
 * Two main sides: the protagonist's fleet and the selected active NPC fleet.
 * Ship data — the same as in the sea slice (`uw2_sea`): fleet slots
 * +0x1DE0, ships +0x2B, supplies +0x423E, instances +0x47FC, models
 * +0x4E14, sailors +0x612. Preparation repeats `naval_deployment.gd` and
 * `naval_turn.gd`: map/wind/deployment, then NPC ammunition, then
 * the turn queue.
 *
 * Supporting fleets (sides 2/3) are selected via `uw2_nbsupport` and
 * assembled/deployed here. Not ported yet: the story
 * `script_only`; capture/prizes/experience — that is `uw2_nsettle`.
 */
#include "uw2_nbdata.h"

#include <string.h>

#include "uw2_bdata.h"
#include "uw2_duel.h"
#include "uw2_fleet.h"
#include "uw2_nbsupport.h"
#include "uw2_save.h"
#include "uw2_sea.h"

static unsigned nbdata_rd16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static const uint8_t *nbdata_sailor(const uint8_t *slot, unsigned id)
{
    if (slot == NULL || id >= UW2_SAVE_SAILORS) {
        return NULL;
    }
    return slot + UW2_SAVE_OFS_SAILORS +
           (size_t)id * UW2_SAVE_SAILOR_SIZE;
}

static const uint8_t *nbdata_fleet(const uint8_t *slot, unsigned id)
{
    if (slot == NULL || id >= 70u) {
        return NULL;
    }
    return slot + UW2_SEA_OFS_FLEETS +
           (size_t)id * UW2_SEA_FLEET_SIZE;
}

static const uint8_t *nbdata_provision(const uint8_t *slot, unsigned ship)
{
    if (slot == NULL || ship >= 10u) {
        return NULL;
    }
    return slot + UW2_SEA_OFS_SUPPLY +
           (size_t)ship * UW2_SEA_SUPPLY_SIZE;
}

static const uint8_t *nbdata_instance(const uint8_t *slot, unsigned id)
{
    if (slot == NULL ||
        id * UW2_SEA_INSTANCE_SIZE + UW2_SEA_INSTANCE_SIZE >
            UW2_SEA_OFS_MODEL - UW2_SEA_OFS_INSTANCE) {
        return NULL;
    }
    return slot + UW2_SEA_OFS_INSTANCE +
           (size_t)id * UW2_SEA_INSTANCE_SIZE;
}

static const uint8_t *nbdata_model(const uint8_t *slot, unsigned type)
{
    if (slot == NULL || type >= 25u) {
        return NULL;
    }
    return slot + UW2_SEA_OFS_MODEL + (size_t)type * UW2_SEA_MODEL_SIZE;
}

static const uint8_t *nbdata_ship_const(const uint8_t *fleet,
                                        unsigned ship)
{
    if (fleet == NULL || ship >= 10u) {
        return NULL;
    }
    return fleet + UW2_SEA_FLEET_SHIPS +
           (size_t)ship * UW2_SEA_SHIP_SLOT;
}

static int nbdata_active(const uint8_t *ship)
{
    return ship != NULL &&
           (ship[UW2_SEA_SHIP_STATUS] & UW2_SEA_SHIP_ON_MASK) ==
               UW2_SEA_SHIP_ON;
}

static int nbdata_combatant(const uint8_t *ship)
{
    return nbdata_active(ship) &&
           nbdata_rd16(ship + UW2_SEA_SHIP_CREW) > 0u &&
           ship[UW2_SEA_SHIP_DURABILITY] > 0u;
}

/* Captain's battle fields; for the player's flagship three values are
 * pulled from the first mate and master navigator (0x115B3/0x11619/0x1166E). */
static void nbdata_person(uw2_nb_ship *s, const uw2_duel_fighter *p,
                          const uw2_duel_fighter *o1,
                          const uw2_duel_fighter *o2, int pooled)
{
    s->captain_id = p->sailor_id;
    s->base_strength = p->swordplay;
    s->strength = p->swordplay;
    s->leadership = p->leadership;
    s->combat_level = p->battle_level;
    s->captain_level = p->battle_level;
    s->challenge_stat = p->luck;
    s->gunnery = ((p->skills & 0x04u) != 0u) ? 1 : 0;
    s->skill = p->seamanship;
    s->level = p->navigation_level;
    if (pooled) {
        const uw2_duel_fighter *officers[2];
        unsigned i;

        officers[0] = o1;
        officers[1] = o2;
        for (i = 0u; i < 2u; i++) {
            const uw2_duel_fighter *o = officers[i];

            if (o == NULL) {
                continue;
            }
            if (o->swordplay > s->strength) {
                s->strength = o->swordplay;
            }
            if (o->leadership > s->leadership) {
                s->leadership = o->leadership;
            }
            if (o->battle_level > s->combat_level) {
                s->combat_level = o->battle_level;
            }
            if ((o->skills & 0x04u) != 0u) {
                s->gunnery = 1;
            }
        }
    }
}

/* Fill the ship's battle fields from the raw slot record. `prov` — the
 * supply of this player ship (NULL for NPC). Returns 0 if the instance/model
 * cannot be read. */
static int nbdata_fill_ship(uw2_nb_ship *s, const uint8_t *slot,
                            const uint8_t *ship, unsigned fleet_id,
                            unsigned ship_slot, unsigned side, int flagship,
                            const uw2_duel_fighter *captain,
                            const uw2_duel_fighter *o1,
                            const uw2_duel_fighter *o2, int pooled,
                            const uint8_t *prov, unsigned multiplier,
                            unsigned *ammo_roll, int *sail_only)
{
    const uint8_t *inst;
    const uint8_t *model;
    unsigned instance_id;
    unsigned type;
    int sail;
    int merchant;

    if (s == NULL || slot == NULL || ship == NULL || captain == NULL ||
        ammo_roll == NULL || sail_only == NULL) {
        return 0;
    }
    instance_id = (unsigned)ship[UW2_SEA_SHIP_INSTANCE];
    inst = nbdata_instance(slot, instance_id);
    if (inst == NULL) {
        return 0;
    }
    type = (unsigned)inst[UW2_SEA_INST_TYPE];
    model = nbdata_model(slot, type);
    if (model == NULL) {
        return 0;
    }

    memset(s, 0, sizeof *s);
    s->captain_id = captain->sailor_id;
    s->fleet_id = fleet_id;
    s->side = side;
    s->slot = ship_slot;
    s->instance_id = instance_id;
    s->battle_no = 0u;
    s->flagship = flagship ? 1 : 0;
    s->cell = 0;
    s->facing = 0;
    s->hull = (unsigned)ship[UW2_SEA_SHIP_DURABILITY];
    s->max_hull = (unsigned)ship[UW2_SEA_SHIP_MAX_DURABILITY];
    s->design_hull = (unsigned)model[UW2_SEA_MODEL_DURABILITY];
    s->crew = nbdata_rd16(ship + UW2_SEA_SHIP_CREW);
    s->crew_capacity = nbdata_rd16(inst + UW2_SEA_INST_BUNKS);
    if (s->crew_capacity == 0u) {
        s->crew_capacity = s->crew;
    }
    s->guns = (unsigned)ship[UW2_SEA_SHIP_GUNS];
    s->gun_type = (unsigned)ship[UW2_SEA_SHIP_STATUS] & 7u;
    s->drive = (unsigned)ship[UW2_SEA_SHIP_POWER];
    s->turning = (unsigned)ship[UW2_SEA_SHIP_TACK];
    s->model_tack = (unsigned)model[0x02];
    s->model_power = (unsigned)model[0x03];
    s->oared = 0;
    s->helm = 0u;
    s->ammo = 0u;
    s->signal_flags = 3u;
    s->orders = 0u;
    s->target = -1;
    s->withdrawn = 0;
    s->retreating = 0;
    s->prefer_guns = 0;

    sail = ((inst[UW2_SEA_INST_RIG] & 0x10u) != 0u) ? 1 : 0;
    s->oared = sail ? 0 : 1;
    *sail_only = sail;
    *ammo_roll = (unsigned)model[UW2_SEA_MODEL_MAXGUNS] / 5u;

    nbdata_person(s, captain, o1, o2, pooled);
    s->boarding_power = uw2_nb_boarding_power(s, multiplier);

    if (prov != NULL) {
        int combat = 100 - (int)prov[UW2_SEA_SUP_LOOK] -
                     (int)prov[UW2_SEA_SUP_NAV];
        unsigned shot = nbdata_rd16(prov + UW2_SEA_SUP_SHOT);

        if (combat < 0) {
            combat = 0;
        }
        if (combat > 100) {
            combat = 100;
        }
        s->fighting_percent = (unsigned)combat;
        s->ammo = (shot > 255u) ? 255u : shot;
        s->prefer_guns = (!flagship && sail && s->ammo > 0u) ? 1 : 0;
        s->retreating = 0;
    } else {
        merchant = ((fleet_id % 10u) >= 1u && (fleet_id % 10u) <= 4u);
        s->fighting_percent = sail ? 25u : 50u;
        s->retreating = (!flagship && merchant &&
                         fleet_id / 10u != 6u) ? 1 : 0;
    }
    return 1;
}

/* Initial orders 0x14463: flagship — 0x22 (Attack, Rush); the rest
 * Attack, Flee for merchants, Fire if shots and a sailing ship are present.
 * Random selection of Courage/Chase is not modeled yet: it does not affect
 * behavior (all ships have Attack anyway). Called after ammunition,
 * because NPCs' prefer_guns is set exactly then. */
static void nbdata_set_orders(uw2_nb_ship *s)
{
    if (s == NULL) {
        return;
    }
    if (s->flagship) {
        s->orders = 0x22u;
        return;
    }
    s->orders = 0x02u;
    if (s->retreating) {
        s->orders |= 0x08u;
    }
    if (s->prefer_guns) {
        s->orders |= 0x10u;
    }
}

/* Player officers: duty 3 — first mate, 5 — master navigator.
 * Both must be in the same fleet as the protagonist. */
static void nbdata_officers(const uint8_t *slot, unsigned hero,
                            unsigned hero_fleet, uw2_duel_fighter *deputy,
                            uw2_duel_fighter *navigator)
{
    unsigned id;
    int have_deputy = 0;
    int have_navigator = 0;

    memset(deputy, 0, sizeof *deputy);
    memset(navigator, 0, sizeof *navigator);
    if (slot == NULL) {
        return;
    }
    for (id = 0u; id < UW2_SAVE_SAILORS; id++) {
        const uint8_t *sp = nbdata_sailor(slot, id);
        unsigned duty;
        unsigned fleet;

        if (sp == NULL || id == hero) {
            continue;
        }
        duty = (unsigned)sp[UW2_SEA_SAILOR_DUTY];
        fleet = (unsigned)sp[UW2_SEA_SAILOR_FLEET];
        if (fleet != hero_fleet) {
            continue;
        }
        if (duty == 3u && !have_deputy) {
            if (uw2_bdata_read_sailor(slot, id, deputy)) {
                have_deputy = 1;
            }
        } else if (duty == 5u && !have_navigator) {
            if (uw2_bdata_read_sailor(slot, id, navigator)) {
                have_navigator = 1;
            }
        }
    }
}

static int nbdata_place(uw2_nbattle *b, int base_x, int base_y, int spread,
                        int exact, uint8_t *occupied, uint32_t *rng,
                        int *out_x, int *out_y)
{
    int x;
    int y;
    int possible = 0;
    int px;
    int py;
    int attempts = 0;

    for (y = base_y - spread; y < base_y + spread && !possible; y++) {
        for (x = base_x - spread; x < base_x + spread; x++) {
            int cell;

            if (x < 0 || x >= (int)UW2_NB_W ||
                y < 0 || y >= (int)UW2_NB_H) {
                continue;
            }
            cell = y * (int)UW2_NB_W + x;
            if (occupied[cell] ||
                (b->terrain[cell] & 0x80u) != 0u) {
                continue;
            }
            possible = 1;
            break;
        }
    }
    if (!possible) {
        return 0;
    }
    px = base_x;
    py = base_y;
    while (!exact ||
           px < 0 || px >= (int)UW2_NB_W ||
           py < 0 || py >= (int)UW2_NB_H ||
           occupied[py * (int)UW2_NB_W + px] ||
           (b->terrain[py * (int)UW2_NB_W + px] & 0x80u) != 0u) {
        int bound = spread * 2;

        px = base_x + (int)uw2_duel_random(rng, (unsigned)bound) - spread;
        py = base_y + (int)uw2_duel_random(rng, (unsigned)bound) - spread;
        exact = 1;
        attempts++;
        if (attempts > 10000) {
            return 0;
        }
    }
    *out_x = px;
    *out_y = py;
    return 1;
}

static int nbdata_place_sides(uw2_nbattle *b, unsigned player_count,
                              unsigned enemy_count, const uint8_t *player_fleet,
                              const uint8_t *enemy_fleet, int incoming,
                              uint32_t *rng)
{
    unsigned px;
    unsigned py;
    unsigned ph;
    unsigned ex;
    unsigned ey;
    unsigned eh;
    unsigned center_x;
    unsigned center_y;
    unsigned order[2];
    unsigned i;
    uint8_t occupied[UW2_NB_CELLS];

    if (b == NULL || player_fleet == NULL || enemy_fleet == NULL ||
        rng == NULL) {
        return 0;
    }
    px = nbdata_rd16(player_fleet + UW2_SEA_FLEET_X);
    py = nbdata_rd16(player_fleet + UW2_SEA_FLEET_Y);
    ph = (unsigned)player_fleet[UW2_SEA_FLEET_HEADING];
    ex = nbdata_rd16(enemy_fleet + UW2_SEA_FLEET_X);
    ey = nbdata_rd16(enemy_fleet + UW2_SEA_FLEET_Y);
    eh = (unsigned)enemy_fleet[UW2_SEA_FLEET_HEADING];
    center_x = incoming ? px : ex;
    center_y = incoming ? py : ey;
    if (incoming) {
        order[0] = 1u;
        order[1] = 0u;
    } else {
        order[0] = 0u;
        order[1] = 1u;
    }
    memset(occupied, 0, sizeof occupied);
    for (i = 0u; i < 2u; i++) {
        unsigned side = order[i];
        unsigned at_x = (side == 0u) ? px : ex;
        unsigned at_y = (side == 0u) ? py : ey;
        unsigned heading = (side == 0u) ? ph : eh;
        unsigned base = (side == 0u) ? 0u : player_count;
        unsigned count = (side == 0u) ? player_count : enemy_count;
        int dx = (int)at_x - (int)center_x + 2;
        int dy = (int)at_y - (int)center_y + 2;
        int anchor_x;
        int anchor_y;
        unsigned facing;
        unsigned j;

        if (count == 0u) {
            continue;
        }
        if (dx < 0) {
            dx = 0;
        }
        if (dx > 4) {
            dx = 4;
        }
        if (dy < 0) {
            dy = 0;
        }
        if (dy > 4) {
            dy = 4;
        }
        anchor_x = 10 + 8 * dx;
        anchor_y = 8 * (dy + 1);
        if (heading >= 8u) {
            heading = 0u;
        }
        facing = (heading * 5u) / 7u;
        for (j = 0u; j < count; j++) {
            int spread = (j == 0u) ? 8 : 4;
            int exact = (j == 0u) ? 1 : 0;
            int x;
            int y;
            unsigned index = base + j;

            if (!nbdata_place(b, anchor_x, anchor_y, spread, exact,
                              occupied, rng, &x, &y)) {
                return 0;
            }
            if (j == 0u) {
                anchor_x = x;
                anchor_y = y;
            }
            b->ships[index].cell = y * (int)UW2_NB_W + x;
            b->ships[index].facing = facing;
            occupied[(size_t)y * UW2_NB_W + (size_t)x] = 1u;
        }
    }
    return 1;
}

/* Place an auxiliary fleet (sides 2/3) with the same anchors as
 * the main sides: map center = defender, shift (2,2) toward the center. */
static int nbdata_place_extra(uw2_nbattle *b, unsigned base,
                              unsigned count, const uint8_t *fleet,
                              unsigned center_x, unsigned center_y,
                              uint8_t *occupied, uint32_t *rng)
{
    unsigned ax;
    unsigned ay;
    unsigned heading;
    int dx;
    int dy;
    int anchor_x;
    int anchor_y;
    unsigned facing;

    if (b == NULL || fleet == NULL || occupied == NULL || rng == NULL) {
        return 0;
    }
    if (count == 0u) {
        return 1;
    }
    ax = nbdata_rd16(fleet + UW2_SEA_FLEET_X);
    ay = nbdata_rd16(fleet + UW2_SEA_FLEET_Y);
    heading = (unsigned)fleet[UW2_SEA_FLEET_HEADING];
    dx = (int)ax - (int)center_x + 2;
    dy = (int)ay - (int)center_y + 2;
    if (dx < 0) {
        dx = 0;
    }
    if (dx > 4) {
        dx = 4;
    }
    if (dy < 0) {
        dy = 0;
    }
    if (dy > 4) {
        dy = 4;
    }
    anchor_x = 10 + 8 * dx;
    anchor_y = 8 * (dy + 1);
    if (heading >= 8u) {
        heading = 0u;
    }
    facing = (heading * 5u) / 7u;
    for (unsigned j = 0u; j < count; j++) {
        const int spread = (j == 0u) ? 8 : 4;
        const int exact = (j == 0u) ? 1 : 0;
        int x;
        int y;
        const unsigned index = base + j;

        if (index >= UW2_NB_MAX_SHIPS) {
            return 0;
        }
        if (!nbdata_place(b, anchor_x, anchor_y, spread, exact, occupied,
                          rng, &x, &y)) {
            return 0;
        }
        if (j == 0u) {
            anchor_x = x;
            anchor_y = y;
        }
        b->ships[index].cell = y * (int)UW2_NB_W + x;
        b->ships[index].facing = facing;
        occupied[(size_t)y * UW2_NB_W + (size_t)x] = 1u;
    }
    return 1;
}

typedef struct {
    unsigned fleet_id;
    unsigned side;
    unsigned base;
    unsigned count;
    unsigned roll[10];
    int      sail[10];
    unsigned hull_sum;
} nbdata_extra_fleet;

/* Build an auxiliary computer fleet (side 2 or 3): ships,
 * flagship by maximum durability, ammunition rolls are kept until
 * deployment (as for the main enemy). */
static int nbdata_build_extra(uw2_nbattle *b, const uint8_t *slot,
                              unsigned fleet_id, unsigned side,
                              unsigned base, nbdata_extra_fleet *out)
{
    const uint8_t *rec;
    unsigned admiral;
    unsigned slots[10];
    unsigned order[10];
    unsigned count = 0u;
    unsigned flagship_slot = 0u;
    unsigned first_slot = 0u;
    unsigned flagship_found = 0u;
    unsigned total;
    uw2_duel_fighter commodore;

    if (b == NULL || slot == NULL || out == NULL ||
        fleet_id >= UW2_SAVE_FLEETS) {
        return 0;
    }
    memset(out, 0, sizeof *out);
    rec = nbdata_fleet(slot, fleet_id);
    if (rec == NULL) {
        return 0;
    }
    admiral = (unsigned)rec[UW2_FLEET_OFS_ADMIRAL];
    if (admiral >= UW2_SAVE_SAILORS ||
        !uw2_bdata_read_sailor(slot, admiral, &commodore)) {
        return 0;
    }
    for (unsigned i = 0u; i < 10u; i++) {
        const uint8_t *ship = nbdata_ship_const(rec, i);

        if (!nbdata_combatant(ship)) {
            continue;
        }
        if (count == 0u) {
            first_slot = i;
        }
        slots[count++] = i;
        if (!flagship_found ||
            (unsigned)ship[UW2_SEA_SHIP_MAX_DURABILITY] >
                (unsigned)nbdata_ship_const(rec, flagship_slot)
                    [UW2_SEA_SHIP_MAX_DURABILITY]) {
            flagship_slot = i;
            flagship_found = 1u;
        }
    }
    if (count == 0u || base + count > UW2_NB_MAX_SHIPS) {
        return 0;
    }
    out->fleet_id = fleet_id;
    out->side = side;
    out->base = base;
    out->count = count;
    order[0] = flagship_slot;
    total = 1u;
    for (unsigned i = 0u; i < count; i++) {
        if (slots[i] != flagship_slot) {
            order[total++] = slots[i];
        }
    }
    for (unsigned i = 0u; i < count; i++) {
        const unsigned ship_slot = order[i];
        const uint8_t *ship = nbdata_ship_const(rec, ship_slot);
        const int flagship = (ship_slot == flagship_slot) ? 1 : 0;
        const unsigned multiplier = (ship_slot == first_slot) ? 3u : 2u;

        if (!nbdata_fill_ship(&b->ships[base + i], slot, ship, fleet_id,
                              ship_slot, side, flagship, &commodore, NULL,
                              NULL, 0, NULL, multiplier, &out->roll[i],
                              &out->sail[i])) {
            return 0;
        }
        b->ships[base + i].battle_no = i;
        out->hull_sum += b->ships[base + i].max_hull;
    }
    return 1;
}

int uw2_nbdata_build(uw2_nbattle *b, const uint8_t *slot, unsigned hero,
                     unsigned enemy_fleet, unsigned period, int incoming,
                     const uint8_t sample[36], uint32_t *rng)
{
    const uint8_t *hero_rec;
    const uint8_t *player_fleet_rec;
    const uint8_t *enemy_fleet_rec;
    unsigned hero_fleet;
    unsigned enemy_admiral;
    unsigned enemy_flags;
    unsigned player_slots[10];
    unsigned enemy_slots[10];
    unsigned player_order[10];
    unsigned enemy_order[10];
    unsigned player_count = 0u;
    unsigned enemy_count = 0u;
    unsigned player_flagship_slot = 0u;
    unsigned enemy_flagship_slot = 0u;
    unsigned first_enemy_slot = 0u;
    unsigned player_flagship_found = 0u;
    unsigned enemy_flagship_found = 0u;
    unsigned enemy_roll[10];
    int enemy_sail[10];
    unsigned enemy_hull_sum = 0u;
    nbdata_extra_fleet extras[2];
    unsigned extra_count = 0u;
    unsigned support_player = UW2_NBSUP_NO_FLEET;
    unsigned support_enemy = UW2_NBSUP_NO_FLEET;
    unsigned extra_base;
    unsigned center_x;
    unsigned center_y;
    uint8_t occupied[UW2_NB_CELLS];
    unsigned total;
    unsigned i;
    uw2_duel_fighter hero_fighter;
    uw2_duel_fighter enemy_fighter;
    uw2_duel_fighter deputy;
    uw2_duel_fighter navigator;
    int merchant;

    if (b == NULL || slot == NULL || sample == NULL || rng == NULL ||
        hero >= UW2_SAVE_SAILORS || enemy_fleet >= 70u) {
        return 0;
    }
    hero_rec = nbdata_sailor(slot, hero);
    if (hero_rec == NULL) {
        return 0;
    }
    hero_fleet = (unsigned)hero_rec[UW2_SEA_SAILOR_FLEET];
    if (hero_fleet >= 70u || enemy_fleet == hero_fleet) {
        return 0;
    }
    player_fleet_rec = nbdata_fleet(slot, hero_fleet);
    enemy_fleet_rec = nbdata_fleet(slot, enemy_fleet);
    if (player_fleet_rec == NULL || enemy_fleet_rec == NULL) {
        return 0;
    }
    enemy_flags = (unsigned)enemy_fleet_rec[UW2_SEA_FLEET_FLAGS];
    enemy_admiral = (unsigned)enemy_fleet_rec[UW2_FLEET_OFS_ADMIRAL];
    if ((enemy_flags & (UW2_FLEET_ACTIVE | UW2_FLEET_DOCKED)) !=
            UW2_FLEET_ACTIVE ||
        enemy_admiral >= UW2_SAVE_SAILORS) {
        return 0;
    }
    if (!uw2_bdata_read_sailor(slot, hero, &hero_fighter) ||
        !uw2_bdata_read_sailor(slot, enemy_admiral, &enemy_fighter)) {
        return 0;
    }
    nbdata_officers(slot, hero, hero_fleet, &deputy, &navigator);

    /* Player: the protagonist's ship is determined by the captain in supplies. */
    for (i = 0u; i < 10u; i++) {
        const uint8_t *ship = nbdata_ship_const(player_fleet_rec, i);
        const uint8_t *prov = nbdata_provision(slot, i);

        if (!nbdata_combatant(ship) || prov == NULL) {
            continue;
        }
        player_slots[player_count++] = i;
        if ((unsigned)prov[UW2_SEA_SUP_CAPTAIN] == hero &&
            !player_flagship_found) {
            player_flagship_slot = i;
            player_flagship_found = 1u;
        }
    }
    if (player_count == 0u || !player_flagship_found) {
        return 0;
    }

    /* Enemy: flagship — the active ship with the highest maximum
     * durability; on a tie, the earlier slot wins. */
    for (i = 0u; i < 10u; i++) {
        const uint8_t *ship = nbdata_ship_const(enemy_fleet_rec, i);

        if (!nbdata_combatant(ship)) {
            continue;
        }
        if (enemy_count == 0u) {
            first_enemy_slot = i;
        }
        enemy_slots[enemy_count++] = i;
        if (!enemy_flagship_found ||
            (unsigned)ship[UW2_SEA_SHIP_MAX_DURABILITY] >
                (unsigned)nbdata_ship_const(enemy_fleet_rec,
                                            enemy_flagship_slot)
                    [UW2_SEA_SHIP_MAX_DURABILITY]) {
            enemy_flagship_slot = i;
            enemy_flagship_found = 1u;
        }
    }
    if (enemy_count == 0u) {
        return 0;
    }

    uw2_nb_init(b, rng, period, incoming);
    (void)uw2_nb_generate_map(b->terrain, sample, rng);
    (void)uw2_nb_roll_wind(b);

    /* Player: flagship first, then the rest in slot order. */
    player_order[0] = player_flagship_slot;
    total = 1u;
    for (i = 0u; i < player_count; i++) {
        if (player_slots[i] != player_flagship_slot) {
            player_order[total++] = player_slots[i];
        }
    }
    for (i = 0u; i < player_count; i++) {
        unsigned ship_slot = player_order[i];
        const uint8_t *ship = nbdata_ship_const(player_fleet_rec, ship_slot);
        const uint8_t *prov = nbdata_provision(slot, ship_slot);
        unsigned captain_id;
        uw2_duel_fighter captain;
        int flagship = (ship_slot == player_flagship_slot) ? 1 : 0;
        unsigned roll_dummy = 0u;
        int sail_dummy = 0;
        int ok;

        if (flagship) {
            captain = hero_fighter;
        } else {
            if (prov == NULL) {
                return 0;
            }
            captain_id = (unsigned)prov[UW2_SEA_SUP_CAPTAIN];
            if (captain_id >= UW2_SAVE_SAILORS ||
                !uw2_bdata_read_sailor(slot, captain_id, &captain)) {
                return 0;
            }
        }
        ok = nbdata_fill_ship(&b->ships[i], slot, ship, hero_fleet,
                              ship_slot, 0u, flagship, &captain,
                              flagship ? &deputy : NULL,
                              flagship ? &navigator : NULL, flagship,
                              prov, 3u, &roll_dummy, &sail_dummy);
        if (!ok) {
            return 0;
        }
        b->ships[i].battle_no = i;
    }
    total = player_count;

    /* Enemy: flagship first, then the rest in slot order. */
    enemy_order[0] = enemy_flagship_slot;
    total = 1u;
    for (i = 0u; i < enemy_count; i++) {
        unsigned ship_slot = enemy_slots[i];

        if (ship_slot != enemy_flagship_slot) {
            enemy_order[total++] = ship_slot;
        }
    }
    for (i = 0u; i < enemy_count; i++) {
        unsigned ship_slot = enemy_order[i];
        const uint8_t *ship = nbdata_ship_const(enemy_fleet_rec, ship_slot);
        int flagship = (ship_slot == enemy_flagship_slot) ? 1 : 0;
        unsigned multiplier = (ship_slot == first_enemy_slot) ? 3u : 2u;
        int ok;

        ok = nbdata_fill_ship(&b->ships[player_count + i], slot, ship,
                              enemy_fleet, ship_slot, 1u, flagship,
                              &enemy_fighter, NULL, NULL, 0, NULL,
                              multiplier, &enemy_roll[i], &enemy_sail[i]);
        if (!ok) {
            return 0;
        }
        b->ships[player_count + i].battle_no = i;
        enemy_hull_sum += b->ships[player_count + i].max_hull;
    }
    /* Auxiliary fleets (sides 2/3): `0x163E8`/`0x162CA`. */
    (void)uw2_nbsupport_choose(slot, hero, hero_fleet, enemy_fleet, incoming,
                               &support_player, &support_enemy);
    extra_base = player_count + enemy_count;
    if (support_player != UW2_NBSUP_NO_FLEET) {
        if (nbdata_build_extra(b, slot, support_player, 2u, extra_base,
                               &extras[extra_count])) {
            extra_base += extras[extra_count].count;
            extra_count++;
        } else {
            support_player = UW2_NBSUP_NO_FLEET;
        }
    }
    if (support_enemy != UW2_NBSUP_NO_FLEET) {
        if (nbdata_build_extra(b, slot, support_enemy, 3u, extra_base,
                               &extras[extra_count])) {
            extra_base += extras[extra_count].count;
            extra_count++;
        } else {
            support_enemy = UW2_NBSUP_NO_FLEET;
        }
    }
    total = extra_base;
    b->ship_count = total;
    for (unsigned k = 0u; k < extra_count; k++) {
        if (extras[k].side == 3u) {
            enemy_hull_sum += extras[k].hull_sum;
        }
    }
    b->enemy_hull_sum = enemy_hull_sum;
    b->enemy_admiral_level = enemy_fighter.battle_level;
    b->side_ids[0] = hero_fleet;
    b->side_ids[1] = enemy_fleet;
    b->side_ids[2] = UW2_NBSUP_NO_FLEET;
    b->side_ids[3] = UW2_NBSUP_NO_FLEET;
    for (unsigned k = 0u; k < extra_count; k++) {
        if (extras[k].side == 2u) {
            b->side_ids[2] = extras[k].fleet_id;
        } else if (extras[k].side == 3u) {
            b->side_ids[3] = extras[k].fleet_id;
        }
    }
    b->script_only = 0;

    if (!nbdata_place_sides(b, player_count, enemy_count, player_fleet_rec,
                            enemy_fleet_rec, incoming, rng)) {
        return 0;
    }
    if (extra_count > 0u) {
        memset(occupied, 0, sizeof occupied);
        for (i = 0u; i < player_count + enemy_count; i++) {
            occupied[(size_t)b->ships[i].cell] = 1u;
        }
        center_x = nbdata_rd16((incoming ? player_fleet_rec
                                         : enemy_fleet_rec) + UW2_SEA_FLEET_X);
        center_y = nbdata_rd16((incoming ? player_fleet_rec
                                         : enemy_fleet_rec) + UW2_SEA_FLEET_Y);
        for (unsigned k = 0u; k < extra_count; k++) {
            const uint8_t *fl = nbdata_fleet(slot, extras[k].fleet_id);

            if (!nbdata_place_extra(b, extras[k].base, extras[k].count, fl,
                                    center_x, center_y, occupied, rng)) {
                return 0;
            }
        }
    }

    /* NPC ammunition — after deployment, as in 0x14677..0x146E3. */
    merchant = ((enemy_fleet % 10u) >= 1u && (enemy_fleet % 10u) <= 4u);
    for (i = 0u; i < enemy_count; i++) {
        uw2_nb_ship *s = &b->ships[player_count + i];
        unsigned ammo = uw2_duel_random(rng, enemy_roll[i]);

        if (!merchant && enemy_sail[i]) {
            ammo += enemy_roll[i];
        }
        s->ammo = ammo;
        s->prefer_guns = (!s->flagship && enemy_sail[i] && ammo > 0u) ? 1 : 0;
    }
    for (unsigned k = 0u; k < extra_count; k++) {
        const int merchant_extra =
            ((extras[k].fleet_id % 10u) >= 1u &&
             (extras[k].fleet_id % 10u) <= 4u);

        for (i = 0u; i < extras[k].count; i++) {
            uw2_nb_ship *s = &b->ships[extras[k].base + i];
            unsigned ammo = uw2_duel_random(rng, extras[k].roll[i]);

            if (!merchant_extra && extras[k].sail[i]) {
                ammo += extras[k].roll[i];
            }
            s->ammo = ammo;
            s->prefer_guns = (!s->flagship && extras[k].sail[i] &&
                              ammo > 0u) ? 1 : 0;
        }
    }
    for (i = 0u; i < b->ship_count; i++) {
        nbdata_set_orders(&b->ships[i]);
    }

    uw2_nb_build_order(b);
    if (b->order_count == 0u) {
        return 0;
    }
    return 1;
}

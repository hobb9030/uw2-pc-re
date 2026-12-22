/* uw2_duel.c — the captain duel core.
 *
 * Ported from `daikoukai2-starter-godot001/src/duel.gd` with a cross-check against
 * `game-details/dueling.md`. All 16-bit masks and signed/unsigned comparisons
 * are preserved: `swing` is truncated before the shift, the product before the division, negation
 * is compared as unsigned 16-bit. */
#include "uw2_duel.h"

#include <string.h>

static unsigned duel_min(unsigned a, unsigned b)
{
    return (a < b) ? a : b;
}

static void duel_add_capped(unsigned *stat, unsigned roll)
{
    unsigned v;

    if (stat == NULL) {
        return;
    }
    v = *stat + roll;
    if (v > 100u) {
        v = 100u;
    }
    *stat = v;
}

unsigned uw2_duel_random(uint32_t *rng, unsigned bound)
{
    uint32_t seed;

    if (rng == NULL || bound == 0u) {
        return 0u;
    }
    seed = *rng * 0x41C64E6Du + 0x3039u;
    *rng = seed;
    return (unsigned)(((seed >> 16) & 0x7FFFu) % bound);
}

void uw2_duel_init(uw2_duel_state *d, const uw2_duel_fighter *player,
                   const uw2_duel_fighter *opponent, uint32_t *rng,
                   int opponent_first, unsigned opening_balance)
{
    if (d == NULL) {
        return;
    }
    memset(d, 0, sizeof *d);
    if (player != NULL) {
        d->fighter[0] = *player;
    } else {
        d->fighter[0].sailor_id = 0xFFFFFFFFu;
        d->fighter[0].weapon_id = 0xFFu;
        d->fighter[0].armor_id = 0xFFu;
    }
    if (opponent != NULL) {
        d->fighter[1] = *opponent;
    } else {
        d->fighter[1].sailor_id = 0xFFFFFFFFu;
        d->fighter[1].weapon_id = 0xFFu;
        d->fighter[1].armor_id = 0xFFu;
    }
    d->previous[0] = 1u;
    d->previous[1] = 1u;
    d->turn = 0u;
    d->balance = (opening_balance > UW2_DUEL_MAX_BALANCE)
                     ? UW2_DUEL_MAX_BALANCE : opening_balance;
    d->first_side = opponent_first ? 1u : 0u;
    d->rng = rng;
}

int uw2_duel_finished(const uw2_duel_state *d)
{
    if (d == NULL) {
        return 1;
    }
    return (d->turn >= UW2_DUEL_LIMIT ||
            d->balance == 0u ||
            d->balance == UW2_DUEL_MAX_BALANCE) ? 1 : 0;
}

unsigned uw2_duel_attacking_side(const uw2_duel_state *d)
{
    if (d == NULL) {
        return 0u;
    }
    return (d->first_side + d->turn) % 2u;
}

unsigned uw2_duel_cpu_move(const uw2_duel_state *d, unsigned side)
{
    static const unsigned attack_low[4] = { 3u, 6u, 2u, 2u };
    static const unsigned attack_high[4] = { 6u, 7u, 7u, 3u };
    const uw2_duel_fighter *f;
    unsigned low;
    unsigned high;
    unsigned roll;

    if (d == NULL || side >= UW2_DUEL_FIGHTERS) {
        return 1u;
    }
    f = &d->fighter[side];
    if (side == uw2_duel_attacking_side(d)) {
        unsigned kind = f->weapon_kind;

        if (kind > 3u) {
            kind = 0u;
        }
        low = attack_low[kind];
        high = attack_high[kind];
    } else if (f->armor >= 60u) {
        low = 6u;
        high = 7u;
    } else if (f->armor >= 20u) {
        low = 2u;
        high = 7u;
    } else {
        low = 2u;
        high = 3u;
    }
    roll = uw2_duel_random(d->rng, 10u);
    if (roll < low) {
        return 0u;
    }
    if (roll > high) {
        return 2u;
    }
    return 1u;
}

int uw2_duel_play(uw2_duel_state *d, unsigned attack, unsigned defense)
{
    const uw2_duel_fighter *att;
    const uw2_duel_fighter *def;
    unsigned side;
    unsigned power;
    unsigned base;
    unsigned weight;
    unsigned swing;
    unsigned reduction;
    int product_raw;
    int product;
    unsigned damage;
    unsigned block_raw;
    unsigned block;
    int next_balance;

    if (d == NULL || uw2_duel_finished(d)) {
        return 0;
    }
    if (attack > 2u || defense > 2u) {
        return 0;
    }
    side = uw2_duel_attacking_side(d);
    att = &d->fighter[side];
    def = &d->fighter[1u - side];
    power = att->weapon;
    base = (att->battle_level * att->swordplay) / 50u +
           (att->swordplay >> 1);
    weight = attack * 25u + ((power > 0u) ? 50u : 0u);
    if (att->weapon_kind == attack + 1u) {
        weight += power;
    }
    /* Original: (power+base)*(4-prev), then &0xffff, then >>2. */
    swing = (((power + base) * (4u - d->previous[side])) & 0xFFFFu) >> 2;
    swing = (((swing * weight) & 0xFFFFu) / 100u);
    reduction = def->armor + duel_min(def->battle_level, 20u) +
                (2u - defense) * 5u;
    product_raw = ((int)100 - (int)reduction) * (int)swing;
    {
        const unsigned raw16 = (unsigned)product_raw & 0xFFFFu;

        product = (raw16 >= 0x8000u) ? (int)raw16 - 0x10000 : (int)raw16;
    }
    damage = (unsigned)((product / 100) & 0xFFFF);
    if (damage > 50u) {
        damage = 50u;
    }
    damage += uw2_duel_random(d->rng, att->battle_level >> 1);
    block_raw = (unsigned)(((int)(defense * 2u + 5u) *
                            (int)(4u - d->previous[1u - side]) * 2 -
                            (int)(def->armor >> 1)) & 0xFFFF);
    block = block_raw;
    if (block >= uw2_duel_random(d->rng, 100u)) {
        damage = 0u;
    }
    next_balance = (int)d->balance +
                   ((side == 0u) ? (int)damage : -(int)damage);
    if (next_balance < 0) {
        next_balance = 0;
    } else if (next_balance > (int)UW2_DUEL_MAX_BALANCE) {
        next_balance = (int)UW2_DUEL_MAX_BALANCE;
    }
    d->balance = (unsigned)next_balance;
    d->previous[side] = attack;
    d->previous[1u - side] = defense;
    d->turn++;
    return 1;
}

unsigned uw2_duel_experience_threshold(unsigned level)
{
    const unsigned basis = duel_min(level, 18u);

    return 30u * basis * basis;
}

unsigned uw2_duel_add_experience(uw2_duel_fighter *fighter, unsigned award,
                                 uint32_t *rng)
{
    unsigned old_level;
    unsigned level;
    unsigned experience;
    unsigned promotions;

    if (fighter == NULL) {
        return 0u;
    }
    old_level = fighter->battle_level;
    level = old_level;
    experience = (fighter->battle_experience + award) & 0xFFFFu;
    for (;;) {
        const unsigned threshold = uw2_duel_experience_threshold(level);

        /* signed_word(experience): a 16-bit signed word. */
        if ((int16_t)experience < (int)threshold) {
            break;
        }
        if (level >= 100u) {
            experience = 0u;
            break;
        }
        experience = (experience - threshold) & 0xFFFFu;
        level++;
    }
    promotions = level - old_level;
    fighter->battle_level = level;
    fighter->battle_experience = experience;
    if (promotions > 0u) {
        duel_add_capped(&fighter->leadership, uw2_duel_random(rng, 3u));
        duel_add_capped(&fighter->seamanship, uw2_duel_random(rng, 3u));
        duel_add_capped(&fighter->knowledge, uw2_duel_random(rng, 3u));
        duel_add_capped(&fighter->intuition, uw2_duel_random(rng, 3u));
    }
    return promotions;
}

unsigned uw2_duel_award_naval_experience(uw2_duel_fighter *player,
                                         unsigned enemy_level,
                                         unsigned enemy_swordplay, int won,
                                         uint32_t *rng)
{
    unsigned award;
    unsigned promotions;

    if (player == NULL) {
        return 0u;
    }
    award = enemy_level * (won ? 10u : 3u);
    promotions = uw2_duel_add_experience(player, award, rng);
    if (promotions > 0u || enemy_swordplay >= player->swordplay) {
        duel_add_capped(&player->swordplay, uw2_duel_random(rng, 3u));
        duel_add_capped(&player->courage, uw2_duel_random(rng, 3u));
    }
    return award;
}

int uw2_duel_player_can_challenge(unsigned player_crew, unsigned player_luck,
                                  unsigned enemy_crew, uint32_t *rng)
{
    const unsigned roll = uw2_duel_random(rng, player_luck);

    return (player_crew + roll >= enemy_crew) ? 1 : 0;
}

int uw2_duel_enemy_can_challenge(unsigned enemy_swordplay,
                                 unsigned enemy_luck,
                                 unsigned player_swordplay,
                                 unsigned player_crew, uint32_t *rng)
{
    if (enemy_swordplay + uw2_duel_random(rng, 15u) < player_swordplay) {
        return 0;
    }
    return (enemy_luck >= uw2_duel_random(rng, player_crew)) ? 1 : 0;
}

void uw2_duel_generate_npc_equipment(uw2_duel_fighter *f)
{
    unsigned bl;
    unsigned nl;

    if (f == NULL) {
        return;
    }
    bl = duel_min(f->battle_level, 24u);
    nl = f->navigation_level;
    f->armor = (nl >= 16u) ? 40u : ((nl >= 8u) ? 30u : 20u);
    f->weapon_id = 0xFFu;
    f->armor_id = 0xFFu;
    if (bl < 8u) {
        f->weapon = 15u;
        f->weapon_kind = 2u;       /* Saber, curved */
    } else if (bl < 16u) {
        f->weapon = 20u;
        f->weapon_kind = 2u;       /* Scimitar, curved */
    } else if (bl < 24u) {
        f->weapon = 25u;
        f->weapon_kind = 0u;       /* Basterd Sword, straight */
    } else {
        switch (nl % 3u) {
        case 0u:
            f->weapon = 25u;
            f->weapon_kind = 1u;   /* Flamberge, fencing */
            break;
        case 1u:
            f->weapon = 25u;
            f->weapon_kind = 3u;   /* Claymore, heavy */
            break;
        default:
            f->weapon = 30u;
            f->weapon_kind = 3u;   /* Blue Crescent, heavy */
            break;
        }
    }
}

/* uw2_nbflow.c — turn dispatcher of the naval battle (see uw2_nbflow.h). */
#include "uw2_nbflow.h"

#include <string.h>

#include "uw2_bdata.h"
#include "uw2_duel.h"
#include "uw2_save.h"

static const uw2_nb_ship *nbflow_flagship(const uw2_nbattle *b)
{
    if (b == NULL) {
        return NULL;
    }
    for (unsigned i = 0u; i < b->ship_count; i++) {
        if (b->ships[i].side == 0u && b->ships[i].flagship) {
            return &b->ships[i];
        }
    }
    return NULL;
}

static int nbflow_is_player_actor(const uw2_nbflow *f)
{
    unsigned actor;

    if (f == NULL || f->b == NULL || f->b->order_count == 0u ||
        f->b->index >= f->b->order_count) {
        return 0;
    }
    actor = f->b->order[f->b->index];
    return actor == f->player_flagship;
}

int uw2_nbflow_start(uw2_nbflow *f, uw2_nbattle *b, uint8_t *slot,
                     unsigned hero, uint32_t *rng)
{
    const uw2_nb_ship *flagship;

    if (f == NULL || b == NULL || slot == NULL || rng == NULL) {
        return 0;
    }
    memset(f, 0, sizeof *f);
    flagship = nbflow_flagship(b);
    if (flagship == NULL || b->order_count == 0u) {
        return 0;
    }
    f->b = b;
    f->slot = slot;
    f->rng = rng;
    f->hero = hero;
    f->player_side = flagship->side;
    f->player_fleet = flagship->fleet_id;
    for (unsigned i = 0u; i < b->ship_count; i++) {
        if (&b->ships[i] == flagship) {
            f->player_flagship = i;
            break;
        }
    }
    uw2_nsettle_init(&f->settle);
    f->last_ai.actor = UW2_NS_NO_FLEET;
    f->last_ai.target = UW2_NAI_TARGET_NONE;
    f->last_ai.attack = UW2_NAI_ATTACK_NONE;
    f->started = 1;
    return 1;
}

int uw2_nbflow_over(const uw2_nbflow *f)
{
    return f == NULL || f->b == NULL ||
           f->b->outcome != UW2_NB_OUT_NONE;
}

int uw2_nbflow_player_turn(const uw2_nbflow *f)
{
    return f != NULL && f->started && !f->duel_pending && !uw2_nbflow_over(f) &&
           nbflow_is_player_actor(f);
}

unsigned uw2_nbflow_actor(const uw2_nbflow *f)
{
    if (f == NULL || f->b == NULL || f->b->order_count == 0u ||
        f->b->index >= f->b->order_count) {
        return UW2_NS_NO_FLEET;
    }
    return f->b->order[f->b->index];
}

/* Refresh the cache of the player ship's battle fields after a battle promotion.
 * For the flagship, three values are pulled from the first mate (duty 3) and the chief
 * navigator (duty 5) of its fleet — as in `0x115B3/0x11619/0x1166E` in the adapter
 * (`uw2_nbdata.c`). */
static void nbflow_refresh_ship(uw2_nbflow *f, unsigned actor)
{
    uw2_nb_ship *ship;
    uw2_duel_fighter fighter;
    unsigned strength;
    unsigned leadership;
    unsigned combat_level;
    unsigned gunnery;

    if (f == NULL || f->b == NULL || f->slot == NULL ||
        actor >= f->b->ship_count) {
        return;
    }
    ship = &f->b->ships[actor];
    if ((ship->side & 1u) != (f->player_side & 1u) ||
        ship->fleet_id != f->player_fleet ||
        ship->captain_id >= UW2_SAVE_SAILORS) {
        return;
    }
    if (!uw2_bdata_read_sailor(f->slot, ship->captain_id, &fighter)) {
        return;
    }
    ship->base_strength = fighter.swordplay;
    ship->captain_level = fighter.battle_level;
    ship->challenge_stat = fighter.luck;
    ship->skill = fighter.seamanship;
    ship->level = fighter.navigation_level;
    ship->gunnery = ((fighter.skills & 0x04u) != 0u) ? 1u : 0u;
    strength = fighter.swordplay;
    leadership = fighter.leadership;
    combat_level = fighter.battle_level;
    if (ship->flagship) {
        int have_deputy = 0;
        int have_navigator = 0;

        for (unsigned id = 0u; id < UW2_SAVE_SAILORS &&
                                !(have_deputy && have_navigator); id++) {
            const uint8_t *sp;
            unsigned duty;
            uw2_duel_fighter officer;

            if (id == f->hero) {
                continue;
            }
            sp = f->slot + UW2_SAVE_OFS_SAILORS +
                 (size_t)id * UW2_SAVE_SAILOR_SIZE;
            if ((unsigned)sp[UW2_SAVE_SAILOR_FLEET] != f->player_fleet) {
                continue;
            }
            duty = (unsigned)sp[UW2_SAVE_SAILOR_DUTY];
            if ((duty == 3u && !have_deputy) ||
                (duty == 5u && !have_navigator)) {
                if (!uw2_bdata_read_sailor(f->slot, id, &officer)) {
                    continue;
                }
                if (officer.swordplay > strength) {
                    strength = officer.swordplay;
                }
                if (officer.leadership > leadership) {
                    leadership = officer.leadership;
                }
                if (officer.battle_level > combat_level) {
                    combat_level = officer.battle_level;
                }
                if ((officer.skills & 0x04u) != 0u) {
                    gunnery = 1u;
                }
                if (duty == 3u) {
                    have_deputy = 1;
                } else {
                    have_navigator = 1;
                }
            }
        }
    }
    ship->strength = strength;
    ship->leadership = leadership;
    ship->combat_level = combat_level;
    ship->gunnery = gunnery;
}

static void nbflow_award_player_attack(uw2_nbflow *f, unsigned actor,
                                       unsigned target)
{
    uw2_nb_ship *a;
    const uw2_nb_ship *t;
    int finished;

    if (f == NULL || f->b == NULL || f->slot == NULL ||
        actor >= f->b->ship_count || target >= f->b->ship_count) {
        return;
    }
    a = &f->b->ships[actor];
    t = &f->b->ships[target];
    if (a->fleet_id != f->player_fleet ||
        (a->side & 1u) != (f->player_side & 1u) ||
        a->captain_id >= 120u) {
        return;
    }
    finished = (t->crew == 0u || t->hull == 0u) ? 1 : 0;
    (void)uw2_nsettle_award_attack(f->slot, a->captain_id, t->max_hull,
                                   finished, f->rng);
    nbflow_refresh_ship(f, actor);
}

static int nbflow_ai_actor(uw2_nbflow *f, int allow_player)
{
    unsigned actor;
    uw2_nai_result result;

    if (f == NULL || f->b == NULL || f->duel_pending || uw2_nbflow_over(f)) {
        return 0;
    }
    actor = uw2_nbflow_actor(f);
    if (actor >= f->b->ship_count) {
        return 0;
    }
    if (actor == f->player_flagship && !allow_player) {
        return 0;
    }
    memset(&result, 0, sizeof result);
    result.actor = actor;
    result.target = UW2_NAI_TARGET_NONE;
    (void)uw2_nai_play(f->b, &result);
    f->last_ai = result;
    if (result.attack == UW2_NAI_ATTACK_FIRE ||
        result.attack == UW2_NAI_ATTACK_BOARD) {
        if (result.target < f->b->ship_count) {
            nbflow_award_player_attack(f, actor, result.target);
        }
    }
    if (result.attack == UW2_NAI_ATTACK_DUEL) {
        /* The enemy flagship challenged the player (0x13D0E → 0x18006): the actor's turn
         * does not end until the duel is played (`uw2_nbflow_duel_finish`). */
        f->duel_pending = 1;
        f->duel_by_player = 0;
        f->duel_opponent = actor;
    }
    if (!f->duel_pending && !uw2_nbflow_over(f)) {
        (void)uw2_nb_end_turn(f->b);
    }
    return 1;
}

unsigned uw2_nbflow_ai_until_player(uw2_nbflow *f)
{
    unsigned turns = 0u;

    if (f == NULL || !f->started) {
        return 0u;
    }
    while (!uw2_nbflow_over(f) && !uw2_nbflow_player_turn(f)) {
        if (!nbflow_ai_actor(f, 0)) {
            break;
        }
        turns++;
        if (turns > 1000u) {
            break;
        }
    }
    return turns;
}

int uw2_nbflow_ai_step(uw2_nbflow *f)
{
    return nbflow_ai_actor(f, 0);
}

static void nbflow_route_dfs(uw2_nbattle *b, uw2_nb_path *path, int dest,
                             unsigned turns, uw2_nb_path *best,
                             unsigned *best_turns, int *found)
{
    const uw2_nb_move_state *st = &path->step[path->count - 1u];

    if (st->cell == dest) {
        if (!*found || turns < *best_turns) {
            *best = *path;
            *best_turns = turns;
            *found = 1;
        }
        return;
    }
    if (path->count >= UW2_NB_PATH_MAX + 1u) {
        return;
    }
    {
        uw2_nb_move_state options[3];
        const unsigned n = uw2_nb_step_options(b, st, options);

        for (unsigned i = 0u; i < n; i++) {
            const unsigned next_turns =
                turns + ((options[i].facing != st->facing) ? 1u : 0u);

            path->step[path->count] = options[i];
            path->count++;
            nbflow_route_dfs(b, path, dest, next_turns, best, best_turns,
                             found);
            path->count--;
        }
    }
}

int uw2_nbflow_player_route(uw2_nbflow *f, int destination,
                            uw2_nb_path *out)
{
    uw2_nb_path path;
    uw2_nb_path best;
    unsigned best_turns = 0u;
    int found = 0;

    if (f == NULL || f->b == NULL || f->slot == NULL ||
        !uw2_nbflow_player_turn(f) || destination < 0 ||
        destination >= (int)UW2_NB_CELLS) {
        return 0;
    }
    if (out == NULL || f->b->ships[f->player_flagship].cell == destination) {
        return 0;
    }
    if (!uw2_nb_start_path(f->b, &path)) {
        return 0;
    }
    memset(&best, 0, sizeof best);
    nbflow_route_dfs(f->b, &path, destination, 0u, &best, &best_turns,
                     &found);
    if (!found || best.count < 2u) {
        return 0;
    }
    *out = best;
    return 1;
}

int uw2_nbflow_player_move(uw2_nbflow *f, int destination)
{
    uw2_nb_path best;

    if (!uw2_nbflow_player_route(f, destination, &best)) {
        return 0;
    }
    return uw2_nb_commit_path(f->b, &best);
}

int uw2_nbflow_player_apply_step(uw2_nbflow *f, const uw2_nb_path *path,
                                 unsigned index)
{
    unsigned actor;
    uw2_nb_ship *s;

    if (f == NULL || f->b == NULL || !uw2_nbflow_player_turn(f) ||
        path == NULL || path->count < 2u || index == 0u ||
        index >= path->count || f->b->order_count == 0u ||
        f->b->index >= f->b->order_count) {
        return 0;
    }
    actor = f->b->order[f->b->index];
    if (actor != f->player_flagship) {
        return 0;
    }
    s = &f->b->ships[actor];
    s->cell = path->step[index].cell;
    s->facing = path->step[index].facing;
    s->helm = path->step[index].helm;
    return 1;
}

int uw2_nbflow_player_pivot(uw2_nbflow *f, int direction)
{
    if (f == NULL || f->b == NULL || !uw2_nbflow_player_turn(f)) {
        return 0;
    }
    return uw2_nb_pivot(f->b, direction);
}

static void nbflow_mark_reachable(uw2_nbattle *b,
                                  const uw2_nb_move_state *state,
                                  uint8_t cells[UW2_NB_CELLS],
                                  unsigned depth)
{
    uw2_nb_move_state options[3];
    const unsigned n = uw2_nb_step_options(b, state, options);

    if (depth + 1u > UW2_NB_PATH_MAX) {
        return;
    }
    for (unsigned i = 0u; i < n; i++) {
        if (options[i].cell < 0 ||
            options[i].cell >= (int)UW2_NB_CELLS) {
            continue;
        }
        if (cells[options[i].cell] == 0u) {
            cells[options[i].cell] = 1u;
        }
        nbflow_mark_reachable(b, &options[i], cells, depth + 1u);
    }
}

unsigned uw2_nbflow_reachable(uw2_nbflow *f, uint8_t cells[UW2_NB_CELLS])
{
    uw2_nb_path path;
    unsigned count = 0u;

    if (f == NULL || f->b == NULL || cells == NULL ||
        !uw2_nbflow_player_turn(f) ||
        !uw2_nb_start_path(f->b, &path)) {
        return 0u;
    }
    memset(cells, 0, UW2_NB_CELLS);
    nbflow_mark_reachable(f->b, &path.step[0], cells, 0u);
    for (unsigned i = 0u; i < UW2_NB_CELLS; i++) {
        count += cells[i];
    }
    return count;
}

int uw2_nbflow_player_attack(uw2_nbflow *f, unsigned target)
{
    unsigned actor;

    if (f == NULL || f->b == NULL || f->slot == NULL ||
        !uw2_nbflow_player_turn(f) || target >= f->b->ship_count) {
        return 0;
    }
    actor = f->player_flagship;
    if (!uw2_nb_attack(f->b, target)) {
        return 0;
    }
    nbflow_award_player_attack(f, actor, target);
    return 1;
}

int uw2_nbflow_player_end_turn(uw2_nbflow *f)
{
    if (f == NULL || f->b == NULL || !uw2_nbflow_player_turn(f)) {
        return 0;
    }
    (void)uw2_nbflow_player_end_turn_only(f);
    if (!uw2_nbflow_over(f)) {
        (void)uw2_nbflow_ai_until_player(f);
    }
    return 1;
}

int uw2_nbflow_player_end_turn_only(uw2_nbflow *f)
{
    if (f == NULL || f->b == NULL || !uw2_nbflow_player_turn(f)) {
        return 0;
    }
    (void)uw2_nb_end_turn(f->b);
    return 1;
}

int uw2_nbflow_player_withdraw(uw2_nbflow *f)
{
    uw2_nb_ship *flagship;

    if (f == NULL || f->b == NULL || !uw2_nbflow_player_turn(f) ||
        f->player_flagship >= f->b->ship_count ||
        !uw2_nb_can_withdraw(f->b)) {
        return 0;
    }
    flagship = &f->b->ships[f->player_flagship];
    flagship->withdrawn = 1;
    flagship->orders |= 0x40u;
    (void)uw2_nbflow_player_end_turn(f);
    return 1;
}

void uw2_nbflow_toggle_signal(uw2_nbflow *f, unsigned bit)
{
    if (f == NULL || f->b == NULL || !uw2_nbflow_player_turn(f) ||
        (bit != 0x01u && bit != 0x04u && bit != 0x08u) ||
        f->player_flagship >= f->b->ship_count) {
        return;
    }
    f->b->ships[f->player_flagship].orders ^= bit;
}

void uw2_nbflow_broadcast_signal(uw2_nbflow *f)
{
    uint8_t low;
    uint8_t extra;

    if (f == NULL || f->b == NULL || !f->started ||
        f->player_flagship >= f->b->ship_count) {
        return;
    }
    low = (uint8_t)(f->b->ships[f->player_flagship].orders & 0x0Du);
    extra = (uint8_t)((f->b->ships[f->player_flagship].orders & 0x01u) << 1);
    for (unsigned i = 0u; i < f->b->ship_count; i++) {
        uw2_nb_ship *s = &f->b->ships[i];

        if (i == f->player_flagship ||
            (s->side & 1u) != (f->player_side & 1u) ||
            s->fleet_id != f->player_fleet ||
            !uw2_nb_ship_active(s)) {
            continue;
        }
        s->orders = (s->orders & 0xF0u) | low | extra;
    }
}

int uw2_nbflow_player_can_challenge(const uw2_nbflow *f, unsigned target)
{
    const uw2_nb_ship *a;
    const uw2_nb_ship *t;

    if (f == NULL || f->b == NULL || !f->started || f->duel_pending ||
        f->player_flagship >= f->b->ship_count ||
        target >= f->b->ship_count || target == f->player_flagship ||
        !uw2_nbflow_player_turn(f)) {
        return 0;
    }
    a = &f->b->ships[f->player_flagship];
    t = &f->b->ships[target];
    if (!t->flagship || (t->side != 1u && t->side != 3u) ||
        !uw2_nb_ship_active(t)) {
        return 0;
    }
    /* The duel offer occurs only during boarding — an adjacent hex. */
    return (uw2_nb_distance(a->cell, t->cell) == 1u) ? 1 : 0;
}

int uw2_nbflow_player_challenge(uw2_nbflow *f, unsigned target)
{
    if (!uw2_nbflow_player_can_challenge(f, target)) {
        return 0;
    }
    if (!uw2_nb_player_can_challenge(f->b, target)) {
        return 0;
    }
    f->duel_pending = 1;
    f->duel_by_player = 1;
    f->duel_opponent = target;
    return 1;
}

int uw2_nbflow_duel_pending(const uw2_nbflow *f)
{
    return f != NULL && f->duel_pending;
}

int uw2_nbflow_duel_by_player(const uw2_nbflow *f)
{
    return f != NULL && f->duel_pending && f->duel_by_player;
}

unsigned uw2_nbflow_duel_opponent(const uw2_nbflow *f)
{
    if (f == NULL || f->b == NULL || f->duel_opponent >= f->b->ship_count) {
        return UW2_NS_NO_FLEET;
    }
    return f->duel_opponent;
}

unsigned uw2_nbflow_duel_balance(const uw2_nbflow *f)
{
    if (f == NULL || f->b == NULL || f->duel_opponent >= f->b->ship_count) {
        return UW2_DUEL_EVEN;
    }
    return uw2_nb_duel_opening_balance(f->b, f->duel_opponent);
}

int uw2_nbflow_duel_opponent_first(const uw2_nbflow *f)
{
    return (f != NULL && f->duel_pending && !f->duel_by_player) ? 1 : 0;
}

int uw2_nbflow_duel_finish(uw2_nbflow *f, unsigned balance)
{
    uw2_duel_fighter hero_f;
    uw2_duel_fighter enemy_f;
    unsigned opponent;
    int by_player;
    int resolved;
    int won;

    if (f == NULL || f->b == NULL || !f->duel_pending || f->slot == NULL ||
        f->rng == NULL || f->duel_opponent >= f->b->ship_count) {
        return 0;
    }
    if (balance > UW2_DUEL_MAX_BALANCE) {
        balance = UW2_DUEL_MAX_BALANCE;
    }
    opponent = f->duel_opponent;
    by_player = f->duel_by_player;
    won = (balance == UW2_DUEL_MAX_BALANCE) ? 1 : 0;
    /* Reward 0x17ECF: 10× the enemy's Battle Level for a win, 3× for a loss or
     * timeout; Swordplay/Courage + random(3) at a new level or if the enemy's
     * Swordplay is not lower. */
    if (uw2_bdata_player(f->slot, f->hero, &hero_f) &&
        uw2_bdata_read_sailor(f->slot, f->b->ships[opponent].captain_id,
                              &enemy_f)) {
        (void)uw2_duel_award_naval_experience(&hero_f, enemy_f.battle_level,
                                              enemy_f.swordplay, won, f->rng);
        uw2_bdata_write_sailor_combat(f->slot, f->hero, &hero_f);
        nbflow_refresh_ship(f, f->player_flagship);
    }
    resolved = uw2_nb_duel_resolve(f->b, opponent, balance);
    f->duel_pending = 0;
    f->duel_by_player = 0;
    f->duel_opponent = 0u;
    /* The initiating enemy's turn ends here; the auxiliary flag's
     * crew is zeroed — the battle continues. The player's turn is ended by the UI after the duel. */
    if (!by_player && !uw2_nbflow_over(f)) {
        (void)uw2_nb_end_turn(f->b);
    }
    return resolved;
}

static int nbflow_own_escort(const uw2_nbflow *f, unsigned ship)
{
    const uw2_nb_ship *s;

    if (f == NULL || f->b == NULL || ship >= f->b->ship_count) {
        return 0;
    }
    s = &f->b->ships[ship];
    return !s->flagship &&
           (s->side & 1u) == (f->player_side & 1u) &&
           s->fleet_id == f->player_fleet &&
           uw2_nb_ship_active(s);
}

int uw2_nbflow_player_order_tactic(uw2_nbflow *f, unsigned ship, int attack)
{
    uw2_nb_ship *s;

    if (f == NULL || f->b == NULL || !uw2_nbflow_player_turn(f) ||
        !nbflow_own_escort(f, ship)) {
        return 0;
    }
    s = &f->b->ships[ship];
    if (attack) {
        s->orders = (s->orders & ~0x03u) | 0x03u;
    } else {
        s->orders &= (uint8_t)~0x03u;
    }
    return 1;
}

int uw2_nbflow_player_order_method(uw2_nbflow *f, unsigned ship, int fire)
{
    uw2_nb_ship *s;

    if (f == NULL || f->b == NULL || !uw2_nbflow_player_turn(f) ||
        !nbflow_own_escort(f, ship)) {
        return 0;
    }
    s = &f->b->ships[ship];
    if (fire) {
        s->orders |= 0x10u;
    } else {
        s->orders &= (uint8_t)~0x10u;
    }
    return 1;
}

int uw2_nbflow_player_order_target(uw2_nbflow *f, unsigned ship, int target)
{
    uw2_nb_ship *s;
    const uw2_nb_ship *t;

    if (f == NULL || f->b == NULL || !uw2_nbflow_player_turn(f) ||
        !nbflow_own_escort(f, ship)) {
        return 0;
    }
    s = &f->b->ships[ship];
    if (target < 0) {
        s->orders &= (uint8_t)~0x80u;
        s->target = -1;
        return 1;
    }
    if ((unsigned)target >= f->b->ship_count) {
        return 0;
    }
    t = &f->b->ships[(unsigned)target];
    if ((t->side & 1u) == (f->player_side & 1u) || !uw2_nb_ship_active(t)) {
        return 0;
    }
    s->orders |= 0x80u;
    s->target = target;
    return 1;
}

unsigned uw2_nbflow_auto_play(uw2_nbflow *f, unsigned max_actions)
{
    unsigned actions = 0u;

    if (f == NULL || !f->started) {
        return 0u;
    }
    while (!uw2_nbflow_over(f) && actions < max_actions) {
        if (!nbflow_ai_actor(f, 1)) {
            break;
        }
        actions++;
    }
    return actions;
}

int uw2_nbflow_settle(uw2_nbflow *f)
{
    if (f == NULL || !f->started || f->settled || !uw2_nbflow_over(f) ||
        f->b == NULL || f->slot == NULL || f->rng == NULL) {
        return 0;
    }
    if (!uw2_nsettle_apply(&f->settle, f->b, f->slot, f->hero, f->rng)) {
        return 0;
    }
    f->settled = 1;
    return 1;
}

int uw2_nbflow_finalize(uw2_nbflow *f)
{
    if (f == NULL || !f->settled || f->finalized || f->b == NULL ||
        f->slot == NULL || f->rng == NULL) {
        return 0;
    }
    if (!uw2_nsettle_finish(&f->settle, f->b, f->slot, f->hero, f->rng)) {
        return 0;
    }
    f->finalized = 1;
    return 1;
}

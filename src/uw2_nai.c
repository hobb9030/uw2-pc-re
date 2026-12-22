/* uw2_nai.c — computer ships of the naval battle (original MAIN.EXE).
 *
 * Key addresses (file): map analysis 0xDCEB, attack 0x131C8, exposure
 * 0x13131 and 0x130BD, item selection 0xF6D2 (table DS:0x90B2), route 0x1375F,
 * pivot 0x137F5, after-move attack 0x13E53/0x13EC8. Details and verification against
 * `naval-battle.md` — `notes/findings/naval-ai.md`.
 */
#include "uw2_nai.h"

#include <string.h>

/* DS:0x9CC8 — the same neighbors as in uw2_nbattle.c (even column). */
static const int nai_hex_dx[6] = { 0, 1, 1, 0, -1, -1 };
static const int nai_hex_dy[6] = { -1, -1, 0, 1, 0, -1 };

/* 12 points on the edges (`0xF00D`): order from the quick skeleton; the land test
 * in the original swaps x/y, for x=51 it reads unit records already. */
static const int nai_edge_x[12] = { 0, 51, 0, 51, 25, 26, 0, 0, 51, 51, 25, 26 };
static const int nai_edge_y[12] = { 0, 0, 47, 47, 0, 0, 23, 24, 23, 24, 47, 47 };

static unsigned nai_abs(int v)
{
    return (unsigned)((v < 0) ? -v : v);
}

static unsigned nai_dist_xy(int ax, int ay, int bx, int by)
{
    const unsigned dx = nai_abs(ax - bx);
    const int parity = (int)((unsigned)ax & 1u) - (int)((unsigned)bx & 1u);
    const unsigned dy = nai_abs(2 * (ay - by) + parity);
    const unsigned mx = (dx > dy) ? dx : dy;

    return (dx + mx) / 2u;
}

static int nai_own_flagship(const uw2_nbattle *b, unsigned side)
{
    for (unsigned i = 0u; i < b->ship_count; i++) {
        if (b->ships[i].side == side && b->ships[i].flagship) {
            return (int)i;
        }
    }
    return -1;
}

static int nai_enemy_flagship(const uw2_nbattle *b, unsigned actor_side)
{
    const unsigned enemy_main = (actor_side & 1u) ? 0u : 1u;

    for (unsigned i = 0u; i < b->ship_count; i++) {
        if (b->ships[i].side == enemy_main && b->ships[i].flagship) {
            return (int)i;
        }
    }
    return -1;
}

static int nai_first_active_enemy(const uw2_nbattle *b, unsigned actor_side)
{
    for (unsigned i = 0u; i < b->ship_count; i++) {
        const uw2_nb_ship *s = &b->ships[i];

        if ((s->side & 1u) != (actor_side & 1u) && uw2_nb_ship_active(s)) {
            return (int)i;
        }
    }
    return -1;
}

/* Orders 0..7 and 8..15 from table DS:0x90B2: 0/1 — least exposed, 2/3 —
 * close on target, 4/5 — near flagship, 6/7 — close on own flagship,
 * 8..15 — flee. Movement target: order 0x80 (if the target is alive), else the
 * main enemy's flagship; Fight Back (0x04) replaces it with one's own flagship. */
static int nai_movement_target_cell(const uw2_nbattle *b, unsigned actor)
{
    const uw2_nb_ship *a = &b->ships[actor];
    int target = -1;

    if ((a->orders & 0x80u) != 0u && a->target >= 0 &&
        (unsigned)a->target < b->ship_count) {
        const uw2_nb_ship *t = &b->ships[(unsigned)a->target];

        if (uw2_nb_ship_active(t) &&
            (t->side & 1u) != (a->side & 1u)) {
            target = a->target;
        }
    }
    if (target < 0) {
        target = nai_enemy_flagship(b, a->side);
    }
    if (target < 0) {
        target = nai_first_active_enemy(b, a->side);
    }
    if ((a->orders & 0x04u) != 0u) {
        const int own = nai_own_flagship(b, a->side);

        target = (own >= 0) ? own : -1;
    }
    return (target >= 0) ? b->ships[target].cell : -1;
}

/* 0x131C8: attack value from this hex/face. Checks only shots
 * (own ammo/guns/range/sector), but iterates over ALL ships of enemy
 * sides, even sunk/departed ones. Values and multipliers wrap to a
 * byte. An equal value replaces the stored face and clears the candidate bit. */
static void nai_score_cell(uw2_nai_plan *p, const uw2_nbattle *b,
                           unsigned actor, int cell, unsigned facing)
{
    const uw2_nb_ship *a = &b->ships[actor];
    const unsigned mult_fire = (a->orders & 0x10u) ? 2u : 1u;
    const unsigned mult_board = (a->orders & 0x10u) ? 1u : 2u;

    if ((a->orders & 0x03u) == 0u) {
        return;
    }
    for (unsigned i = 0u; i < b->ship_count; i++) {
        const uw2_nb_ship *t = &b->ships[i];
        const unsigned d = uw2_nb_distance(cell, t->cell);

        if ((t->side & 1u) == (a->side & 1u)) {
            continue;
        }
        if (uw2_nb_can_fire_raw(a, cell, t->cell, facing)) {
            const unsigned score =
                (uw2_nb_firepower(t->gun_type, d) * mult_fire) & 0xFFu;

            if (score >= p->attack[cell]) {
                p->attack[cell] = (uint8_t)score;
                p->facing[cell] = (int8_t)(int)facing;
                p->candidate[cell] = 0u;
            }
        }
        if (d == 1u) {
            const unsigned score =
                (t->boarding_power * mult_board) & 0xFFu;

            if (score >= p->attack[cell]) {
                p->attack[cell] = (uint8_t)score;
                p->facing[cell] = (int8_t)(int)facing;
                p->candidate[cell] = 0u;
            }
        }
    }
}

/* 0x13131/0x130BD: exposure map. Enemy fire is added for its
 * current face, even if it is sunk/departed; an adjacent hex adds its
 * boarding factor regardless of shots. The sum is a byte with overflow. */
static void nai_build_exposure(uw2_nai_plan *p, const uw2_nbattle *b,
                               unsigned actor)
{
    const unsigned actor_side = b->ships[actor].side;

    for (unsigned i = 0u; i < b->ship_count; i++) {
        const uw2_nb_ship *t = &b->ships[i];

        if ((t->side & 1u) == (actor_side & 1u)) {
            continue;
        }
        for (int cell = 0; cell < (int)UW2_NB_CELLS; cell++) {
            const unsigned d = uw2_nb_distance(t->cell, cell);
            unsigned add = 0u;

            if (d == 1u) {
                add = t->boarding_power & 0xFFu;
            }
            if (uw2_nb_can_fire_raw(t, t->cell, cell, t->facing)) {
                add += uw2_nb_firepower(t->gun_type, d);
            }
            p->exposure[cell] =
                (uint8_t)((p->exposure[cell] + add) & 0xFFu);
        }
    }
}

/* 0x13537/0x1340F: remove candidates straight ahead for living ships of one's own
 * and allied sides (including the moving ship itself) and the single free
 * neighbor when five are occupied. The face/candidate map is reset to 0x0F. */
static void nai_clear_cell(uw2_nai_plan *p, int cell)
{
    if (cell < 0 || cell >= (int)UW2_NB_CELLS) {
        return;
    }
    p->candidate[cell] = 0u;
    p->facing[cell] = -1;
}

static void nai_reserve_passages(uw2_nai_plan *p, const uw2_nbattle *b,
                                 unsigned actor)
{
    const uw2_nb_ship *a = &b->ships[actor];

    for (unsigned i = 0u; i < b->ship_count; i++) {
        const uw2_nb_ship *ally = &b->ships[i];
        unsigned blocked = 0u;
        int gap = -1;

        if ((ally->side & 1u) != (a->side & 1u) ||
            !uw2_nb_ship_active(ally)) {
            continue;
        }
        for (unsigned heading = 0u; heading < 6u; heading++) {
            const int at = uw2_nb_neighbor_cell(ally->cell, heading);

            if (at < 0) {
                continue;
            }
            if (at != a->cell &&
                (uw2_nb_occupied(b, at) || uw2_nb_cell_land(b, at))) {
                blocked++;
            } else {
                gap = at;
            }
            if (heading == ally->facing) {
                nai_clear_cell(p, at);
            }
        }
        if (blocked == 5u) {
            nai_clear_cell(p, gap);
        }
    }
}

/* 0xDCEB: depth-first search via left/straight/right moves. The current hex
 * becomes a candidate when there is at least one legal step from it
 * (after evaluating the step, as in the original). Step is limited by UW2_NB_PATH_MAX. */
static void nai_mark_candidates(uw2_nai_plan *p, uw2_nbattle *b,
                                unsigned actor, const uw2_nb_move_state *state,
                                unsigned depth)
{
    uw2_nb_move_state options[3];
    unsigned n;

    if (depth >= UW2_NB_PATH_MAX) {
        return;
    }
    n = uw2_nb_step_options(b, state, options);
    for (unsigned i = 0u; i < n; i++) {
        nai_score_cell(p, b, actor, options[i].cell, options[i].facing);
        p->candidate[state->cell] = 1u;
        nai_mark_candidates(p, b, actor, &options[i], depth + 1u);
    }
}

static unsigned nai_ceil10(unsigned value)
{
    return ((value + 9u) / 10u * 10u) & 0xFFu;
}

/* T = ceil10(floor(factor * best / 10)) & 0xFF (0xF3E3/0xF57A). */
static unsigned nai_threshold(unsigned factor, unsigned best)
{
    const unsigned scaled = (factor * best / 10u) & 0xFFu;

    return nai_ceil10(scaled);
}

static int nai_pick_least_exposed(const uw2_nai_plan *p)
{
    int best = -1;
    unsigned best_e = 0u;
    unsigned best_m = 0u;

    for (int cell = 0; cell < (int)UW2_NB_CELLS; cell++) {
        const unsigned m = uw2_nb_distance(p->start_cell, cell);
        const unsigned e = p->exposure[cell];

        if (!p->candidate[cell]) {
            continue;
        }
        if (best < 0 || e < best_e || (e == best_e && m > best_m)) {
            best = cell;
            best_e = e;
            best_m = m;
        }
    }
    return best;
}

static int nai_pick_close(const uw2_nai_plan *p, int target_cell)
{
    int best = -1;
    unsigned best_primary = 0u;
    unsigned best_m = 0u;

    if (target_cell < 0) {
        return -1;
    }
    for (int cell = 0; cell < (int)UW2_NB_CELLS; cell++) {
        const unsigned d = uw2_nb_distance(cell, target_cell);
        const unsigned primary = (d > p->gun_range) ? d : p->gun_range;
        const unsigned m = uw2_nb_distance(p->start_cell, cell);
        int take = 0;

        if (!p->candidate[cell]) {
            continue;
        }
        if (best < 0 || primary < best_primary) {
            take = 1;
        } else if (primary == best_primary) {
            const unsigned factor =
                12u - ((primary < 10u) ? primary : 10u);
            const unsigned t = nai_threshold(factor, p->attack[best]);
            const unsigned v = p->attack[cell];

            if (v > t || (v == t && m > best_m)) {
                take = 1;
            }
        }
        if (take) {
            best = cell;
            best_primary = primary;
            best_m = m;
        }
    }
    return best;
}

static int nai_pick_near_flagship(const uw2_nai_plan *p, int target_cell)
{
    int best = -1;
    unsigned best_d = 0u;
    unsigned best_m = 0u;

    if (target_cell < 0) {
        return -1;
    }
    for (int cell = 0; cell < (int)UW2_NB_CELLS; cell++) {
        const unsigned d = uw2_nb_distance(cell, target_cell);
        const unsigned m = uw2_nb_distance(p->start_cell, cell);
        const unsigned e = p->exposure[cell];
        int take = 0;

        if (!p->candidate[cell]) {
            continue;
        }
        if (best < 0 || d < best_d) {
            take = 1;
        } else if (d == best_d) {
            const unsigned factor = (d < 10u) ? d : 10u;
            const unsigned t =
                nai_threshold(factor, p->exposure[best]);

            if (e < t || (e == t && m > best_m)) {
                take = 1;
            }
        }
        if (take) {
            best = cell;
            best_d = d;
            best_m = m;
        }
    }
    return best;
}

static int nai_edge_land_bug(const uw2_nbattle *b, unsigned k)
{
    const int x = nai_edge_x[k];
    const int y = nai_edge_y[k];
    const int idx = x * (int)UW2_NB_W + y;

    /* The right edge already reads unit records — there is never "land" there. */
    if (x == (int)UW2_NB_W - 1) {
        return 0;
    }
    if (idx < 0 || idx >= (int)UW2_NB_CELLS) {
        return 0;
    }
    return ((b->terrain[idx] & 0x80u) != 0u) ? 1 : 0;
}

static int nai_pick_flee(const uw2_nai_plan *p, const uw2_nbattle *b)
{
    int best = -1;
    unsigned best_m = 0u;

    /* First the candidate on the edge farthest from the start (first on a tie). */
    for (int cell = 0; cell < (int)UW2_NB_CELLS; cell++) {
        const int x = cell % (int)UW2_NB_W;
        const int y = cell / (int)UW2_NB_W;
        const unsigned m = uw2_nb_distance(p->start_cell, cell);

        if (!p->candidate[cell]) {
            continue;
        }
        if (x != 0 && x != (int)UW2_NB_W - 1 &&
            y != 0 && y != (int)UW2_NB_H - 1) {
            continue;
        }
        if (best < 0 || m > best_m) {
            best = cell;
            best_m = m;
        }
    }
    if (best >= 0) {
        return best;
    }

    /* No edge candidate: nearest to any of the 12 points (0xF00D). */
    best = -1;
    best_m = 0u;
    for (int cell = 0; cell < (int)UW2_NB_CELLS; cell++) {
        if (!p->candidate[cell]) {
            continue;
        }
        for (unsigned k = 0u; k < 12u; k++) {
            const int mark = nai_edge_y[k] * (int)UW2_NB_W + nai_edge_x[k];
            const unsigned d = uw2_nb_distance(cell, mark);

            if (nai_edge_land_bug(b, k)) {
                continue;
            }
            if (best < 0 || d < best_m) {
                best = cell;
                best_m = d;
            }
        }
    }
    return best;
}

static int nai_choose_destination(const uw2_nai_plan *p,
                                  const uw2_nbattle *b, unsigned actor)
{
    const uw2_nb_ship *a = &b->ships[actor];
    const unsigned low = a->orders & 0x0Fu;

    if (a->retreating || low >= 8u) {
        return nai_pick_flee(p, b);
    }
    if (low <= 1u) {
        return nai_pick_least_exposed(p);
    }
    if (low <= 3u) {
        return nai_pick_close(p, p->target_cell);
    }
    if (low <= 5u) {
        return nai_pick_near_flagship(p, p->target_cell);
    }
    return nai_pick_close(p, p->target_cell);
}

/* Route 0x1375F: if the destination has an attack face recorded, one must
 * arrive facing it (the LAST found route wins); otherwise — the route
 * with the fewest turns, on a tie the first found. */
static void nai_route_dfs(uw2_nbattle *b, uw2_nb_path *path, int dest,
                          int required_facing, unsigned turns,
                          uw2_nb_path *best, unsigned *best_turns, int *found)
{
    const uw2_nb_move_state *st = &path->step[path->count - 1u];

    if (st->cell == dest) {
        if (required_facing < 0) {
            if (!*found || turns < *best_turns) {
                *best = *path;
                *best_turns = turns;
                *found = 1;
            }
        } else if ((int)st->facing == required_facing) {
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
            nai_route_dfs(b, path, dest, required_facing, next_turns,
                          best, best_turns, found);
            path->count--;
        }
    }
}

/* Pivot in place: toward the recorded attack face, else toward the target (0x137F5).
 * The cost in points is not spent; the pivot charge grows. */
static unsigned nai_pivot_facing(const uw2_nai_plan *p,
                                 const uw2_nbattle *b, unsigned actor,
                                 int target_cell)
{
    const uw2_nb_ship *a = &b->ships[actor];

    if (p->facing[a->cell] >= 0) {
        return (unsigned)p->facing[a->cell];
    }
    if (target_cell < 0) {
        return a->facing;
    }
    {
        const int x = a->cell % (int)UW2_NB_W;
        const int y = a->cell / (int)UW2_NB_W;
        const int tx = target_cell % (int)UW2_NB_W;
        const int ty = target_cell / (int)UW2_NB_W;
        unsigned best_distance = 0u;
        unsigned best_facing = a->facing;

        for (unsigned k = 0u; k < 3u; k++) {
            const unsigned facing = (a->facing + 5u + k) % 6u;
            int nx = x + nai_hex_dx[facing];
            int ny = y + nai_hex_dy[facing];
            unsigned d;

            if (nai_hex_dx[facing] != 0) {
                ny += x & 1;
            }
            d = nai_dist_xy(nx, ny, tx, ty);
            if (k == 0u || d < best_distance) {
                best_distance = d;
                best_facing = facing;
            }
        }
        return best_facing;
    }
}

/* 0xE7DA: what this ship can do against a specific target with the current
 * Method. Fire: shot first, then boarding; Rush — the other way around. */
static unsigned nai_action_against(const uw2_nb_ship *a,
                                   const uw2_nb_ship *t, int fire_mode)
{
    const int can_fire =
        uw2_nb_can_fire_raw(a, a->cell, t->cell, a->facing);
    const int can_board =
        (uw2_nb_distance(a->cell, t->cell) == 1u) ? 1 : 0;

    if (fire_mode) {
        if (can_fire) {
            return UW2_NAI_ATTACK_FIRE;
        }
        if (can_board) {
            return UW2_NAI_ATTACK_BOARD;
        }
    } else {
        if (can_board) {
            return UW2_NAI_ATTACK_BOARD;
        }
        if (can_fire) {
            return UW2_NAI_ATTACK_FIRE;
        }
    }
    return UW2_NAI_ATTACK_NONE;
}

/* 0xE853: target order — sides of the enemy's parity, in each the flagship
 * first, then the other ships in ships[] array order. */
static unsigned nai_attack_order(const uw2_nbattle *b, unsigned actor_side,
                                 unsigned out[UW2_NB_MAX_SHIPS])
{
    const unsigned first = (actor_side & 1u) ? 0u : 1u;
    unsigned n = 0u;

    for (unsigned k = 0u; k < 2u; k++) {
        const unsigned side = first + 2u * k;

        for (unsigned i = 0u; i < b->ship_count && n < UW2_NB_MAX_SHIPS; i++) {
            if (b->ships[i].side == side && b->ships[i].flagship) {
                out[n++] = i;
                break;
            }
        }
        for (unsigned i = 0u; i < b->ship_count && n < UW2_NB_MAX_SHIPS; i++) {
            if (b->ships[i].side == side && !b->ships[i].flagship) {
                out[n++] = i;
            }
        }
    }
    return n;
}

static int nai_flagship_broken(const uw2_nbattle *b, unsigned side)
{
    const int f = nai_own_flagship(b, side);
    const uw2_nb_ship *s;

    if (f < 0) {
        return 0;
    }
    s = &b->ships[f];
    if (s->withdrawn) {
        return 1;
    }
    if (s->crew <= (s->crew_capacity * 4u) / 10u) {
        return 1;
    }
    if (s->hull <= (s->max_hull * 4u) / 10u) {
        return 1;
    }
    return 0;
}

int uw2_nai_build(uw2_nbattle *b, uw2_nai_plan *out)
{
    uw2_nb_path path;
    unsigned actor;
    const uw2_nb_ship *a;

    if (out == NULL) {
        return 0;
    }
    memset(out, 0, sizeof *out);
    memset(out->facing, -1, sizeof out->facing);
    out->start_cell = -1;
    out->target_cell = -1;
    out->destination = -1;
    if (b == NULL || b->order_count == 0u ||
        b->index >= b->order_count) {
        return 0;
    }
    actor = b->order[b->index];
    if (actor >= b->ship_count || !uw2_nb_ship_active(&b->ships[actor])) {
        return 0;
    }
    a = &b->ships[actor];
    if (!uw2_nb_start_path(b, &path)) {
        return 0;
    }
    out->actor = actor;
    out->orders = a->orders;
    out->fire_mode = (a->orders & 0x10u) ? 1u : 0u;
    out->gun_range =
        (a->guns > 0u) ? uw2_nb_gun_range(a->gun_type) : 0u;
    out->start_cell = a->cell;
    out->target_cell = nai_movement_target_cell(b, actor);

    /* 0xDF4E–0xDFC4: the start is marked as a candidate, then exposure is
     * computed, then the start is evaluated for three faces (-1, 0, +1). */
    out->candidate[out->start_cell] = 1u;
    nai_build_exposure(out, b, actor);
    for (unsigned k = 0u; k < 3u; k++) {
        const unsigned facing = (a->facing + 5u + k) % 6u;

        nai_score_cell(out, b, actor, a->cell, facing);
    }
    nai_mark_candidates(out, b, actor, &path.step[0], 0u);
    nai_reserve_passages(out, b, actor);
    out->destination = nai_choose_destination(out, b, actor);
    return 1;
}

int uw2_nai_play(uw2_nbattle *b, uw2_nai_result *out)
{
    uw2_nai_result local;
    uw2_nai_plan plan;
    unsigned actor;
    uw2_nb_ship *a;
    int acted = 0;

    if (out == NULL) {
        out = &local;
    }
    memset(out, 0, sizeof *out);
    out->attack = UW2_NAI_ATTACK_NONE;
    out->target = UW2_NAI_TARGET_NONE;
    out->end_cell = -1;
    if (b == NULL || b->order_count == 0u ||
        b->index >= b->order_count) {
        return 0;
    }
    actor = b->order[b->index];
    if (actor >= b->ship_count || !uw2_nb_ship_active(&b->ships[actor])) {
        return 0;
    }
    a = &b->ships[actor];
    out->actor = actor;
    out->start_cell = a->cell;
    out->end_cell = a->cell;
    out->facing = a->facing;

    /* Morale (0xEF6A): one's own fleet's flagship left/lost 40% of crew or
     * durability — the ship switches to Flee until the end of the battle. */
    if (nai_flagship_broken(b, a->side)) {
        a->retreating = 1;
        a->orders |= 0x08u;
    }
    if ((a->retreating || (a->orders & 0x08u) != 0u) &&
        uw2_nb_can_withdraw(b)) {
        a->withdrawn = 1;
        a->orders |= 0x40u;
        out->withdrew = 1;
        out->end_cell = a->cell;
        out->facing = a->facing;
        return 1;
    }

    if (!uw2_nai_build(b, &plan)) {
        return 0;
    }
    out->orders = plan.orders;

    if (plan.destination == plan.start_cell) {
        const unsigned facing =
            nai_pivot_facing(&plan, b, actor, plan.target_cell);

        a->facing = facing;
        a->helm = uw2_nb_next_helm(a, a->helm);
        out->pivoted = 1;
        acted = 1;
    } else if (plan.destination >= 0) {
        uw2_nb_path path;
        uw2_nb_path best;
        unsigned best_turns = 0u;
        int found = 0;

        if (uw2_nb_start_path(b, &path)) {
            const int required = (plan.facing[plan.destination] >= 0)
                                     ? (int)plan.facing[plan.destination]
                                     : -1;

            memset(&best, 0, sizeof best);
            nai_route_dfs(b, &path, plan.destination, required, 0u,
                          &best, &best_turns, &found);
            if (found && uw2_nb_commit_path(b, &best)) {
                out->moved = 1;
                acted = 1;
            }
        }
    }
    out->end_cell = a->cell;
    out->facing = a->facing;

    /* After-move attack: only if one's own hex recorded an attack face and there is
     * Attack/Chase. First the player's target at 0x80, else the first living target
     * in 0xE853 order; the Fire/Rush method decides whether to shoot or board
     * (0xE7DA). */
    if ((a->orders & 0x03u) != 0u && plan.facing[a->cell] >= 0) {
        unsigned order[UW2_NB_MAX_SHIPS];
        const unsigned n = nai_attack_order(b, a->side, order);
        int target = -1;
        unsigned attack = UW2_NAI_ATTACK_NONE;

        if ((a->orders & 0x80u) != 0u && a->target >= 0 &&
            (unsigned)a->target < b->ship_count) {
            const uw2_nb_ship *t = &b->ships[(unsigned)a->target];

            if (uw2_nb_ship_active(t)) {
                attack = nai_action_against(a, t, (int)plan.fire_mode);
                if (attack != UW2_NAI_ATTACK_NONE) {
                    target = a->target;
                }
            }
        }
        for (unsigned i = 0u; i < n && target < 0; i++) {
            const uw2_nb_ship *t = &b->ships[order[i]];

            if (!uw2_nb_ship_active(t)) {
                continue;
            }
            attack = nai_action_against(a, t, (int)plan.fire_mode);
            if (attack != UW2_NAI_ATTACK_NONE) {
                target = (int)order[i];
            }
        }
        if (target >= 0) {
            uw2_nb_ship *t = &b->ships[(unsigned)target];
            const unsigned before_crew = t->crew;
            const unsigned before_hull = t->hull;

            out->target = (unsigned)target;
            if (attack == UW2_NAI_ATTACK_BOARD && a->flagship &&
                (a->side == 1u || a->side == 3u) && t->flagship &&
                t->side == 0u && uw2_nb_enemy_can_challenge(b, actor)) {
                out->attack = UW2_NAI_ATTACK_DUEL;
                acted = 1;
            } else if (uw2_nb_attack(b, (unsigned)target)) {
                out->attack = attack;
                out->crew_loss = before_crew - t->crew;
                out->hull_loss = before_hull - t->hull;
                acted = 1;
            }
        }
    }
    return acted;
}

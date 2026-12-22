/* uw2_nbattle.c — naval battle core (pure rules and turns). */
#include "uw2_nbattle.h"

#include <string.h>

#include "uw2_duel.h"

/* MAIN DS:0872/0882/08B2: range, gun power, damage masks. */
static const unsigned nb_ranges[UW2_NB_GUN_TYPES] = {
    0u, 3u, 2u, 2u, 5u, 5u, 2u, 5u
};
static const unsigned nb_gun_power[UW2_NB_GUN_TYPES] = {
    0u, 20u, 14u, 10u, 10u, 4u, 4u, 20u
};
static const unsigned nb_hit_mask[19] = {
    1u, 1u, 1u, 1u, 2u, 2u, 2u, 2u, 4u, 4u, 4u, 4u,
    3u, 3u, 5u, 5u, 6u, 6u, 7u
};
static const unsigned nb_heavy_mask[7] = {
    3u, 3u, 5u, 5u, 6u, 6u, 7u
};

/* DS:0x9CC8: neighbors of an even column clockwise from north. */
static const int nb_hex_dx[6] = { 0, 1, 1, 0, -1, -1 };
static const int nb_hex_dy[6] = { -1, -1, 0, 1, 0, -1 };

static unsigned nb_rand(uint32_t *rng, unsigned bound)
{
    return uw2_duel_random(rng, bound);
}

static int nb_abs(int v)
{
    return (v < 0) ? -v : v;
}

void uw2_nb_init(uw2_nbattle *b, uint32_t *rng, unsigned period,
                 int incoming)
{
    if (b == NULL) {
        return;
    }
    memset(b, 0, sizeof *b);
    b->rng = rng;
    b->period = period;
    b->turn_no = 1u;
    b->incoming = incoming ? 1 : 0;
    b->last_duelist = 0xFFFFFFFFu;
    b->duel_balance = UW2_DUEL_EVEN;
    for (unsigned i = 0u; i < UW2_NB_SIDES; i++) {
        b->side_ids[i] = 0xFFFFFFFFu;
    }
}

void uw2_nb_generate_map(uint8_t terrain[UW2_NB_CELLS],
                         const uint8_t sample[36], uint32_t *rng)
{
    int row;
    int col;
    int y;
    int x;

    if (terrain == NULL || sample == NULL) {
        return;
    }
    memset(terrain, 0, UW2_NB_CELLS);
    /* 8x8 rectangles from the 6x6 sample. */
    for (y = 0; y < (int)UW2_NB_H; y++) {
        for (x = 2; x < (int)UW2_NB_W - 2; x++) {
            const unsigned s = sample[(y / 8) * 6 + (x - 2) / 8];
            terrain[(size_t)y * UW2_NB_W + (size_t)x] =
                s ? 0x84u : 0x00u;
        }
    }
    /* Water expands 4 hexes around each sea block. */
    for (row = 0; row < 6; row++) {
        for (col = 0; col < 6; col++) {
            int y0;
            int y1;
            int x0;
            int x1;

            if (sample[row * 6 + col] != 0u) {
                continue;
            }
            y0 = row * 8 - 4;
            if (y0 < 0) {
                y0 = 0;
            }
            y1 = row * 8 + 12;
            if (y1 > (int)UW2_NB_H) {
                y1 = (int)UW2_NB_H;
            }
            x0 = col * 8 - 4;
            if (x0 < 0) {
                x0 = 0;
            }
            x0 += 2;
            x1 = col * 8 + 12;
            if (x1 > (int)UW2_NB_H) {
                x1 = (int)UW2_NB_H;
            }
            x1 += 2;
            for (y = y0; y < y1; y++) {
                for (x = x0; x < x1; x++) {
                    const int i = (y / 8) * 6 + (x / 8);
                    uint8_t cell = 1u;

                    if (i >= 0 && i < 36 && sample[i] != 0u) {
                        cell = (nb_rand(rng, 2u) == 0u)
                                   ? (uint8_t)0u : (uint8_t)1u;
                    }
                    terrain[(size_t)y * UW2_NB_W + (size_t)x] = cell;
                }
            }
        }
    }
    /* Edges copy columns 2 and 49 (0x1438C). */
    for (y = 0; y < (int)UW2_NB_H; y++) {
        const size_t r = (size_t)y * UW2_NB_W;

        terrain[r] = terrain[r + 2u];
        terrain[r + 1u] = terrain[r + 2u];
        terrain[r + UW2_NB_W - 1u] = terrain[r + UW2_NB_W - 3u];
        terrain[r + UW2_NB_W - 2u] = terrain[r + UW2_NB_W - 3u];
    }
    /* Coastal tiles (`0x13F74`): mask of non-land neighbors. */
    for (y = 0; y < (int)UW2_NB_H; y++) {
        for (x = 0; x < (int)UW2_NB_W; x++) {
            static const int mx[8] = { -1, 0, 1, -1, 1, -1, 0, 1 };
            static const int my[8] = { -1, -1, -1, 0, 0, 1, 1, 1 };
            static const unsigned mb[8] = {
                0x80u, 0x40u, 0x20u, 0x10u, 0x08u, 0x04u, 0x02u, 0x01u
            };
            const size_t at = (size_t)y * UW2_NB_W + (size_t)x;
            unsigned mask = 0u;
            unsigned tile = 0u;

            if ((terrain[at] & 0x80u) == 0u) {
                continue;
            }
            for (unsigned d = 0u; d < 8u; d++) {
                int nx = x + mx[d];
                int ny = y + my[d];

                if (nx < 0) {
                    nx = 0;
                } else if (nx >= (int)UW2_NB_W) {
                    nx = (int)UW2_NB_W - 1;
                }
                if (ny < 0) {
                    ny = 0;
                } else if (ny >= (int)UW2_NB_H) {
                    ny = (int)UW2_NB_H - 1;
                }
                if ((terrain[(size_t)ny * UW2_NB_W + (size_t)nx] &
                     0x80u) == 0u) {
                    mask |= mb[d];
                }
            }
            switch (mask) {
            case 1u: case 2u: case 3u: case 4u: case 6u: case 7u:
                tile = 0x0Bu;
                break;
            case 8u: case 9u: case 32u: case 40u: case 41u:
                tile = 0x09u;
                break;
            case 11u: case 15u: case 43u: case 47u:
                tile = 0x0Cu;
                break;
            case 16u: case 20u: case 128u: case 144u: case 148u:
                tile = 0x08u;
                break;
            case 22u: case 23u: case 150u: case 151u:
                tile = 0x0Au;
                break;
            case 64u: case 96u: case 192u: case 224u:
                tile = 0x06u;
                break;
            case 104u: case 105u: case 232u: case 233u:
                tile = 0x07u;
                break;
            case 208u: case 212u: case 240u: case 244u:
                tile = 0x05u;
                break;
            default:
                tile = 0x04u;
                break;
            }
            terrain[at] = (uint8_t)((terrain[at] & 0xE0u) | tile);
        }
    }
}

void uw2_nb_roll_wind(uw2_nbattle *b)
{
    if (b == NULL) {
        return;
    }
    b->wind_strength = 1u + nb_rand(b->rng, 8u);
    b->wind_dir = (nb_rand(b->rng, 8u) * 5u) / 7u;
}

int uw2_nb_neighbor_cell(int cell, unsigned facing)
{
    int x;
    int y;
    int dx;
    int dy;
    int nx;
    int ny;

    if (cell < 0 || cell >= (int)UW2_NB_CELLS || facing >= 6u) {
        return -1;
    }
    x = cell % (int)UW2_NB_W;
    y = cell / (int)UW2_NB_W;
    dx = nb_hex_dx[facing];
    dy = nb_hex_dy[facing];
    if (dx != 0) {
        dy += x & 1;
    }
    nx = x + dx;
    ny = y + dy;
    if (nx < 0 || nx >= (int)UW2_NB_W ||
        ny < 0 || ny >= (int)UW2_NB_H) {
        return -1;
    }
    return ny * (int)UW2_NB_W + nx;
}

unsigned uw2_nb_distance(int a, int b)
{
    int ax;
    int ay;
    int bx;
    int by;
    int dx;
    int dy;
    int mx;

    if (a < 0 || a >= (int)UW2_NB_CELLS ||
        b < 0 || b >= (int)UW2_NB_CELLS) {
        return 0u;
    }
    ax = a % (int)UW2_NB_W;
    ay = a / (int)UW2_NB_W;
    bx = b % (int)UW2_NB_W;
    by = b / (int)UW2_NB_W;
    dx = nb_abs(ax - bx);
    dy = nb_abs(2 * (ay - by) + (ax & 1) - (bx & 1));
    mx = (dx > dy) ? dx : dy;
    return (unsigned)((dx + mx) / 2);
}

unsigned uw2_nb_gun_range(unsigned gun_type)
{
    if (gun_type >= UW2_NB_GUN_TYPES) {
        return 0u;
    }
    return nb_ranges[gun_type];
}

/* DS:0x09EE/0x09FE: gun power × (12 − distance) for 2..5. */
unsigned uw2_nb_firepower(unsigned gun_type, unsigned distance)
{
    const unsigned range = uw2_nb_gun_range(gun_type);

    if (distance < 2u || distance > range) {
        return 0u;
    }
    return nb_gun_power[gun_type] * (12u - distance);
}

int uw2_nb_cell_land(const uw2_nbattle *b, int cell)
{
    if (b == NULL || cell < 0 || cell >= (int)UW2_NB_CELLS) {
        return 0;
    }
    return ((b->terrain[cell] & 0x80u) != 0u) ? 1 : 0;
}

int uw2_nb_ship_active(const uw2_nb_ship *s)
{
    if (s == NULL) {
        return 0;
    }
    return (s->crew > 0u && s->hull > 0u && !s->withdrawn) ? 1 : 0;
}

int uw2_nb_occupied(const uw2_nbattle *b, int cell)
{
    if (b == NULL) {
        return 0;
    }
    for (unsigned i = 0u; i < b->ship_count; i++) {
        const uw2_nb_ship *s = &b->ships[i];

        if (s->cell == cell && s->hull > 0u && !s->withdrawn) {
            return 1;
        }
    }
    return 0;
}

int uw2_nb_can_fire(const uw2_nb_ship *ship, int origin, int target,
                    unsigned facing)
{
    if (ship == NULL || facing >= 6u ||
        ship->crew == 0u || ship->hull == 0u) {
        return 0;
    }
    return uw2_nb_can_fire_raw(ship, origin, target, facing);
}

int uw2_nb_can_fire_raw(const uw2_nb_ship *ship, int origin, int target,
                        unsigned facing)
{
    unsigned tiles;
    unsigned gt;
    int ox;
    int oy;
    int tx;
    int ty;
    int dx;
    int dy;
    int adx;
    int ady;

    if (ship == NULL || facing >= 6u) {
        return 0;
    }
    gt = ship->gun_type;
    if (gt >= UW2_NB_GUN_TYPES) {
        return 0;
    }
    tiles = uw2_nb_distance(origin, target);
    if (tiles < 2u || tiles > nb_ranges[gt]) {
        return 0;
    }
    if (ship->ammo == 0u || ship->guns == 0u) {
        return 0;
    }
    ox = origin % (int)UW2_NB_W;
    oy = origin / (int)UW2_NB_W;
    tx = target % (int)UW2_NB_W;
    ty = target / (int)UW2_NB_W;
    dx = ox - tx;
    dy = 2 * (oy - ty) + (ox & 1) - (tx & 1);
    adx = nb_abs(dx);
    ady = nb_abs(dy);
    if ((facing % 3u) == 0u) {
        return (ady <= adx) ? 1 : 0;
    }
    if (ady < adx) {
        return 0;
    }
    if ((facing % 3u) == 1u) {
        return (dx * dy >= 0) ? 1 : 0;
    }
    return (dx * dy <= 0) ? 1 : 0;
}

unsigned uw2_nb_boarding_power(const uw2_nb_ship *ship, unsigned multiplier)
{
    unsigned m;

    if (ship == NULL) {
        return 0u;
    }
    m = (ship->base_strength / 2u) +
        (ship->base_strength * ship->captain_level) / 100u;
    return (m * multiplier) / 3u;
}

static unsigned nb_boarding_loss(const uw2_nb_ship *s, uint32_t *rng)
{
    unsigned men;
    unsigned x;
    unsigned prod;
    unsigned k;

    men = (s->crew + nb_rand(rng, 10u)) * s->fighting_percent / 100u;
    x = s->boarding_power * men / 100u;
    prod = (x * (50u + nb_rand(rng, s->strength >> 1))) & 0xFFFFu;
    k = prod / 100u;
    if (k < 1u) {
        k = 1u;
    } else if (k > 50u) {
        k = 50u;
    }
    return k;
}

int uw2_nb_fire(uw2_nbattle *b, unsigned attacker, unsigned target)
{
    uw2_nb_ship *a;
    uw2_nb_ship *t;
    unsigned tiles;
    unsigned gun_firing;
    unsigned combat_crew;
    unsigned range_factor;
    unsigned y;
    unsigned aim;
    unsigned scale;
    unsigned z;
    unsigned w;
    unsigned cap;
    unsigned damage;
    unsigned mask;
    unsigned loss;

    if (b == NULL || attacker >= b->ship_count ||
        target >= b->ship_count || attacker == target) {
        return 0;
    }
    a = &b->ships[attacker];
    t = &b->ships[target];
    if (!uw2_nb_can_fire(a, a->cell, t->cell, a->facing) ||
        t->crew == 0u || t->hull == 0u) {
        return 0;
    }
    tiles = uw2_nb_distance(a->cell, t->cell);
    gun_firing = a->guns / 2u;
    combat_crew = ((a->crew * a->fighting_percent) / 100u) / 2u;
    if (combat_crew < gun_firing) {
        gun_firing = combat_crew;
    }
    range_factor = 12u - tiles;
    y = (gun_firing * range_factor * nb_gun_power[a->gun_type]) / 10u;
    aim = (a->leadership / 2u) +
          (a->leadership * a->combat_level) / 100u;
    scale = a->gunnery ? 20u : 40u;
    z = (aim * ((y + scale - 1u) / scale)) / 100u;
    z &= 0xFFFFu;
    w = (z * (50u + nb_rand(b->rng, a->strength >> 1))) / 100u;
    cap = 50u + nb_rand(b->rng, a->captain_level >> 1);
    damage = (w < 1u) ? 1u : w;
    if (damage > cap) {
        damage = cap;
    }
    mask = 0u;
    if (damage >= 10u || nb_rand(b->rng, 5u) == 0u) {
        mask = nb_hit_mask[nb_rand(b->rng, 19u)];
    }
    if (damage >= 20u) {
        mask = nb_heavy_mask[nb_rand(b->rng, 7u)];
    }
    if (damage >= 40u) {
        mask = 7u;
    }

    /* 0x13ADB: durability/crew first, then Power and Tacking. */
    if (damage >= t->hull) {
        t->hull = 0u;
    } else {
        t->hull -= damage;
    }
    if (t->hull > t->max_hull) {
        t->hull = t->max_hull;
    }
    loss = (damage >> 1) + nb_rand(b->rng, 3u);
    t->crew = (loss >= t->crew) ? 0u : (t->crew - loss);
    if ((mask & 1u) != 0u) {
        unsigned floor = t->design_hull / 4u;
        unsigned next = (t->max_hull > 0u) ? (t->max_hull - 1u) : 0u;

        if (next < floor) {
            next = floor;
        }
        t->max_hull = next;
    }
    if ((mask & 2u) != 0u) {
        loss = (damage >> 1) + nb_rand(b->rng, 3u);
        t->drive = (loss >= t->drive) ? 0u : (t->drive - loss);
    }
    if ((mask & 4u) != 0u) {
        loss = (damage >> 1) + nb_rand(b->rng, 3u);
        t->turning = (loss >= t->turning) ? 0u : (t->turning - loss);
    }
    if (a->ammo > 0u) {
        a->ammo--;
    }
    return 1;
}

int uw2_nb_board(uw2_nbattle *b, unsigned attacker, unsigned target)
{
    uw2_nb_ship *a;
    uw2_nb_ship *t;
    unsigned loss;

    if (b == NULL || attacker >= b->ship_count ||
        target >= b->ship_count || attacker == target) {
        return 0;
    }
    a = &b->ships[attacker];
    t = &b->ships[target];
    if (uw2_nb_distance(a->cell, t->cell) != 1u ||
        a->crew == 0u || t->crew == 0u ||
        a->hull == 0u || t->hull == 0u) {
        return 0;
    }
    loss = nb_boarding_loss(a, b->rng);
    t->crew = (loss >= t->crew) ? 0u : (t->crew - loss);
    loss = nb_boarding_loss(t, b->rng);
    a->crew = (loss >= a->crew) ? 0u : (a->crew - loss);
    return 1;
}

int uw2_nb_attack(uw2_nbattle *b, unsigned target)
{
    unsigned actor;

    if (b == NULL || target >= b->ship_count ||
        b->order_count == 0u || b->index >= b->order_count) {
        return 0;
    }
    actor = b->order[b->index];
    if (actor == target) {
        return 0;
    }
    if (uw2_nb_distance(b->ships[actor].cell, b->ships[target].cell) == 1u) {
        return uw2_nb_board(b, actor, target);
    }
    return uw2_nb_fire(b, actor, target);
}

void uw2_nb_mp(const uw2_nb_ship *s, unsigned wind_strength, unsigned *out_mp)
{
    unsigned base;
    unsigned mp;

    if (out_mp == NULL) {
        return;
    }
    if (s == NULL) {
        *out_mp = 0u;
        return;
    }
    base = (20u + (s->drive * wind_strength * 8u) / 150u) *
           s->skill / 100u;
    mp = base + (base * s->level) / 15u;
    if (mp < 10u) {
        mp = 10u;
    } else if (mp > 25u) {
        mp = 25u;
    }
    *out_mp = mp;
}

unsigned uw2_nb_next_helm(const uw2_nb_ship *s, unsigned current_helm)
{
    unsigned gain;
    unsigned next;

    if (s == NULL) {
        return UW2_NB_MAX_HELM;
    }
    gain = (s->turning * s->skill) / 200u;
    next = current_helm + gain + (gain * s->level) / 15u;
    if (next > UW2_NB_MAX_HELM) {
        next = UW2_NB_MAX_HELM;
    }
    return next;
}

int uw2_nb_start_path(uw2_nbattle *b, uw2_nb_path *path)
{
    unsigned actor;
    const uw2_nb_ship *s;
    unsigned mp;

    if (b == NULL || path == NULL || b->order_count == 0u ||
        b->index >= b->order_count) {
        return 0;
    }
    actor = b->order[b->index];
    s = &b->ships[actor];
    uw2_nb_mp(s, b->wind_strength, &mp);
    memset(path, 0, sizeof *path);
    path->step[0].cell = s->cell;
    path->step[0].facing = s->facing;
    path->step[0].helm = s->helm;
    path->step[0].points = mp;
    path->count = 1u;
    return 1;
}

unsigned uw2_nb_step_options(uw2_nbattle *b, const uw2_nb_move_state *state,
                             uw2_nb_move_state out[3])
{
    unsigned actor;
    const uw2_nb_ship *s;
    unsigned helm;
    unsigned n = 0u;
    int turn;

    if (b == NULL || state == NULL || out == NULL ||
        b->order_count == 0u || b->index >= b->order_count ||
        state->facing >= 6u) {
        return 0u;
    }
    actor = b->order[b->index];
    s = &b->ships[actor];
    helm = uw2_nb_next_helm(s, state->helm);
    for (turn = -1; turn <= 1; turn++) {
        unsigned facing;
        int cell;
        unsigned diff;
        unsigned factor;
        int cost;
        int new_points;

        if (turn != 0 && helm < UW2_NB_TURN_THRESHOLD) {
            continue;
        }
        facing = (state->facing + (unsigned)(turn + 6)) % 6u;
        cell = uw2_nb_neighbor_cell(state->cell, facing);
        if (cell < 0) {
            continue;
        }
        if ((b->terrain[cell] & 0x80u) != 0u) {
            continue;
        }
        if (uw2_nb_occupied(b, cell)) {
            continue;
        }
        diff = (facing >= b->wind_dir) ? (facing - b->wind_dir)
                                       : (b->wind_dir - facing);
        if (diff > 6u - diff) {
            diff = 6u - diff;
        }
        factor = 1u + diff;
        if (turn == 0) {
            cost = 5 + (int)((s->drive * factor) / 100u);
        } else {
            cost = (factor >= 3u)
                       ? (10 - (int)((5u * s->turning) / 100u))
                       : 5;
        }
        new_points = (int)state->points - cost;
        if (new_points < 0) {
            continue;
        }
        out[n].cell = cell;
        out[n].facing = facing;
        out[n].helm = (turn == 0) ? helm : 0u;
        out[n].points = (unsigned)new_points;
        n++;
    }
    return n;
}

int uw2_nb_append_path(uw2_nbattle *b, uw2_nb_path *path, int cell)
{
    uw2_nb_move_state options[3];
    unsigned n;

    if (b == NULL || path == NULL || path->count == 0u ||
        path->count >= UW2_NB_PATH_MAX + 1u) {
        return 0;
    }
    n = uw2_nb_step_options(b, &path->step[path->count - 1u], options);
    for (unsigned i = 0u; i < n; i++) {
        if (options[i].cell == cell) {
            path->step[path->count] = options[i];
            path->count++;
            return 1;
        }
    }
    return 0;
}

int uw2_nb_commit_path(uw2_nbattle *b, uw2_nb_path *path)
{
    unsigned actor;
    const uw2_nb_move_state *end;

    if (b == NULL || path == NULL || path->count < 2u ||
        b->order_count == 0u || b->index >= b->order_count) {
        return 0;
    }
    actor = b->order[b->index];
    end = &path->step[path->count - 1u];
    b->ships[actor].cell = end->cell;
    b->ships[actor].facing = end->facing;
    b->ships[actor].helm = end->helm;
    return 1;
}

unsigned uw2_nb_pivots(const uw2_nbattle *b, int choices[2])
{
    unsigned actor;
    const uw2_nb_ship *s;
    unsigned n = 0u;

    if (b == NULL || choices == NULL || b->order_count == 0u ||
        b->index >= b->order_count) {
        return 0u;
    }
    actor = b->order[b->index];
    s = &b->ships[actor];
    for (int change = -1; change <= 1; change += 2) {
        const unsigned facing =
            (s->facing + (unsigned)(change + 6)) % 6u;

        if (uw2_nb_neighbor_cell(s->cell, facing) >= 0) {
            choices[n++] = change;
        }
    }
    return n;
}

int uw2_nb_pivot(uw2_nbattle *b, int direction)
{
    unsigned actor;
    uw2_nb_ship *s;
    unsigned facing;

    if (b == NULL || b->order_count == 0u ||
        b->index >= b->order_count ||
        (direction != -1 && direction != 1)) {
        return 0;
    }
    actor = b->order[b->index];
    s = &b->ships[actor];
    facing = (s->facing + (unsigned)(direction + 6)) % 6u;
    if (uw2_nb_neighbor_cell(s->cell, facing) < 0) {
        return 0;
    }
    s->facing = facing;
    s->helm = uw2_nb_next_helm(s, s->helm);
    return 1;
}

unsigned uw2_nb_targets(uw2_nbattle *b, unsigned out[UW2_NB_MAX_SHIPS])
{
    unsigned actor;
    const uw2_nb_ship *a;
    unsigned n = 0u;

    if (b == NULL || out == NULL || b->order_count == 0u ||
        b->index >= b->order_count) {
        return 0u;
    }
    actor = b->order[b->index];
    a = &b->ships[actor];
    for (unsigned i = 0u; i < b->ship_count && n < UW2_NB_MAX_SHIPS; i++) {
        const uw2_nb_ship *t = &b->ships[i];

        if (i == actor ||
            ((t->side & 1u) == (a->side & 1u)) ||
            t->crew == 0u || t->hull == 0u || t->withdrawn) {
            continue;
        }
        if (uw2_nb_distance(a->cell, t->cell) == 1u ||
            (a->guns > 0u &&
             uw2_nb_can_fire(a, a->cell, t->cell, a->facing))) {
            out[n++] = i;
        }
    }
    return n;
}

unsigned uw2_nb_active_escorts(uw2_nbattle *b,
                               unsigned out[UW2_NB_MAX_SHIPS])
{
    unsigned actor;
    const uw2_nb_ship *a;
    unsigned n = 0u;

    if (b == NULL || out == NULL || b->order_count == 0u ||
        b->index >= b->order_count) {
        return 0u;
    }
    actor = b->order[b->index];
    a = &b->ships[actor];
    for (unsigned i = 0u; i < b->ship_count && n < UW2_NB_MAX_SHIPS; i++) {
        const uw2_nb_ship *s = &b->ships[i];

        if (s->side == a->side && s->fleet_id == a->fleet_id &&
            !s->flagship && uw2_nb_ship_active(s)) {
            out[n++] = i;
        }
    }
    return n;
}

int uw2_nb_can_withdraw(const uw2_nbattle *b)
{
    unsigned actor;
    const uw2_nb_ship *s;

    if (b == NULL || b->order_count == 0u ||
        b->index >= b->order_count) {
        return 0;
    }
    actor = b->order[b->index];
    s = &b->ships[actor];
    {
        const int x = s->cell % (int)UW2_NB_W;
        const int y = s->cell / (int)UW2_NB_W;

        if (x != 0 && x != (int)UW2_NB_W - 1 &&
            y != 0 && y != (int)UW2_NB_H - 1) {
            return 0;
        }
    }
    return ((b->terrain[s->cell] & 0x80u) == 0u) ? 1 : 0;
}

void uw2_nb_build_order(uw2_nbattle *b)
{
    static const unsigned normal[4] = { 0u, 1u, 2u, 3u };
    static const unsigned incoming[4] = { 1u, 0u, 3u, 2u };
    const unsigned *side_order;
    unsigned lists[UW2_NB_SIDES][UW2_NB_MAX_SHIPS];
    unsigned counts[UW2_NB_SIDES];
    unsigned depth = 0u;
    unsigned n = 0u;

    if (b == NULL) {
        return;
    }
    side_order = b->incoming ? incoming : normal;
    memset(counts, 0, sizeof counts);
    memset(lists, 0, sizeof lists);
    for (unsigned side = 0u; side < UW2_NB_SIDES; side++) {
        int flagship = -1;

        for (unsigned i = 0u; i < b->ship_count; i++) {
            const uw2_nb_ship *s = &b->ships[i];

            if (s->side == side && s->flagship &&
                uw2_nb_ship_active(s)) {
                flagship = (int)i;
                break;
            }
        }
        if (flagship >= 0) {
            lists[side][counts[side]++] = (unsigned)flagship;
        }
        for (unsigned i = 0u; i < b->ship_count; i++) {
            const uw2_nb_ship *s = &b->ships[i];

            if (s->side != side || (int)i == flagship ||
                !uw2_nb_ship_active(s)) {
                continue;
            }
            if (counts[side] < UW2_NB_MAX_SHIPS) {
                lists[side][counts[side]++] = i;
            }
        }
        if (counts[side] > depth) {
            depth = counts[side];
        }
    }
    for (unsigned slot = 0u; slot < depth; slot++) {
        for (unsigned k = 0u; k < 4u; k++) {
            const unsigned side = side_order[k];

            if (slot < counts[side] && n < UW2_NB_MAX_ORDER) {
                b->order[n++] = lists[side][slot];
            }
        }
    }
    b->order_count = n;
    b->index = 0u;
}

void uw2_nb_check_flagships(uw2_nbattle *b)
{
    if (b == NULL || b->outcome != UW2_NB_OUT_NONE) {
        return;
    }
    for (unsigned i = 0u; i < b->ship_count; i++) {
        const uw2_nb_ship *s = &b->ships[i];

        if (s->side < 2u && s->flagship &&
            (s->crew == 0u || s->hull == 0u || s->withdrawn)) {
            if (s->side == 0u) {
                b->outcome = s->withdrawn ? UW2_NB_OUT_PLAYER_WITHDREW
                                          : UW2_NB_OUT_PLAYER_FLAGSHIP_LOST;
            } else {
                b->outcome = s->withdrawn ? UW2_NB_OUT_ENEMY_WITHDREW
                                          : UW2_NB_OUT_ENEMY_FLAGSHIP_LOST;
            }
            return;
        }
    }
    if (b->script_only) {
        b->outcome = UW2_NB_OUT_ENEMY_FLAGSHIP_LOST;
    }
}

int uw2_nb_advance(uw2_nbattle *b)
{
    if (b == NULL || b->outcome != UW2_NB_OUT_NONE ||
        b->order_count == 0u) {
        return 0;
    }
    for (unsigned offset = 1u; offset <= b->order_count; offset++) {
        const unsigned next = (b->index + offset) % b->order_count;

        if (next == 0u) {
            b->period++;
            if (b->period >= UW2_NB_NIGHTFALL) {
                b->outcome = UW2_NB_OUT_NIGHTFALL;
                return 0;
            }
            b->turn_no++;
        }
        if (uw2_nb_ship_active(&b->ships[b->order[next]])) {
            b->index = next;
            return 1;
        }
    }
    return 0;
}

int uw2_nb_end_turn(uw2_nbattle *b)
{
    if (b == NULL || b->outcome != UW2_NB_OUT_NONE) {
        return 0;
    }
    uw2_nb_check_flagships(b);
    if (b->outcome != UW2_NB_OUT_NONE) {
        return 0;
    }
    return uw2_nb_advance(b);
}

int uw2_nb_player_can_challenge(uw2_nbattle *b, unsigned target)
{
    unsigned actor;
    const uw2_nb_ship *a;
    const uw2_nb_ship *t;

    if (b == NULL || target >= b->ship_count ||
        b->order_count == 0u || b->index >= b->order_count) {
        return 0;
    }
    actor = b->order[b->index];
    a = &b->ships[actor];
    t = &b->ships[target];
    if (!a->flagship || a->side != 0u || !t->flagship ||
        (t->side != 1u && t->side != 3u)) {
        return 0;
    }
    return uw2_duel_player_can_challenge(a->crew, a->challenge_stat,
                                         t->crew, b->rng);
}

int uw2_nb_enemy_can_challenge(uw2_nbattle *b, unsigned attacker)
{
    const uw2_nb_ship *a;
    int player = -1;

    if (b == NULL || attacker >= b->ship_count) {
        return 0;
    }
    a = &b->ships[attacker];
    if (!a->flagship || (a->side != 1u && a->side != 3u)) {
        return 0;
    }
    for (unsigned i = 0u; i < b->ship_count; i++) {
        if (b->ships[i].side == 0u && b->ships[i].flagship) {
            player = (int)i;
            break;
        }
    }
    if (player < 0) {
        return 0;
    }
    return uw2_duel_enemy_can_challenge(a->strength, a->challenge_stat,
                                        b->ships[player].base_strength,
                                        b->ships[player].crew, b->rng);
}

unsigned uw2_nb_duel_opening_balance(const uw2_nbattle *b,
                                     unsigned opponent)
{
    if (b == NULL || opponent >= b->ship_count) {
        return UW2_DUEL_EVEN;
    }
    return (b->last_duelist == b->ships[opponent].captain_id)
               ? b->duel_balance : UW2_DUEL_EVEN;
}

int uw2_nb_duel_resolve(uw2_nbattle *b, unsigned opponent,
                        unsigned balance)
{
    unsigned actor;
    uw2_nb_ship *a;
    uw2_nb_ship *o;

    if (b == NULL || opponent >= b->ship_count ||
        b->order_count == 0u || b->index >= b->order_count) {
        return 0;
    }
    actor = b->order[b->index];
    a = &b->ships[actor];
    o = &b->ships[opponent];
    b->last_duelist = o->captain_id;
    b->duel_balance = balance;
    if (balance != 0u && balance != UW2_DUEL_MAX_BALANCE) {
        return 0;
    }
    if (a->side == 0u && o->side == 3u) {
        o->crew = 0u;
        return 1;
    }
    b->outcome = (balance == UW2_DUEL_MAX_BALANCE)
                     ? UW2_NB_OUT_DUEL_WON
                     : UW2_NB_OUT_DUEL_LOST;
    return 1;
}

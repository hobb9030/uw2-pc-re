/* uw2_fleet.c - NPC fleets: activity, speed, movement toward a target, detection.
 * First step [G]: without a global route graph and without strategic
 * orders; fleets move toward the already recorded target +0x04/+0x06. */
#include "uw2_fleet.h"

#include <string.h>

static const int fleet_dx[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
static const int fleet_dy[8] = { -1, -1, 0, 1, 1, 1, 0, -1 };

static unsigned fleet_rd16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static void fleet_wr16(uint8_t *p, unsigned value)
{
    p[0] = (uint8_t)(value & 0xFFu);
    p[1] = (uint8_t)((value >> 8) & 0xFFu);
}

static unsigned fleet_absdiff(unsigned a, unsigned b)
{
    return (a > b) ? (a - b) : (b - a);
}

static unsigned fleet_min(unsigned a, unsigned b)
{
    return (a < b) ? a : b;
}

static unsigned fleet_max(unsigned a, unsigned b)
{
    return (a > b) ? a : b;
}

static const uint8_t *fleet_sailor(const uint8_t *slot, unsigned id)
{
    if (slot == NULL || id >= 120u) {
        return NULL;
    }
    return slot + UW2_SEA_OFS_SAILOR + (size_t)id * UW2_SEA_SAILOR_SIZE;
}

static const uint8_t *fleet_model(const uint8_t *slot, unsigned type)
{
    if (slot == NULL || type >= 25u) {
        return NULL;
    }
    return slot + UW2_SEA_OFS_MODEL + (size_t)type * UW2_SEA_MODEL_SIZE;
}

static const uint8_t *fleet_instance(const uint8_t *slot, unsigned id)
{
    if (slot == NULL || id * UW2_SEA_INSTANCE_SIZE + UW2_SEA_INSTANCE_SIZE >
                            UW2_SEA_OFS_MODEL - UW2_SEA_OFS_INSTANCE) {
        return NULL;
    }
    return slot + UW2_SEA_OFS_INSTANCE +
           (size_t)id * UW2_SEA_INSTANCE_SIZE;
}

int uw2_fleet_active(const uint8_t *slot, unsigned id)
{
    const uint8_t *rec = uw2_fleet_record_const(slot, id);
    unsigned flags;
    unsigned admiral;

    if (rec == NULL) {
        return 0;
    }
    flags = (unsigned)rec[UW2_FLEET_OFS_FLAGS];
    admiral = (unsigned)rec[UW2_FLEET_OFS_ADMIRAL];
    return (flags & (UW2_FLEET_ACTIVE | UW2_FLEET_DOCKED)) ==
               UW2_FLEET_ACTIVE &&
           admiral != 0xFFu;
}

uint8_t *uw2_fleet_record(uint8_t *slot, unsigned id)
{
    if (slot == NULL || id >= UW2_FLEET_COUNT) {
        return NULL;
    }
    return slot + UW2_SEA_OFS_FLEETS + (size_t)id * UW2_FLEET_SIZE;
}

const uint8_t *uw2_fleet_record_const(const uint8_t *slot, unsigned id)
{
    return uw2_fleet_record((uint8_t *)slot, id);
}

static int fleet_has_ships(const uint8_t *rec)
{
    unsigned i;

    if (rec == NULL) {
        return 0;
    }
    for (i = 0; i < 10u; i++) {
        const uint8_t *sl = rec + UW2_FLEET_SHIPS +
                            (size_t)i * UW2_FLEET_SHIP_SLOT;

        if ((sl[UW2_SEA_SHIP_STATUS] & UW2_SEA_SHIP_ON_MASK) ==
            UW2_SEA_SHIP_ON) {
            return 1;
        }
    }
    return 0;
}

unsigned uw2_fleet_speed(const uint8_t *slot, unsigned id,
                         const uw2_sea_assets *a, unsigned heading)
{
    const uint8_t *rec = uw2_fleet_record_const(slot, id);
    const uint8_t *admiral;
    unsigned wind_speed;
    unsigned wind_dir;
    unsigned level = 0u;
    unsigned seamanship = 0u;
    unsigned slowest = 255u;
    unsigned active = 0u;
    unsigned all_sail = 1u;
    unsigned i;

    if (slot == NULL || a == NULL || rec == NULL || heading >= 8u) {
        return 0u;
    }
    wind_speed = uw2_sea_wind(slot) & 7u;
    wind_dir = (uw2_sea_wind(slot) >> 3) & 7u;
    admiral = fleet_sailor(slot, (unsigned)rec[UW2_FLEET_OFS_ADMIRAL]);
    if (admiral != NULL) {
        level = (unsigned)admiral[UW2_SEA_SAILOR_NAVLVL];
        seamanship = (unsigned)admiral[UW2_SEA_SAILOR_SEA];
    }
    for (i = 0; i < 10u; i++) {
        const uint8_t *ship = rec + UW2_FLEET_SHIPS +
                              (size_t)i * UW2_FLEET_SHIP_SLOT;
        const uint8_t *inst;
        const uint8_t *model;
        unsigned type;
        unsigned diff;
        unsigned ws;
        unsigned sail;
        unsigned f;

        if ((ship[UW2_SEA_SHIP_STATUS] & UW2_SEA_SHIP_ON_MASK) !=
            UW2_SEA_SHIP_ON) {
            continue;
        }
        active++;
        inst = fleet_instance(slot, (unsigned)ship[UW2_SEA_SHIP_INSTANCE]);
        if (inst == NULL) {
            continue;
        }
        type = (unsigned)inst[UW2_SEA_INST_TYPE];
        model = fleet_model(slot, type);
        if (model == NULL) {
            continue;
        }
        diff = fleet_absdiff(wind_dir, heading);
        ws = wind_speed;
        if ((inst[UW2_SEA_INST_RIG] & 0x10u) == 0u) {
            all_sail = 0u;
            if (ws < 3u) {
                ws = 3u;
            }
        }
        sail = (unsigned)model[UW2_SEA_MODEL_SAIL] & 7u;
        f = (unsigned)a->wind_table[diff * 8u + sail] *
            (unsigned)ship[UW2_SEA_SHIP_POWER] * ws / 150u;
        f = fleet_min(30u, f + (level * f) / 10u);
        f = fleet_min(40u, (f * seamanship) / 75u);
        if (diff >= 3u && diff <= 5u) {
            f = (f * (unsigned)ship[UW2_SEA_SHIP_TACK]) / 100u;
        }
        if (f < slowest) {
            slowest = f;
        }
    }
    if (active == 0u) {
        return 0u;
    }
    if (wind_speed == 0u && all_sail) {
        return 0u;
    }
    return fleet_max(2u, fleet_min(40u, slowest));
}

static unsigned fleet_heading_to(int dx, int dy)
{
    if (dx > 0) {
        if (dy < 0) {
            return 1u;
        }
        if (dy > 0) {
            return 3u;
        }
        return 2u;
    }
    if (dx < 0) {
        if (dy < 0) {
            return 7u;
        }
        if (dy > 0) {
            return 5u;
        }
        return 6u;
    }
    if (dy < 0) {
        return 0u;
    }
    if (dy > 0) {
        return 4u;
    }
    return 8u;
}

static void fleet_move_one(uint8_t *slot, uint8_t *rec,
                           const uw2_sea_assets *a, unsigned heading,
                           unsigned speed)
{
    unsigned x;
    unsigned y;
    unsigned tx;
    unsigned ty;
    unsigned current;
    unsigned cur_dir;
    unsigned cur_speed;
    int acc_x;
    int acc_y;
    unsigned attempt;
    uw2_sea_view view;

    if (rec == NULL || heading >= 8u) {
        return;
    }
    x = fleet_rd16(rec + UW2_FLEET_OFS_X);
    y = fleet_rd16(rec + UW2_FLEET_OFS_Y);
    tx = fleet_rd16(rec + UW2_FLEET_OFS_TX);
    ty = fleet_rd16(rec + UW2_FLEET_OFS_TY);
    current = uw2_sea_current(slot);
    cur_dir = (current >> 3) & 7u;
    cur_speed = current & 7u;
    acc_x = (int)(int8_t)rec[UW2_FLEET_OFS_ACC_X];
    acc_y = (int)(int8_t)rec[UW2_FLEET_OFS_ACC_Y];
    memset(&view, 0, sizeof view);

    for (attempt = 0; attempt < 3u; attempt++) {
        unsigned h = heading;
        int vx;
        int vy;
        int ax;
        int ay;
        int step_x = 0;
        int step_y = 0;
        unsigned nx;
        unsigned ny;

        if (attempt == 1u) {
            h = (heading + 1u) & 7u;
        } else if (attempt == 2u) {
            h = (heading + 7u) & 7u;
        }
        vx = fleet_dx[h] * (int)speed + fleet_dx[cur_dir] * (int)cur_speed;
        vy = fleet_dy[h] * (int)speed + fleet_dy[cur_dir] * (int)cur_speed;
        ax = acc_x + vx;
        ay = acc_y + vy;
        if (ax >= 60) {
            step_x = 1;
            ax -= 60;
        } else if (ax < 0) {
            step_x = -1;
            ax += 60;
        }
        if (ay >= 60) {
            step_y = 1;
            ay -= 60;
        } else if (ay < 0) {
            step_y = -1;
            ay += 60;
        }
        if (step_x == 0 && step_y == 0) {
            rec[UW2_FLEET_OFS_ACC_X] = (uint8_t)(int8_t)ax;
            rec[UW2_FLEET_OFS_ACC_Y] = (uint8_t)(int8_t)ay;
            rec[UW2_FLEET_OFS_HEADING] = (uint8_t)heading;
            return;
        }
        nx = (unsigned)((int)x + step_x) % UW2_SEA_WORLD_W;
        ny = (unsigned)((int)y + step_y);
        if (ny < UW2_SEA_WORLD_H - 1u) {
            if (uw2_sea_passable(&view, a, slot, nx, ny)) {
                fleet_wr16(rec + UW2_FLEET_OFS_X, nx);
                fleet_wr16(rec + UW2_FLEET_OFS_Y, ny);
                rec[UW2_FLEET_OFS_ACC_X] = (uint8_t)(int8_t)ax;
                rec[UW2_FLEET_OFS_ACC_Y] = (uint8_t)(int8_t)ay;
                rec[UW2_FLEET_OFS_HEADING] = (uint8_t)heading;
                return;
            }
        }
    }
    /* All three directions hit land: stop so we do not spend every
     * tick on the same check. [G] without local waypoint search. */
    (void)tx;
    (void)ty;
    rec[UW2_FLEET_OFS_ACC_X] = 0u;
    rec[UW2_FLEET_OFS_ACC_Y] = 0u;
    rec[UW2_FLEET_OFS_HEADING] = 8u;
}

void uw2_fleet_tick(uint8_t *slot, unsigned player_hero,
                    const uw2_sea_assets *a, uint32_t *rng)
{
    unsigned player_fleet;
    unsigned i;

    (void)rng;
    if (slot == NULL || a == NULL) {
        return;
    }
    player_fleet = uw2_sea_flagship_fleet(slot, player_hero);
    for (i = 0; i < UW2_FLEET_COUNT; i++) {
        uint8_t *rec;
        unsigned x;
        unsigned y;
        unsigned tx;
        unsigned ty;
        unsigned heading;
        unsigned speed;

        if (i == player_fleet || !uw2_fleet_active(slot, i)) {
            continue;
        }
        rec = uw2_fleet_record(slot, i);
        if (rec == NULL || !fleet_has_ships(rec)) {
            continue;
        }
        x = fleet_rd16(rec + UW2_FLEET_OFS_X);
        y = fleet_rd16(rec + UW2_FLEET_OFS_Y);
        tx = fleet_rd16(rec + UW2_FLEET_OFS_TX);
        ty = fleet_rd16(rec + UW2_FLEET_OFS_TY);
        if (x == tx && y == ty) {
            rec[UW2_FLEET_OFS_HEADING] = 8u;
            continue;
        }
        heading = fleet_heading_to((int)(int)tx - (int)(int)x,
                                   (int)(int)ty - (int)(int)y);
        if (heading >= 8u) {
            rec[UW2_FLEET_OFS_HEADING] = 8u;
            continue;
        }
        speed = uw2_fleet_speed(slot, i, a, heading);
        fleet_move_one(slot, rec, a, heading, speed);
    }
}

unsigned uw2_fleet_near(const uint8_t *slot, unsigned player_hero)
{
    const uint8_t *player;
    unsigned player_fleet;
    unsigned px;
    unsigned py;
    unsigned i;

    if (slot == NULL) {
        return UW2_FLEET_NONE;
    }
    player_fleet = uw2_sea_flagship_fleet(slot, player_hero);
    player = uw2_fleet_record_const(slot, player_fleet);
    if (player == NULL) {
        return UW2_FLEET_NONE;
    }
    px = fleet_rd16(player + UW2_FLEET_OFS_X);
    py = fleet_rd16(player + UW2_FLEET_OFS_Y);
    for (i = 0; i < UW2_FLEET_COUNT; i++) {
        const uint8_t *rec;
        unsigned x;
        unsigned y;

        if (i == player_fleet || !uw2_fleet_active(slot, i)) {
            continue;
        }
        rec = uw2_fleet_record_const(slot, i);
        if (rec == NULL) {
            continue;
        }
        x = fleet_rd16(rec + UW2_FLEET_OFS_X);
        y = fleet_rd16(rec + UW2_FLEET_OFS_Y);
        if (fleet_absdiff(x, px) <= 2u && fleet_absdiff(y, py) <= 2u) {
            return i;
        }
    }
    return UW2_FLEET_NONE;
}

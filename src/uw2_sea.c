/* uw2_sea.c - UW2 sea slice: wind/current, speed, movement, time, rations,
 * watch/port discovery, hailing and entering port.
 *
 * Porting rules from the GDScript remake daikoukai2-starter (docs-first) and exact
 * formulas from our research `game-details/at-sea.md`. All state — in OUR
 * KOUKAI2.DAT slot; the view cache and resources are temporary.
 */
#include "uw2_sea.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "uw2_arch.h"
#include "uw2_fleet.h"
#include "uw2_font.h"
#include "uw2_save.h"
#include "uw2_time.h"

/* `MAIN.EXE` is read WHOLE, including the MZ header. `UW2_DS_OFFSET`
 * (0x36570) is the offset of the already-sliced headerless image, so
 * UW2_IMAGE_OFFSET (0x5600) is added to it. A mistake here read garbage instead
 * of the map block templates and wind table (0x36570 + DS -> wrong place). */
#define SEA_DS_OFFSET (UW2_IMAGE_OFFSET + UW2_DS_OFFSET)
#define SEA_WIND_DS   0x08DAu
#define SEA_TMPL_DS   0xB014u

/* Directions clockwise from north; 8 — stopped. */
static const int sea_dx[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
static const int sea_dy[8] = { -1, -1, 0, 1, 1, 1, 0, -1 };

/* A port in one of the 12 cells adjacent to the fleet's 2×2 block (no corners). */
static const int sea_port_offsets[12][2] = {
    { 0, -2 }, { 0, 2 }, { 2, 0 }, { -2, 0 },
    { -1, -2 }, { 1, -2 }, { 2, -1 }, { 2, 1 },
    { -1, 2 }, { 1, 2 }, { -2, -1 }, { -2, 1 }
};

static unsigned sea_rd16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static void sea_wr16(uint8_t *p, unsigned value)
{
    p[0] = (uint8_t)(value & 0xFFu);
    p[1] = (uint8_t)((value >> 8) & 0xFFu);
}

static unsigned sea_absdiff(unsigned a, unsigned b)
{
    return (a > b) ? (a - b) : (b - a);
}

static unsigned sea_min(unsigned a, unsigned b)
{
    return (a < b) ? a : b;
}

static unsigned sea_max(unsigned a, unsigned b)
{
    return (a > b) ? a : b;
}

static unsigned sea_random(uint32_t *rng, unsigned bound)
{
    uint32_t state;

    if (rng == NULL || bound == 0u) {
        return 0u;
    }
    state = *rng * 0x41C64E6Du + 0x3039u;
    *rng = state;
    return (unsigned)(((state >> 16) & 0x7FFFu) % bound);
}

/* --- resource loading ---------------------------------------------------- */

static int sea_arch_file(const char *dir, const char *name, unsigned record,
                         uw2_buf *out, uw2_err *err)
{
    uw2_buf file;
    uw2_archive arch;
    char path[512];
    int ok = 0;

    memset(&file, 0, sizeof file);
    memset(&arch, 0, sizeof arch);
    memset(out, 0, sizeof *out);
    (void)snprintf(path, sizeof path, "%s/%s",
                   (dir != NULL) ? dir : "uw2_orig", name);
    if (uw2_read_file(path, &file, err) &&
        uw2_archive_open(file.data, file.size, &arch, err) &&
        (size_t)record < arch.count &&
        uw2_archive_extract(file.data, file.size, &arch, (int)record, out, err)) {
        ok = 1;
    }
    uw2_archive_free(&arch);
    uw2_buf_free(&file);
    return ok;
}

int uw2_sea_assets_load(uw2_sea_assets *out, const char *game_dir,
                        const char *image_path, uw2_err *err)
{
    const char *dir = (game_dir != NULL) ? game_dir : "uw2_orig";
    uw2_buf image;
    uw2_buf windcur;
    char path[512];
    unsigned i;
    int ok = 1;

    if (out == NULL) {
        uw2_err_set(err, "uw2_sea_assets_load: NULL out");
        return 0;
    }
    memset(out, 0, sizeof *out);
    memset(&image, 0, sizeof image);
    memset(&windcur, 0, sizeof windcur);

    if (!sea_arch_file(dir, "DATA1.LZW", UW2_SM_COAST_REC, &out->coast, err) ||
        !sea_arch_file(dir, "DATA1.LZW", UW2_SM_HASH_REC, &out->hash, err) ||
        !sea_arch_file(dir, "DATA1.LZW", UW2_SM_LARGE_REC, &out->large, err) ||
        !sea_arch_file(dir, "DATA1.LZW", UW2_SM_SHEET_REC, &out->sheet, err) ||
        !sea_arch_file(dir, "DATA1.LZW", 14u, &out->dials, err) ||
        out->coast.size < UW2_SM_COAST_SIZE || out->hash.size < UW2_SM_HASH_SIZE ||
        out->large.size < UW2_SM_LARGE_SIZE ||
        out->sheet.size < UW2_SEA_SHEET_HALF * 2u ||
        out->dials.size < UW2_SEA_DIAL_DATA) {
        ok = 0;
    }
    for (i = 0; ok && i < UW2_SM_PARTS; i++) {
        if (!sea_arch_file(dir, "WORLDMAP.LZW", i, &out->part[i], err) ||
            out->part[i].size < UW2_SM_BLOCK_TABLE) {
            ok = 0;
        }
    }
    if (ok) {
        (void)snprintf(path, sizeof path, "%s/WINDCUR.DAT", dir);
        memset(&windcur, 0, sizeof windcur);
        if (!uw2_read_file(path, &windcur, err) ||
            windcur.size < UW2_SEA_WINDCUR_SIZE) {
            ok = 0;
        } else {
            memcpy(out->windcur, windcur.data, sizeof out->windcur);
        }
    }
    if (ok) {
        if (image_path == NULL) {
            (void)snprintf(path, sizeof path, "%s/MAIN.EXE", dir);
            image_path = path;
        }
        if (!uw2_read_file(image_path, &image, err) ||
            image.size < (size_t)SEA_DS_OFFSET + SEA_TMPL_DS +
                             UW2_SM_TEMPLATES * UW2_SM_TEMPLATE_BYTES ||
            image.size < (size_t)SEA_DS_OFFSET + SEA_WIND_DS +
                             sizeof out->wind_table) {
            ok = 0;
        } else {
            memcpy(out->wind_table, image.data + SEA_DS_OFFSET + SEA_WIND_DS,
                   sizeof out->wind_table);
            memcpy(out->templates,
                   image.data + SEA_DS_OFFSET + SEA_TMPL_DS,
                   sizeof out->templates);
        }
    }
    if (ok) {
        out->tiles_size = 128u * 128u;
        out->tiles = (uint8_t *)malloc(out->tiles_size);
        if (out->tiles == NULL) {
            ok = 0;
        } else {
            memcpy(out->tiles, out->sheet.data, out->tiles_size);
        }
    }
    uw2_buf_free(&image);
    uw2_buf_free(&windcur);
    if (!ok) {
        uw2_sea_assets_free(out);
        return 0;
    }
    out->loaded = 1;
    return 1;
}

void uw2_sea_assets_free(uw2_sea_assets *a)
{
    unsigned i;

    if (a == NULL) {
        return;
    }
    for (i = 0; i < UW2_SM_PARTS; i++) {
        uw2_buf_free(&a->part[i]);
    }
    uw2_buf_free(&a->coast);
    uw2_buf_free(&a->hash);
    uw2_buf_free(&a->large);
    uw2_buf_free(&a->sheet);
    uw2_buf_free(&a->dials);
    free(a->tiles);
    memset(a, 0, sizeof *a);
}

/* --- slot/fleet ----------------------------------------------------------- */

unsigned uw2_sea_port(const uint8_t *slot)
{
    return (slot != NULL) ? (unsigned)slot[UW2_SEA_OFS_PORT] : 0xFFu;
}

int uw2_sea_is_at_sea(const uint8_t *slot)
{
    return slot != NULL && slot[UW2_SEA_OFS_PORT] == 0xFFu;
}

unsigned uw2_sea_wind(const uint8_t *slot)
{
    return (slot != NULL) ? (unsigned)slot[UW2_SEA_OFS_WIND] : 0u;
}

unsigned uw2_sea_current(const uint8_t *slot)
{
    return (slot != NULL) ? (unsigned)slot[UW2_SEA_OFS_CURRENT] : 0u;
}

unsigned uw2_sea_heading(const uint8_t *slot, unsigned hero)
{
    const uint8_t *fleet = uw2_sea_fleet_const(slot, hero);

    return (fleet != NULL) ? (unsigned)fleet[UW2_SEA_FLEET_HEADING] : 0u;
}

uint8_t *uw2_sea_fleet(uint8_t *slot, unsigned hero)
{
    unsigned fleet_id;

    if (slot == NULL || hero >= 120u) {
        return NULL;
    }
    fleet_id = (unsigned)slot[UW2_SEA_OFS_SAILOR +
                             (size_t)hero * UW2_SEA_SAILOR_SIZE +
                             UW2_SEA_SAILOR_FLEET];
    if (fleet_id >= 70u) {
        return NULL;
    }
    return slot + UW2_SEA_OFS_FLEETS + (size_t)fleet_id * UW2_SEA_FLEET_SIZE;
}

const uint8_t *uw2_sea_fleet_const(const uint8_t *slot, unsigned hero)
{
    return uw2_sea_fleet((uint8_t *)slot, hero);
}

unsigned uw2_sea_flagship_fleet(const uint8_t *slot, unsigned hero)
{
    if (slot == NULL || hero >= 120u) {
        return 70u;
    }
    return (unsigned)slot[UW2_SEA_OFS_SAILOR +
                         (size_t)hero * UW2_SEA_SAILOR_SIZE +
                         UW2_SEA_SAILOR_FLEET];
}

unsigned uw2_sea_fleet_x(const uint8_t *slot, unsigned hero)
{
    const uint8_t *fleet = uw2_sea_fleet_const(slot, hero);

    return (fleet != NULL) ? sea_rd16(fleet + UW2_SEA_FLEET_X) : 0u;
}

unsigned uw2_sea_fleet_y(const uint8_t *slot, unsigned hero)
{
    const uint8_t *fleet = uw2_sea_fleet_const(slot, hero);

    return (fleet != NULL) ? sea_rd16(fleet + UW2_SEA_FLEET_Y) : 0u;
}

unsigned uw2_sea_view_x(const uint8_t *slot)
{
    return (slot != NULL) ? sea_rd16(slot + UW2_SEA_OFS_VIEW_X) : 0u;
}

unsigned uw2_sea_view_y(const uint8_t *slot)
{
    return (slot != NULL) ? sea_rd16(slot + UW2_SEA_OFS_VIEW_Y) : 0u;
}

void uw2_sea_recenter_view(uint8_t *slot, unsigned hero)
{
    const uint8_t *fleet;
    unsigned x;
    unsigned y;
    unsigned local_x;
    unsigned ox;
    unsigned oy;

    if (slot == NULL) {
        return;
    }
    fleet = uw2_sea_fleet_const(slot, hero);
    if (fleet == NULL) {
        return;
    }
    x = sea_rd16(fleet + UW2_SEA_FLEET_X);
    y = sea_rd16(fleet + UW2_SEA_FLEET_Y);
    local_x = x % UW2_SEA_PART_W;
    ox = (local_x > 11u) ? local_x - 11u : 0u;
    oy = (y > 11u) ? y - 11u : 0u;
    if (ox > UW2_SEA_PART_W - UW2_SEA_VIEW_TILES) {
        ox = UW2_SEA_PART_W - UW2_SEA_VIEW_TILES;
    }
    if (oy > UW2_SEA_WORLD_H - UW2_SEA_VIEW_TILES) {
        oy = UW2_SEA_WORLD_H - UW2_SEA_VIEW_TILES;
    }
    sea_wr16(slot + UW2_SEA_OFS_VIEW_X, ox);
    sea_wr16(slot + UW2_SEA_OFS_VIEW_Y, oy);
}

unsigned uw2_sea_days(const uint8_t *slot)
{
    return (slot != NULL) ? (unsigned)slot[UW2_SEA_OFS_DAYS] : 0u;
}

unsigned uw2_sea_has_item(const uint8_t *slot, unsigned item)
{
    unsigned i;

    if (slot == NULL) {
        return 0u;
    }
    for (i = 0; i < UW2_SEA_ITEMS; i++) {
        if ((unsigned)slot[UW2_SEA_OFS_ITEMS + i] == item) {
            return 1u;
        }
    }
    return 0u;
}

void uw2_sea_set_heading(uint8_t *slot, unsigned hero, unsigned heading)
{
    uint8_t *fleet = uw2_sea_fleet(slot, hero);

    if (fleet == NULL || heading > 8u) {
        return;
    }
    fleet[UW2_SEA_FLEET_HEADING] = (uint8_t)heading;
    if (heading < 8u) {
        uw2_sea_set_anchor(slot, 0);
    }
}

void uw2_sea_set_anchor(uint8_t *slot, int anchored)
{
    if (slot == NULL) {
        return;
    }
    if (anchored) {
        slot[UW2_SEA_OFS_ANCHOR] |= 0x20u;
    } else {
        slot[UW2_SEA_OFS_ANCHOR] &= (uint8_t)~0x20u;
    }
}

/* --- active ships --------------------------------------------------------- */

static int sea_ship_active(const uint8_t *ship)
{
    return ship != NULL &&
           (ship[UW2_SEA_SHIP_STATUS] & UW2_SEA_SHIP_ON_MASK) == UW2_SEA_SHIP_ON;
}

static const uint8_t *sea_model(const uint8_t *slot, unsigned type)
{
    if (slot == NULL || type >= 25u) {
        return NULL;
    }
    return slot + UW2_SEA_OFS_MODEL + (size_t)type * UW2_SEA_MODEL_SIZE;
}

static const uint8_t *sea_instance(const uint8_t *slot, const uint8_t *ship)
{
    unsigned instance;

    if (slot == NULL || ship == NULL) {
        return NULL;
    }
    instance = (unsigned)ship[UW2_SEA_SHIP_INSTANCE];
    if (instance * UW2_SEA_INSTANCE_SIZE + UW2_SEA_INSTANCE_SIZE >
        UW2_SEA_OFS_MODEL - UW2_SEA_OFS_INSTANCE) {
        return NULL;
    }
    return slot + UW2_SEA_OFS_INSTANCE +
           (size_t)instance * UW2_SEA_INSTANCE_SIZE;
}

static const uint8_t *sea_provision(const uint8_t *slot, unsigned ship)
{
    if (slot == NULL || ship >= 10u) {
        return NULL;
    }
    return slot + UW2_SEA_OFS_SUPPLY + (size_t)ship * UW2_SEA_SUPPLY_SIZE;
}

static unsigned sea_cargo(const uint8_t *prov)
{
    unsigned total;
    unsigned i;

    if (prov == NULL) {
        return 0u;
    }
    total = sea_rd16(prov + UW2_SEA_SUP_WATER) / 10u +
            sea_rd16(prov + UW2_SEA_SUP_FOOD) / 10u +
            sea_rd16(prov + UW2_SEA_SUP_LUMBER) +
            sea_rd16(prov + UW2_SEA_SUP_SHOT);
    for (i = 0; i < UW2_SEA_SUP_GOODS_N; i++) {
        if (prov[UW2_SEA_SUP_GOODS + i] != 0xFFu) {
            total += sea_rd16(prov + UW2_SEA_SUP_GOODQ + i * 2u);
        }
    }
    return total;
}

static const uint8_t *sea_sailor(const uint8_t *slot, unsigned id)
{
    if (slot == NULL || id >= 120u) {
        return NULL;
    }
    return slot + UW2_SEA_OFS_SAILOR + (size_t)id * UW2_SEA_SAILOR_SIZE;
}

/* Navigation percentage and crew for ship supplies. */
static unsigned sea_load_of(const uint8_t *ship, const uint8_t *prov)
{
    return sea_cargo(prov) + (unsigned)ship[UW2_SEA_SHIP_GUNS] +
           sea_rd16(ship + UW2_SEA_SHIP_CREW);
}

/* --- speed ---------------------------------------------------------------- */

unsigned uw2_sea_speed(const uint8_t *slot, unsigned hero,
                       const uw2_sea_assets *a, unsigned heading)
{
    const uint8_t *fleet;
    unsigned wind;
    unsigned wind_speed;
    unsigned wind_dir;
    unsigned slowest = 255u;
    unsigned active = 0u;
    unsigned all_sail = 1u;
    unsigned i;

    if (slot == NULL || a == NULL || heading >= 8u) {
        return 0u;
    }
    fleet = uw2_sea_fleet_const(slot, hero);
    if (fleet == NULL) {
        return 0u;
    }
    wind = (unsigned)slot[UW2_SEA_OFS_WIND];
    wind_speed = wind & 7u;
    wind_dir = (wind >> 3) & 7u;

    for (i = 0; i < 10u; i++) {
        const uint8_t *ship = fleet + UW2_SEA_FLEET_SHIPS +
                              (size_t)i * UW2_SEA_SHIP_SLOT;
        const uint8_t *inst;
        const uint8_t *model;
        const uint8_t *prov;
        const uint8_t *sailor = NULL;
        unsigned type;
        unsigned crew;
        unsigned min_crew;
        unsigned capacity;
        unsigned sail_type;
        unsigned row;
        unsigned ws;
        unsigned f;
        unsigned ratio;
        unsigned load;
        unsigned lf;
        unsigned lvl;
        unsigned sea;
        unsigned captain;

        if (!sea_ship_active(ship)) {
            continue;
        }
        active++;
        inst = sea_instance(slot, ship);
        if (inst == NULL) {
            continue;
        }
        type = (unsigned)inst[UW2_SEA_INST_TYPE];
        model = sea_model(slot, type);
        prov = sea_provision(slot, i);
        if (model == NULL || prov == NULL) {
            continue;
        }
        crew = sea_rd16(ship + UW2_SEA_SHIP_CREW);
        min_crew = (unsigned)model[UW2_SEA_MODEL_MINCREW];
        capacity = sea_rd16(model + UW2_SEA_MODEL_CAP);
        sail_type = (unsigned)model[UW2_SEA_MODEL_SAIL] & 7u;
        row = sea_absdiff(wind_dir, heading);
        ws = wind_speed;
        if ((inst[UW2_SEA_INST_RIG] & 0x10u) == 0u) {
            all_sail = 0u;
            if (ws < 3u) {
                ws = 3u;
            }
        }
        f = (unsigned)a->wind_table[row * 8u + sail_type] *
            (unsigned)ship[UW2_SEA_SHIP_POWER] * ws / 150u;
        ratio = (min_crew == 0u) ? 100u
                                 : sea_min(100u, (unsigned)prov[UW2_SEA_SUP_NAV] *
                                                    crew / min_crew);
        f = f * ratio / 100u;
        load = sea_load_of(ship, prov);
        if (capacity == 0u) {
            lf = 150u;
        } else {
            unsigned k = (100u * load) / capacity;
            unsigned d = (unsigned)((180u - k) & 0xFFFFu);

            lf = (d < 150u) ? d : 150u;
        }
        f = f * lf / 100u;
        captain = (unsigned)prov[UW2_SEA_SUP_CAPTAIN];
        sailor = sea_sailor(slot, captain);
        lvl = (sailor != NULL) ? (unsigned)sailor[UW2_SEA_SAILOR_NAVLVL] : 0u;
        f = sea_min(30u, f + (f * lvl) / 10u);
        sea = (sailor != NULL) ? (unsigned)sailor[UW2_SEA_SAILOR_SEA] : 0u;
        f = sea_min(40u, (f * sea) / 75u);
        if (row >= 3u && row <= 5u) {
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
    if (slowest > 40u) {
        slowest = 40u;
    }
    return sea_max(2u, slowest);
}

/* --- sea panel (0xD3FC) --------------------------------------------------- */

int uw2_sea_panel_metrics(const uint8_t *slot, unsigned hero,
                          const uw2_sea_assets *a, uw2_sea_panel *out)
{
    const uint8_t *fleet;
    unsigned wind;
    unsigned wind_dir;
    unsigned heading;
    unsigned total_crew = 0u;
    unsigned total_bunks = 0u;
    unsigned health_sum = 0u;
    unsigned water = 0u;
    unsigned food = 0u;
    unsigned lumber = 0u;
    unsigned shot = 0u;
    unsigned durability = 0u;
    unsigned limiting = 0xFFu;
    unsigned best_tack = 0u;
    unsigned best_power = 0u;
    unsigned best_load = 0u;
    unsigned best_cap = 0u;
    int best_score = 0;
    int have_limit = 0;
    int have_durability = 0;
    unsigned i;

    if (out == NULL) {
        return 0;
    }
    memset(out, 0, sizeof *out);
    out->limiting_ship = 0xFFu;
    if (slot == NULL || a == NULL) {
        return 0;
    }
    fleet = uw2_sea_fleet_const(slot, hero);
    if (fleet == NULL) {
        return 0;
    }
    wind = (unsigned)slot[UW2_SEA_OFS_WIND];
    wind_dir = (wind >> 3) & 7u;
    heading = (unsigned)fleet[UW2_SEA_FLEET_HEADING];

    for (i = 0; i < 10u; i++) {
        const uint8_t *ship = fleet + UW2_SEA_FLEET_SHIPS +
                              (size_t)i * UW2_SEA_SHIP_SLOT;
        const uint8_t *inst;
        const uint8_t *model;
        const uint8_t *prov;
        const uint8_t *sailor = NULL;
        unsigned type;
        unsigned crew;
        unsigned min_crew;
        unsigned capacity;
        unsigned load;
        unsigned nav;
        unsigned nav_ratio;
        unsigned wind_val;
        unsigned wind_idx;
        unsigned lf;
        unsigned level;
        unsigned seamanship;
        int16_t prod;
        int quot;
        int score;

        if (!sea_ship_active(ship)) {
            continue;
        }
        crew = sea_rd16(ship + UW2_SEA_SHIP_CREW);
        total_crew += crew;
        if (have_durability == 0 ||
            ship[UW2_SEA_SHIP_DURABILITY] < durability) {
            durability = (unsigned)ship[UW2_SEA_SHIP_DURABILITY];
            have_durability = 1;
        }
        inst = sea_instance(slot, ship);
        if (inst != NULL) {
            total_bunks += sea_rd16(inst + UW2_SEA_INST_BUNKS);
        }
        prov = sea_provision(slot, i);
        type = (inst != NULL) ? (unsigned)inst[UW2_SEA_INST_TYPE] : 0u;
        model = sea_model(slot, type);
        if (prov != NULL) {
            water += sea_rd16(prov + UW2_SEA_SUP_WATER);
            food += sea_rd16(prov + UW2_SEA_SUP_FOOD);
            lumber += sea_rd16(prov + UW2_SEA_SUP_LUMBER);
            shot += sea_rd16(prov + UW2_SEA_SUP_SHOT);
            health_sum += (unsigned)prov[UW2_SEA_SUP_HEALTH] * crew;
        }
        if (inst == NULL || model == NULL || prov == NULL) {
            continue;
        }
        min_crew = (unsigned)model[UW2_SEA_MODEL_MINCREW];
        capacity = sea_rd16(model + UW2_SEA_MODEL_CAP);
        load = sea_load_of(ship, prov);
        nav = (unsigned)prov[UW2_SEA_SUP_NAV];
        nav_ratio = (min_crew == 0u)
                        ? 100u
                        : sea_min(100u, (nav * crew) / min_crew);
        if (capacity == 0u) {
            lf = 150u;
        } else {
            /* `100 * load` and the quotient*load-factor product are cut to
             * 16 bits (Fleet Info 0x22870/0x2289E). The min against 180 is
             * unsigned, so a negative quotient counts as 180. */
            prod = (int16_t)(uint16_t)(100u * load);
            quot = (int)prod / (int)capacity;
            {
                unsigned uq = (unsigned)(uint16_t)quot;
                unsigned k = (uq < 180u) ? uq : 180u;

                lf = 180u - k;
                if (lf > 150u) {
                    lf = 150u;
                }
            }
        }
        wind_idx = sea_absdiff(wind_dir, heading) * 8u + type;
        wind_val = (wind_idx < (unsigned)sizeof a->wind_table)
                       ? (unsigned)a->wind_table[wind_idx]
                       : 0u;
        prod = (int16_t)(uint16_t)((unsigned)nav_ratio * wind_val *
                                   (unsigned)ship[UW2_SEA_SHIP_POWER]);
        quot = (int)prod / 100;
        prod = (int16_t)(uint16_t)((unsigned)(uint16_t)quot * lf);
        score = (int)prod / 100;
        sailor = sea_sailor(slot, (unsigned)prov[UW2_SEA_SUP_CAPTAIN]);
        level = (sailor != NULL)
                    ? (unsigned)sailor[UW2_SEA_SAILOR_NAVLVL]
                    : 0u;
        seamanship = (sailor != NULL)
                         ? (unsigned)sailor[UW2_SEA_SAILOR_SEA]
                         : 0u;
        score = score + (score * (int)level) / 10;
        if (score > 30) {
            score = 30;
        }
        score = (score * (int)seamanship) / 75;
        if (score > 40) {
            score = 40;
        }
        if (!have_limit || score < best_score) {
            have_limit = 1;
            best_score = score;
            limiting = i;
            best_tack = (unsigned)ship[UW2_SEA_SHIP_TACK];
            best_power = (unsigned)ship[UW2_SEA_SHIP_POWER];
            best_load = load;
            best_cap = capacity;
        }
    }
    out->limiting_ship = have_limit ? limiting : 0xFFu;
    out->tacking = best_tack;
    out->power = best_power;
    out->durability = have_durability ? durability : 0u;
    out->draft = (best_cap == 0u) ? 0u : (100u * best_load) / best_cap;
    out->range = (uw2_sea_lookout(slot, hero) * 100u) / UW2_SEA_VIEW_TILES;
    out->crew = (100u * total_crew) / ((total_bunks == 0u) ? 1u : total_bunks);
    out->health = (total_crew == 0u) ? 0u : health_sum / total_crew;
    out->water = water / 10u;
    out->food = food / 10u;
    out->lumber = lumber;
    out->shot = shot;
    return 1;
}

int uw2_sea_ship_sprite(const uw2_sea_assets *a, unsigned sprite,
                        uint8_t colors[UW2_SEA_SHIP_PIXELS],
                        uint8_t keep[UW2_SEA_SHIP_PIXELS])
{
    const uint8_t *sheet;
    unsigned y;

    if (a == NULL || colors == NULL || keep == NULL ||
        sprite >= UW2_SEA_SHIP_SPRITES || a->sheet.data == NULL ||
        a->sheet.size < UW2_SEA_SHEET_HALF * 2u) {
        return 0;
    }
    sheet = a->sheet.data + UW2_SEA_SHEET_HALF +
            (size_t)sprite * (UW2_SEA_SHIP_PIXELS / 2u);
    for (y = 0; y < UW2_SEA_SHIP_PX; y++) {
        unsigned group;

        for (group = 0; group < 2u; group++) {
            const uint8_t *row = sheet + (size_t)y * 16u + group * 8u;
            unsigned x;

            for (x = 0; x < 16u; x++) {
                const unsigned byte = x >> 3;
                const uint8_t bit = (uint8_t)(0x80u >> (x & 7u));
                const unsigned at = y * UW2_SEA_SHIP_PX + group * 16u + x;
                unsigned color = 0u;

                if ((row[2u + byte] & bit) != 0u) {
                    color |= 1u;
                }
                if ((row[4u + byte] & bit) != 0u) {
                    color |= 2u;
                }
                if ((row[6u + byte] & bit) != 0u) {
                    color |= 4u;
                }
                colors[at] = (uint8_t)color;
                keep[at] = ((row[byte] & bit) != 0u) ? 1u : 0u;
            }
        }
    }
    return 1;
}

/* --- wind/current --------------------------------------------------------- */

static unsigned sea_region(const uint8_t *slot, unsigned hero)
{
    unsigned x = uw2_sea_fleet_x(slot, hero);
    unsigned y = uw2_sea_fleet_y(slot, hero);
    unsigned region = (y / 72u) * 30u + (x / 72u);

    if (region >= 450u) {
        region = 449u;
    }
    return region;
}

static unsigned sea_wind_base(const uw2_sea_assets *a, const uint8_t *slot,
                              unsigned region)
{
    unsigned month = (unsigned)slot[UW2_TIME_OFS_MONTH] + 1u;
    unsigned table = (month >= 4u && month <= 9u) ? 0u : UW2_SEA_WINDCUR_WINTER;

    return (unsigned)a->windcur[table + region];
}

static unsigned sea_current_base(const uw2_sea_assets *a, unsigned region)
{
    return (unsigned)a->windcur[UW2_SEA_WINDCUR_CURRENT + region];
}

void uw2_sea_update_region(uint8_t *slot, unsigned hero,
                           const uw2_sea_assets *a, uint32_t *rng, int reroll)
{
    unsigned region;
    unsigned wind;
    unsigned current;
    unsigned speed;
    unsigned dir;

    if (slot == NULL || a == NULL) {
        return;
    }
    region = sea_region(slot, hero);
    wind = sea_wind_base(a, slot, region);
    current = sea_current_base(a, region);
    speed = wind & 7u;
    dir = (wind >> 3) & 7u;
    if (reroll) {
        int turn;

        speed = sea_min(7u, speed + sea_random(rng, 2u));
        turn = ((int)sea_random(rng, 3u) - 1) *
               (int)(sea_random(rng, 5u) / 4u);
        dir = (unsigned)(((int)dir + turn + 8) & 7);
    }
    slot[UW2_SEA_OFS_WIND] =
        (uint8_t)((wind & 0xC0u) | ((dir & 7u) << 3) | (speed & 7u));
    slot[UW2_SEA_OFS_CURRENT] = (uint8_t)current;
}

/* --- departure forecast --------------------------------------------------- */

static void sea_totals(const uint8_t *slot, unsigned hero, unsigned *water,
                       unsigned *food, unsigned *crew, unsigned *no_nav)
{
    const uint8_t *fleet = uw2_sea_fleet_const(slot, hero);
    unsigned i;

    *water = 0u;
    *food = 0u;
    *crew = 0u;
    *no_nav = 0u;
    if (fleet == NULL) {
        *no_nav = 1u;
        return;
    }
    for (i = 0; i < 10u; i++) {
        const uint8_t *ship = fleet + UW2_SEA_FLEET_SHIPS +
                              (size_t)i * UW2_SEA_SHIP_SLOT;
        const uint8_t *prov;
        unsigned c;
        unsigned nav;

        if (!sea_ship_active(ship)) {
            continue;
        }
        prov = sea_provision(slot, i);
        if (prov == NULL) {
            continue;
        }
        c = sea_rd16(ship + UW2_SEA_SHIP_CREW);
        *water += sea_rd16(prov + UW2_SEA_SUP_WATER);
        *food += sea_rd16(prov + UW2_SEA_SUP_FOOD);
        *crew += c;
        nav = c * (unsigned)prov[UW2_SEA_SUP_NAV] / 100u;
        if (nav == 0u) {
            *no_nav = 1u;
        }
    }
    if (*crew == 0u) {
        *no_nav = 1u;
    }
}

unsigned uw2_sea_departure_days(const uint8_t *slot, unsigned hero)
{
    unsigned water;
    unsigned food;
    unsigned crew;
    unsigned no_nav;
    unsigned days;

    sea_totals(slot, hero, &water, &food, &crew, &no_nav);
    if (crew == 0u) {
        return 0u;
    }
    days = sea_min(water & 0xFFFFu, food & 0xFFFFu) / crew;
    return days;
}

unsigned uw2_sea_departure_message(const uint8_t *slot, unsigned hero)
{
    unsigned water;
    unsigned food;
    unsigned crew;
    unsigned no_nav;
    unsigned days;

    sea_totals(slot, hero, &water, &food, &crew, &no_nav);
    if (no_nav) {
        return UW2_SEA_MSG_NO_NAV;
    }
    days = sea_min(water & 0xFFFFu, food & 0xFFFFu) / sea_max(crew, 1u);
    if (days == 0u) {
        return UW2_SEA_MSG_NO_FOOD;
    }
    if (days > 180u) {
        return UW2_SEA_MSG_LONG;
    }
    if (days >= 10u) {
        return UW2_SEA_MSG_DAYS;
    }
    return UW2_SEA_MSG_SHORT;
}

/* --- rations, health, rats/scurvy ---------------------------------------- */

static unsigned sea_leadership(const uint8_t *slot, const uint8_t *prov)
{
    const uint8_t *sailor;

    if (prov == NULL) {
        return 0u;
    }
    sailor = sea_sailor(slot, (unsigned)prov[UW2_SEA_SUP_CAPTAIN]);
    return (sailor != NULL) ? (unsigned)sailor[UW2_SEA_SAILOR_LEAD] : 0u;
}

static void sea_health_step(uint8_t *prov, unsigned slot_hero_lead, unsigned ration)
{
    unsigned health;
    int t;

    if (prov == NULL) {
        return;
    }
    health = (unsigned)prov[UW2_SEA_SUP_HEALTH];
    /* Signed formula 0x1E0xx: 100 - Leadership/5 - ration. At a high
     * ration t is negative; unsigned overflow zeroed health and
     * ate the crew already on leaving port. */
    t = 100 - (int)(slot_hero_lead / 5u) - (int)ration;
    if (t > 0) {
        const unsigned drop = (unsigned)(t / 5);

        if (health > drop) {
            health -= drop;
        } else {
            health = 0u;
        }
    } else {
        const int delta = -(t / 10);

        if (delta > 0) {
            const unsigned raise = (unsigned)delta;

            health = (health + raise > 100u) ? 100u : health + raise;
        }
    }
    prov[UW2_SEA_SUP_HEALTH] = (uint8_t)sea_min(100u, health);
}

static void sea_crew_loss(uint8_t *fleet, unsigned ship_idx, uint8_t *prov)
{
    unsigned health;
    unsigned crew;
    unsigned loss;
    uint8_t *ship;

    if (fleet == NULL || prov == NULL) {
        return;
    }
    health = (unsigned)prov[UW2_SEA_SUP_HEALTH];
    if (health >= 20u) {
        return;
    }
    ship = fleet + UW2_SEA_FLEET_SHIPS + (size_t)ship_idx * UW2_SEA_SHIP_SLOT;
    crew = sea_rd16(ship + UW2_SEA_SHIP_CREW);
    loss = ((20u - health) * crew) / 100u + 1u;
    loss = sea_min(crew, loss);
    sea_wr16(ship + UW2_SEA_SHIP_CREW, crew - loss);
}

/* One pass of food (food != 0) or water (food == 0) over active ships.
 * Returns 1 if any ship had no stock. */
static int sea_consume(uint8_t *slot, unsigned hero, const uint8_t *fleet,
                       int food)
{
    unsigned ration = (unsigned)slot[food ? UW2_SEA_OFS_RATION_F
                                          : UW2_SEA_OFS_RATION_W];
    unsigned off = food ? UW2_SEA_SUP_FOOD : UW2_SEA_SUP_WATER;
    unsigned i;
    int shortfall = 0;

    for (i = 0; i < 10u; i++) {
        uint8_t *ship = (uint8_t *)fleet + UW2_SEA_FLEET_SHIPS +
                        (size_t)i * UW2_SEA_SHIP_SLOT;
        uint8_t *prov = slot + UW2_SEA_OFS_SUPPLY +
                        (size_t)i * UW2_SEA_SUPPLY_SIZE;
        unsigned crew;
        unsigned use;
        unsigned stock;
        unsigned j;

        if (!sea_ship_active(ship)) {
            continue;
        }
        crew = sea_rd16(ship + UW2_SEA_SHIP_CREW);
        use = (crew * ration) / 100u + 1u;
        stock = sea_rd16(prov + off);
        if (stock > 0u) {
            unsigned take = sea_min(use, stock);

            sea_wr16(prov + off, stock - take);
            sea_health_step(prov, sea_leadership(slot, prov), ration);
            sea_crew_loss((uint8_t *)fleet, i, prov);
            continue;
        }
        /* No own stock — take from the first active ship that still has
         * some (0x1E3A3). */
        shortfall = 1;
        for (j = 0; j < 10u; j++) {
            uint8_t *donor_ship = (uint8_t *)fleet + UW2_SEA_FLEET_SHIPS +
                                  (size_t)j * UW2_SEA_SHIP_SLOT;
            uint8_t *donor = slot + UW2_SEA_OFS_SUPPLY +
                             (size_t)j * UW2_SEA_SUPPLY_SIZE;
            unsigned donor_stock;

            if (!sea_ship_active(donor_ship) || j == i) {
                continue;
            }
            donor_stock = sea_rd16(donor + off);
            if (donor_stock == 0u) {
                continue;
            }
            sea_wr16(donor + off, donor_stock - sea_min(use, donor_stock));
            sea_health_step(donor, sea_leadership(slot, donor), ration);
            sea_crew_loss((uint8_t *)fleet, j, donor);
            break;
        }
        if (j == 10u) {
            /* Nobody has any — the recipient's health drops to 16. */
            unsigned health = (unsigned)prov[UW2_SEA_SUP_HEALTH];

            prov[UW2_SEA_SUP_HEALTH] =
                (uint8_t)((health > 16u) ? (health - 16u) : 0u);
            sea_crew_loss((uint8_t *)fleet, i, prov);
        }
    }
    (void)hero;
    return shortfall;
}

static int sea_has_cat(const uint8_t *slot)
{
    return uw2_sea_has_item(slot, UW2_SEA_ITEM_CAT) != 0u;
}

/* Midnight pass: food, water, rats, scurvy. Days at sea were already increased
 * by `uw2_time_advance_tick` (t_midnight). */
static void sea_daily(uint8_t *slot, unsigned hero, uint32_t *rng)
{
    uint8_t *fleet = uw2_sea_fleet(slot, hero);
    unsigned cond;
    unsigned days;
    unsigned i;

    if (fleet == NULL) {
        return;
    }
    (void)sea_consume(slot, hero, fleet, 1);
    (void)sea_consume(slot, hero, fleet, 0);
    cond = (unsigned)slot[UW2_SEA_OFS_CONDITIONS];
    days = uw2_sea_days(slot);
    if (days <= 30u && (cond & (UW2_SEA_RATS | UW2_SEA_SCURVY)) == 0u) {
        return;
    }
    if ((cond & UW2_SEA_RATS) == 0u && days > 30u && !sea_has_cat(slot)) {
        const uint8_t *hero_sailor = sea_sailor(slot, hero);
        unsigned navlvl = (hero_sailor != NULL)
                              ? (unsigned)hero_sailor[UW2_SEA_SAILOR_NAVLVL]
                              : 0u;
        unsigned luck = (hero_sailor != NULL)
                            ? (unsigned)hero_sailor[UW2_SEA_SAILOR_LUCK]
                            : 0u;

        if (sea_random(rng, navlvl / 5u + 2u) == 0u &&
            sea_random(rng, 105u) > luck) {
            cond |= UW2_SEA_RATS;
        }
    }
    if ((cond & UW2_SEA_RATS) != 0u) {
        for (i = 0; i < 10u; i++) {
            uint8_t *ship = fleet + UW2_SEA_FLEET_SHIPS +
                            (size_t)i * UW2_SEA_SHIP_SLOT;
            uint8_t *prov = slot + UW2_SEA_OFS_SUPPLY +
                            (size_t)i * UW2_SEA_SUPPLY_SIZE;
            unsigned food;

            if (!sea_ship_active(ship)) {
                continue;
            }
            food = sea_rd16(prov + UW2_SEA_SUP_FOOD);
            sea_wr16(prov + UW2_SEA_SUP_FOOD, (food > 10u) ? (food - 10u) : 0u);
        }
    }
    if ((cond & UW2_SEA_SCURVY) == 0u && days > 60u) {
        const uint8_t *hero_sailor = sea_sailor(slot, hero);
        unsigned luck = (hero_sailor != NULL)
                            ? (unsigned)hero_sailor[UW2_SEA_SAILOR_LUCK]
                            : 0u;

        if (sea_random(rng, 105u) > luck) {
            cond |= UW2_SEA_SCURVY;
        }
    }
    if ((cond & UW2_SEA_SCURVY) != 0u) {
        for (i = 0; i < 10u; i++) {
            uint8_t *ship = fleet + UW2_SEA_FLEET_SHIPS +
                            (size_t)i * UW2_SEA_SHIP_SLOT;
            uint8_t *prov = slot + UW2_SEA_OFS_SUPPLY +
                            (size_t)i * UW2_SEA_SUPPLY_SIZE;
            const uint8_t *captain;
            unsigned knowledge = 0u;
            unsigned crew;
            unsigned loss;

            if (!sea_ship_active(ship)) {
                continue;
            }
            captain = sea_sailor(slot, (unsigned)prov[UW2_SEA_SUP_CAPTAIN]);
            if (captain != NULL) {
                knowledge = (unsigned)captain[UW2_SEA_SAILOR_KNOW];
            }
            crew = sea_rd16(ship + UW2_SEA_SHIP_CREW);
            loss = (100u - knowledge) / 5u + sea_random(rng, 2u);
            if (loss > crew) {
                loss = crew;
            }
            sea_wr16(ship + UW2_SEA_SHIP_CREW, crew - loss);
        }
    }
    slot[UW2_SEA_OFS_CONDITIONS] = (uint8_t)cond;
}

/* --- weather anomalies ---------------------------------------------------- */

static unsigned sea_best_luck(const uint8_t *slot, unsigned hero)
{
    const uint8_t *sailor = sea_sailor(slot, hero);
    unsigned fleet_id = uw2_sea_flagship_fleet(slot, hero);
    unsigned best = (sailor != NULL) ? (unsigned)sailor[UW2_SEA_SAILOR_LUCK]
                                     : 0u;
    unsigned i;

    for (i = 0; i < 120u; i++) {
        const uint8_t *s = sea_sailor(slot, i);
        unsigned duty;

        if (s == NULL) {
            continue;
        }
        if ((unsigned)s[UW2_SEA_SAILOR_FLEET] != fleet_id) {
            continue;
        }
        duty = (unsigned)s[UW2_SEA_SAILOR_DUTY];
        if (duty != 3u && duty != 5u) {
            continue;
        }
        if ((unsigned)s[UW2_SEA_SAILOR_LUCK] > best) {
            best = (unsigned)s[UW2_SEA_SAILOR_LUCK];
        }
    }
    return best;
}

static unsigned sea_average_figurehead(const uint8_t *slot, unsigned hero)
{
    const uint8_t *fleet = uw2_sea_fleet_const(slot, hero);
    unsigned sum = 0u;
    unsigned count = 0u;
    unsigned i;

    if (fleet == NULL) {
        return 0u;
    }
    for (i = 0; i < 10u; i++) {
        const uint8_t *ship = fleet + UW2_SEA_FLEET_SHIPS +
                              (size_t)i * UW2_SEA_SHIP_SLOT;
        const uint8_t *prov = sea_provision(slot, i);

        if (!sea_ship_active(ship) || prov == NULL) {
            continue;
        }
        sum += (unsigned)prov[0x1Du];
        count++;
    }
    return (count == 0u) ? 0u : sum / count;
}

/* Storm: durability/rigging/power damage. [G]: the ship is not removed and does not
 * sink (durability does not drop below 1), crew loss/game end from
 * flagship sinking — the next steps. */
static void sea_storm_damage(uint8_t *slot, unsigned hero, uint32_t *rng)
{
    uint8_t *fleet = uw2_sea_fleet(slot, hero);
    unsigned i;

    if (fleet == NULL) {
        return;
    }
    for (i = 0; i < 10u; i++) {
        uint8_t *ship = fleet + UW2_SEA_FLEET_SHIPS +
                        (size_t)i * UW2_SEA_SHIP_SLOT;
        const uint8_t *prov = sea_provision(slot, i);
        const uint8_t *inst;
        const uint8_t *model;
        const uint8_t *sailor;
        unsigned sea;
        unsigned nav;
        unsigned n;
        unsigned damage;
        unsigned half;
        unsigned hull;
        unsigned maxhull;
        unsigned floor_max;

        if (!sea_ship_active(ship) || prov == NULL) {
            continue;
        }
        inst = sea_instance(slot, ship);
        model = sea_model(slot, (unsigned)((inst != NULL) ? inst[UW2_SEA_INST_TYPE]
                                                          : 0u));
        if (inst == NULL || model == NULL) {
            continue;
        }
        sailor = sea_sailor(slot, (unsigned)prov[UW2_SEA_SUP_CAPTAIN]);
        sea = (sailor != NULL) ? (unsigned)sailor[UW2_SEA_SAILOR_SEA] : 0u;
        nav = (sailor != NULL) ? (unsigned)sailor[UW2_SEA_SAILOR_NAVLVL] : 0u;
        n = (100u - sea) / (nav / 5u + 3u) + 1u;
        if (n > 10u) {
            n = 10u;
        }
        damage = n + sea_random(rng, 2u);
        if ((inst[UW2_SEA_INST_RIG] & 0x40u) == 0u) {
            damage *= 5u;
        }
        half = damage / 2u;
        hull = (unsigned)ship[2];
        hull = (hull > damage) ? (hull - damage) : 1u;
        maxhull = (unsigned)ship[3];
        floor_max = (unsigned)model[1] / 4u;
        if (maxhull > 0u) {
            maxhull--;
        }
        maxhull = sea_max(floor_max, maxhull);
        if (maxhull == 0u) {
            maxhull = 1u;
        }
        if (hull > maxhull) {
            hull = maxhull;
        }
        ship[2] = (uint8_t)hull;
        ship[3] = (uint8_t)maxhull;
        ship[UW2_SEA_SHIP_TACK] =
            (uint8_t)(((unsigned)ship[UW2_SEA_SHIP_TACK] > half)
                          ? ((unsigned)ship[UW2_SEA_SHIP_TACK] - half)
                          : 0u);
        ship[UW2_SEA_SHIP_POWER] =
            (uint8_t)(((unsigned)ship[UW2_SEA_SHIP_POWER] > half)
                          ? ((unsigned)ship[UW2_SEA_SHIP_POWER] - half)
                          : 0u);
    }
}

/* Check of the 4-hour window: anomaly + wind recompute. Returns nothing;
 * events are accumulated in `ev`. */
static void sea_weather_check(uint8_t *slot, unsigned hero,
                              const uw2_sea_assets *a, uint32_t *rng,
                              uw2_sea_events *ev)
{
    uint8_t cond = slot[UW2_SEA_OFS_CONDITIONS];
    unsigned kind = (unsigned)cond & UW2_SEA_WEATHER_MASK;
    unsigned region = sea_region(slot, hero);
    unsigned base_wind = sea_wind_base(a, slot, region);
    unsigned base_current = sea_current_base(a, region);
    unsigned wind_speed;
    unsigned zone;
    unsigned luck;
    unsigned figureheads;
    unsigned start = 0u;

    if (kind >= UW2_SEA_STORM && kind <= UW2_SEA_FOG) {
        int can_end;

        if ((cond & UW2_SEA_WEATHER_PENDING) != 0u) {
            cond = (uint8_t)((cond & (uint8_t)~UW2_SEA_WEATHER_PENDING) |
                             UW2_SEA_WEATHER_FIRST);
            if (ev != NULL) {
                ev->weather_announced = kind;
            }
        }
        if (kind == UW2_SEA_STORM) {
            sea_storm_damage(slot, hero, rng);
            slot[UW2_SEA_OFS_WIND] =
                (uint8_t)((slot[UW2_SEA_OFS_WIND] & (uint8_t)~7u) | 7u);
        } else if (kind == UW2_SEA_CALM) {
            slot[UW2_SEA_OFS_WIND] &= (uint8_t)~7u;
        }
        can_end = (cond & (UW2_SEA_WEATHER_PENDING | UW2_SEA_WEATHER_FIRST)) == 0u;
        if (can_end) {
            int ended = 0;

            if (kind == UW2_SEA_STORM) {
                ended = (sea_random(rng, 8u) == 0u) ||
                        ((base_wind & 0x80u) == 0u);
            } else if (kind == UW2_SEA_CALM) {
                ended = (sea_random(rng, 20u) == 0u) &&
                        ((base_wind & 7u) != 0u);
            } else {
                ended = (sea_random(rng, 30u) == 0u) ||
                        ((base_wind & 0x80u) == 0u);
            }
            if (ended) {
                cond = (uint8_t)(cond & (UW2_SEA_RATS | UW2_SEA_SCURVY));
                if (ev != NULL) {
                    ev->weather_ended = kind;
                }
            }
        }
        slot[UW2_SEA_OFS_CONDITIONS] = cond;
        if (ev != NULL) {
            ev->weather_kind = kind;
        }
        return;
    }

    /* No anomaly: reset its service bits (if any remain), then
     * recompute wind and roll the chance of a new anomaly. */
    cond = (uint8_t)(cond & (UW2_SEA_RATS | UW2_SEA_SCURVY));
    slot[UW2_SEA_OFS_CONDITIONS] = cond;
    uw2_sea_update_region(slot, hero, a, rng, 1);
    wind_speed = (unsigned)slot[UW2_SEA_OFS_WIND] & 7u;
    if ((base_wind & 0x80u) == 0u) {
        return;
    }
    luck = sea_best_luck(slot, hero);
    if (sea_random(rng, 155u) <= luck + 50u) {
        return;
    }
    figureheads = sea_average_figurehead(slot, hero);
    if (sea_random(rng, 11u) <= figureheads) {
        return;
    }
    zone = (base_current >> 6) & 3u;
    if (zone == UW2_SEA_STORM) {
        if (sea_random(rng, 7u) + 3u >= wind_speed) {
            start = UW2_SEA_STORM;
        }
    } else if (zone == UW2_SEA_CALM) {
        if (sea_random(rng, 6u) >= wind_speed) {
            start = UW2_SEA_CALM;
        }
    } else if (zone == UW2_SEA_FOG) {
        if (sea_random(rng, 10u) == 0u && sea_random(rng, 6u) >= wind_speed) {
            start = UW2_SEA_FOG;
        }
    }
    if (start != 0u) {
        slot[UW2_SEA_OFS_CONDITIONS] =
            (uint8_t)(cond | start | UW2_SEA_WEATHER_PENDING);
        if (ev != NULL) {
            ev->weather_pending = start;
            ev->weather_kind = start;
        }
    }
}

/* --- map/view ------------------------------------------------------------- */

int uw2_sea_view_update(uw2_sea_view *v, const uw2_sea_assets *a,
                        const uint8_t *slot, unsigned x, unsigned y)
{
    unsigned part;
    unsigned local_x;
    unsigned block_row;
    unsigned block_col;
    unsigned top_row;
    unsigned top_col;

    if (v == NULL || a == NULL || slot == NULL) {
        return 0;
    }
    memset(v, 0, sizeof *v);
    part = x / UW2_SEA_PART_W;
    if (part >= UW2_SM_PARTS) {
        return 0;
    }
    local_x = x - part * UW2_SEA_PART_W;
    if (y >= UW2_SEA_WORLD_H) {
        return 0;
    }
    block_row = y / UW2_SM_BLOCK_TILES;
    block_col = local_x / UW2_SM_BLOCK_TILES;
    top_row = (block_row == 0u) ? 0u
                                : ((block_row > UW2_SM_PART_ROWS - 2u)
                                       ? UW2_SM_PART_ROWS - 3u
                                       : block_row - 1u);
    top_col = (block_col == 0u) ? 0u
                                : ((block_col > UW2_SM_PART_COLS - 2u)
                                       ? UW2_SM_PART_COLS - 3u
                                       : block_col - 1u);
    if (!uw2_sm_build_window(a->part[part].data, a->part[part].size, part,
                             top_row, top_col, a->templates,
                             sizeof a->templates, a->large.data, a->large.size,
                             a->coast.data, a->coast.size, a->hash.data,
                             a->hash.size, slot + UW2_SEA_OFS_PORTS,
                             (size_t)UW2_SEA_PORTS * UW2_SEA_PORT_SIZE,
                             slot + UW2_SEA_OFS_DISCOVERY,
                             (size_t)100u * UW2_SEA_DISC_SIZE, v->view)) {
        return 0;
    }
    v->valid = 1;
    v->part = part;
    v->top_row = top_row;
    v->top_col = top_col;
    v->tile_x = top_col * UW2_SM_BLOCK_TILES;
    v->tile_y = top_row * UW2_SM_BLOCK_TILES;
    return 1;
}

int uw2_sea_tile_at(const uw2_sea_view *v, unsigned x, unsigned y)
{
    unsigned part;
    unsigned local_x;
    unsigned row;
    unsigned col;

    if (v == NULL || !v->valid || y >= UW2_SEA_WORLD_H) {
        return -1;
    }
    part = x / UW2_SEA_PART_W;
    if (part != v->part) {
        return -1;
    }
    local_x = x - part * UW2_SEA_PART_W;
    if (local_x < v->tile_x || local_x >= v->tile_x + UW2_SM_WINDOW_TILES ||
        y < v->tile_y || y >= v->tile_y + UW2_SM_WINDOW_TILES) {
        return -1;
    }
    row = y - v->tile_y;
    col = local_x - v->tile_x;
    return (int)v->view[(size_t)row * UW2_SM_VIEW_STRIDE + col];
}

int uw2_sea_battle_sample(const uw2_sea_assets *a, const uint8_t *slot,
                          unsigned center_x, unsigned center_y,
                          uint8_t sample[36])
{
    uw2_sea_view views[UW2_SM_PARTS];
    int dy;
    int dx;

    if (a == NULL || slot == NULL || sample == NULL) {
        return 0;
    }
    memset(views, 0, sizeof views);
    for (dy = 0; dy < 6; dy++) {
        for (dx = 0; dx < 6; dx++) {
            int wx = (int)center_x + dx - 2;
            int wy = (int)center_y + dy - 2;
            unsigned row = (unsigned)dy;
            unsigned col = (unsigned)dx;
            unsigned part;
            unsigned local_x;
            int tile;

            if (wy < 0 || wy >= (int)UW2_SEA_WORLD_H) {
                sample[row * 6u + col] = 1u;
                continue;
            }
            while (wx < 0) {
                wx += (int)UW2_SEA_WORLD_W;
            }
            while (wx >= (int)UW2_SEA_WORLD_W) {
                wx -= (int)UW2_SEA_WORLD_W;
            }
            part = (unsigned)wx / UW2_SEA_PART_W;
            if (part >= UW2_SM_PARTS) {
                sample[row * 6u + col] = 1u;
                continue;
            }
            local_x = (unsigned)wx - part * UW2_SEA_PART_W;
            if (!views[part].valid ||
                local_x < views[part].tile_x ||
                local_x >= views[part].tile_x + UW2_SM_WINDOW_TILES ||
                (unsigned)wy < views[part].tile_y ||
                (unsigned)wy >= views[part].tile_y + UW2_SM_WINDOW_TILES) {
                if (!uw2_sea_view_update(&views[part], a, slot,
                                         (unsigned)wx, (unsigned)wy)) {
                    sample[row * 6u + col] = 1u;
                    continue;
                }
            }
            tile = uw2_sea_tile_at(&views[part], (unsigned)wx,
                                   (unsigned)wy);
            sample[row * 6u + col] =
                (tile < 0 || tile >= 0x34) ? 1u : 0u;
        }
    }
    return 1;
}

int uw2_sea_passable(uw2_sea_view *v, const uw2_sea_assets *a,
                     const uint8_t *slot, unsigned x, unsigned y)
{
    unsigned part;
    unsigned local_x;
    unsigned dx;
    unsigned dy;

    if (v == NULL || a == NULL || slot == NULL || y >= UW2_SEA_WORLD_H) {
        return 0;
    }
    part = x / UW2_SEA_PART_W;
    if (part >= UW2_SM_PARTS) {
        return 0;
    }
    local_x = x - part * UW2_SEA_PART_W;
    /* A 2×2 block must not cross the part seam: a slice [G], the original there
     * moves the fleet one cell further without checking land. */
    if (local_x + 1u >= UW2_SEA_PART_W || y + 1u >= UW2_SEA_WORLD_H) {
        return 0;
    }
    if (!v->valid || v->part != part ||
        local_x < v->tile_x || local_x >= v->tile_x + UW2_SM_WINDOW_TILES ||
        y < v->tile_y || y >= v->tile_y + UW2_SM_WINDOW_TILES) {
        if (!uw2_sea_view_update(v, a, slot, x, y)) {
            return 0;
        }
    }
    for (dy = 0; dy < 2u; dy++) {
        for (dx = 0; dx < 2u; dx++) {
            int tile = uw2_sea_tile_at(v, x + dx, y + dy);

            if (tile < 0 || tile >= 0x34) {
                return 0;
            }
        }
    }
    return 1;
}

static void sea_scroll(uint8_t *slot, unsigned hero, int part_changed)
{
    uint8_t *fleet = uw2_sea_fleet(slot, hero);
    unsigned x;
    unsigned y;
    unsigned part;
    unsigned local_x;
    unsigned ox;
    unsigned oy;
    unsigned scroll;

    if (fleet == NULL) {
        return;
    }
    x = sea_rd16(fleet + UW2_SEA_FLEET_X);
    y = sea_rd16(fleet + UW2_SEA_FLEET_Y);
    part = x / UW2_SEA_PART_W;
    local_x = x - part * UW2_SEA_PART_W;
    ox = sea_rd16(slot + UW2_SEA_OFS_VIEW_X);
    oy = sea_rd16(slot + UW2_SEA_OFS_VIEW_Y);
    if (part_changed) {
        ox = (local_x / UW2_SM_BLOCK_TILES) * UW2_SM_BLOCK_TILES;
    }
    scroll = (unsigned)slot[0x05] & 0x0Fu;
    if (scroll > 10u) {
        scroll = 10u;
    }
    if (local_x + scroll < ox + 11u) {
        if (ox > 0u) {
            ox--;
        }
    } else if (local_x > ox + 11u + scroll) {
        if (ox < UW2_SEA_PART_W - UW2_SEA_VIEW_TILES) {
            ox++;
        }
    }
    if (y + scroll < oy + 11u) {
        if (oy > 0u) {
            oy--;
        }
    } else if (y > oy + 11u + scroll) {
        if (oy < UW2_SEA_WORLD_H - UW2_SEA_VIEW_TILES) {
            oy++;
        }
    }
    if (ox > UW2_SEA_PART_W - UW2_SEA_VIEW_TILES) {
        ox = UW2_SEA_PART_W - UW2_SEA_VIEW_TILES;
    }
    if (oy > UW2_SEA_WORLD_H - UW2_SEA_VIEW_TILES) {
        oy = UW2_SEA_WORLD_H - UW2_SEA_VIEW_TILES;
    }
    sea_wr16(slot + UW2_SEA_OFS_VIEW_X, ox);
    sea_wr16(slot + UW2_SEA_OFS_VIEW_Y, oy);
}

unsigned uw2_sea_chart_around(uint8_t *slot, unsigned x, unsigned y)
{
    unsigned col;
    unsigned row;
    unsigned fresh = 0u;
    int dr;

    if (slot == NULL) {
        return 0u;
    }
    col = (x / UW2_SM_BLOCK_TILES) % UW2_SM_CHART_COLS;
    row = (y / UW2_SM_BLOCK_TILES) % UW2_SM_CHART_ROWS;
    for (dr = -1; dr <= 1; dr++) {
        int r = (int)row + dr;
        int dc;

        if (r < 0 || r >= (int)UW2_SM_CHART_ROWS) {
            continue;
        }
        for (dc = -1; dc <= 1; dc++) {
            int c = (int)col + dc;
            uint8_t *byte;
            uint8_t mask;

            if (c < 0 || c >= (int)UW2_SM_CHART_COLS) {
                continue;
            }
            byte = slot + UW2_SEA_OFS_CHART +
                   (size_t)r * UW2_SM_CHART_ROW_BYTES + (size_t)c / 8u;
            mask = (uint8_t)(0x80u >> ((unsigned)c & 7u));
            if ((*byte & mask) == 0u) {
                *byte |= mask;
                fresh++;
            }
        }
    }
    if (fresh != 0u) {
        unsigned counted = sea_rd16(slot + UW2_SEA_OFS_CHARTED) + fresh;

        if (counted > 0xFFFFu) {
            counted = 0xFFFFu;
        }
        sea_wr16(slot + UW2_SEA_OFS_CHARTED, counted);
        counted = sea_rd16(slot + UW2_SEA_OFS_CHART_NEW) + fresh;
        if (counted > 0xFFFFu) {
            counted = 0xFFFFu;
        }
        sea_wr16(slot + UW2_SEA_OFS_CHART_NEW, counted);
    }
    return fresh;
}

/* --- watch/port ----------------------------------------------------------- */

unsigned uw2_sea_lookout(const uint8_t *slot, unsigned hero)
{
    const uint8_t *fleet = uw2_sea_fleet_const(slot, hero);
    unsigned best = 0u;
    unsigned i;

    if (fleet == NULL) {
        return 2u;
    }
    for (i = 0; i < 10u; i++) {
        const uint8_t *ship = fleet + UW2_SEA_FLEET_SHIPS +
                              (size_t)i * UW2_SEA_SHIP_SLOT;
        const uint8_t *prov = sea_provision(slot, i);
        unsigned crew;
        unsigned look;

        if (!sea_ship_active(ship) || prov == NULL) {
            continue;
        }
        crew = sea_rd16(ship + UW2_SEA_SHIP_CREW);
        look = (crew * (unsigned)prov[UW2_SEA_SUP_LOOK]) / 100u;
        if (look > best) {
            best = look;
        }
    }
    if (best > 12u) {
        best = 12u;
    }
    if (uw2_sea_has_item(slot, UW2_SEA_ITEM_TELESCOPE)) {
        best *= 2u;
    }
    return sea_max(2u, best);
}

unsigned uw2_sea_best_intuition(const uint8_t *slot, unsigned hero)
{
    const uint8_t *hero_sailor = sea_sailor(slot, hero);
    const uint8_t *fleet = uw2_sea_fleet_const(slot, hero);
    unsigned fleet_id = uw2_sea_flagship_fleet(slot, hero);
    unsigned best = (hero_sailor != NULL)
                        ? (unsigned)hero_sailor[UW2_SEA_SAILOR_INT]
                        : 0u;
    unsigned i;

    for (i = 0; i < 120u; i++) {
        const uint8_t *s = sea_sailor(slot, i);
        unsigned f;

        if (s == NULL) {
            continue;
        }
        f = (unsigned)s[UW2_SEA_SAILOR_FLEET];
        if (f != fleet_id || (unsigned)s[UW2_SEA_SAILOR_DUTY] == 0u) {
            continue;
        }
        if ((unsigned)s[UW2_SEA_SAILOR_INT] > best) {
            best = (unsigned)s[UW2_SEA_SAILOR_INT];
        }
    }
    (void)fleet;
    return best;
}

static int sea_fog(const uint8_t *slot)
{
    return slot != NULL &&
           (slot[UW2_SEA_OFS_CONDITIONS] & UW2_SEA_WEATHER_MASK) ==
               UW2_SEA_FOG;
}

unsigned uw2_sea_lookout_scan(uint8_t *slot, unsigned hero,
                              const uw2_sea_assets *a, uint32_t *rng)
{
    const uint8_t *fleet = uw2_sea_fleet_const(slot, hero);
    unsigned x;
    unsigned y;
    unsigned part;
    unsigned local_x;
    unsigned ox;
    unsigned oy;
    unsigned range;
    unsigned intuition;
    unsigned fog;
    unsigned i;

    (void)a;
    if (slot == NULL || fleet == NULL) {
        return UW2_SEA_NO_PORT;
    }
    x = sea_rd16(fleet + UW2_SEA_FLEET_X);
    y = sea_rd16(fleet + UW2_SEA_FLEET_Y);
    part = x / UW2_SEA_PART_W;
    local_x = x - part * UW2_SEA_PART_W;
    ox = sea_rd16(slot + UW2_SEA_OFS_VIEW_X);
    oy = sea_rd16(slot + UW2_SEA_OFS_VIEW_Y);
    range = uw2_sea_lookout(slot, hero);
    intuition = uw2_sea_best_intuition(slot, hero);
    fog = (unsigned)sea_fog(slot);

    for (i = 0; i < UW2_SEA_PORTS; i++) {
        uint8_t *rec = slot + UW2_SEA_OFS_PORTS + (size_t)i * UW2_SEA_PORT_SIZE;
        uint8_t flags = rec[UW2_SEA_PORT_FLAGS];
        unsigned px = sea_rd16(rec + UW2_SEA_PORT_X);
        unsigned py = sea_rd16(rec + UW2_SEA_PORT_Y);
        unsigned plx;
        unsigned dist;
        int found = 0;

        if ((flags & (UW2_SEA_PORT_KNOWN | UW2_SEA_PORT_HIDDEN)) != 0u) {
            continue;
        }
        if (px / UW2_SEA_PART_W != part) {
            continue;
        }
        plx = px - part * UW2_SEA_PART_W;
        if (plx < ox || plx >= ox + UW2_SEA_VIEW_TILES ||
            py < oy || py >= oy + UW2_SEA_VIEW_TILES) {
            continue;
        }
        dist = sea_max(sea_absdiff(plx, local_x), sea_absdiff(py, y));
        if (dist > range) {
            continue;
        }
        if (dist > 2u && fog) {
            continue;
        }
        if (dist <= 2u) {
            found = 1;
        } else {
            if (sea_random(rng, 200u) < intuition) {
                found = 1;
            } else {
                return UW2_SEA_NO_PORT;
            }
        }
        if (found) {
            rec[UW2_SEA_PORT_FLAGS] = (uint8_t)(flags | UW2_SEA_PORT_KNOWN);
            return i;
        }
    }
    return UW2_SEA_NO_PORT;
}

unsigned uw2_sea_near_port(const uint8_t *slot, unsigned hero)
{
    const uint8_t *fleet = uw2_sea_fleet_const(slot, hero);
    unsigned x;
    unsigned y;
    unsigned k;
    unsigned i;

    if (slot == NULL || fleet == NULL) {
        return UW2_SEA_NO_PORT;
    }
    x = sea_rd16(fleet + UW2_SEA_FLEET_X);
    y = sea_rd16(fleet + UW2_SEA_FLEET_Y);
    for (k = 0; k < 12u; k++) {
        int tx = (int)x + sea_port_offsets[k][0];
        int ty = (int)y + sea_port_offsets[k][1];

        if (tx < 0 || ty < 0) {
            continue;
        }
        for (i = 0; i < UW2_SEA_PORTS; i++) {
            const uint8_t *rec = slot + UW2_SEA_OFS_PORTS +
                                 (size_t)i * UW2_SEA_PORT_SIZE;
            unsigned flags = (unsigned)rec[UW2_SEA_PORT_FLAGS];
            unsigned px = sea_rd16(rec + UW2_SEA_PORT_X);
            unsigned py = sea_rd16(rec + UW2_SEA_PORT_Y);

            if ((flags & UW2_SEA_PORT_KNOWN) == 0u ||
                (flags & UW2_SEA_PORT_HIDDEN) != 0u) {
                continue;
            }
            if ((int)px == tx && (int)py == ty) {
                return i;
            }
        }
    }
    return UW2_SEA_NO_PORT;
}

int uw2_sea_enter_port(uint8_t *slot, unsigned hero, unsigned port)
{
    uint8_t *fleet = uw2_sea_fleet(slot, hero);
    uint8_t *rec;

    if (slot == NULL || fleet == NULL || port >= UW2_SEA_PORTS) {
        return 0;
    }
    rec = slot + UW2_SEA_OFS_PORTS + (size_t)port * UW2_SEA_PORT_SIZE;
    rec[UW2_SEA_PORT_FLAGS] =
        (uint8_t)(rec[UW2_SEA_PORT_FLAGS] |
                  UW2_SEA_PORT_KNOWN | UW2_SEA_PORT_VISITED);
    slot[UW2_SEA_OFS_PORT] = (uint8_t)port;
    slot[UW2_SEA_OFS_CONDITIONS] &= 0xC0u;
    uw2_sea_set_anchor(slot, 1);
    fleet[UW2_SEA_FLEET_HEADING] = (uint8_t)UW2_SEA_STOPPED;
    return 1;
}

/* --- tick ----------------------------------------------------------------- */

static int sea_move(uint8_t *slot, unsigned hero, const uw2_sea_assets *a,
                    uw2_sea_view *view)
{
    uint8_t *fleet = uw2_sea_fleet(slot, hero);
    unsigned heading;
    unsigned speed;
    unsigned cur;
    unsigned cur_dir;
    unsigned cur_speed;
    unsigned x;
    unsigned y;
    unsigned old_part;
    int acc_x;
    int acc_y;
    int last_step_x = 0;
    int last_step_y = 0;
    unsigned attempt;

    if (fleet == NULL) {
        return 0;
    }
    if ((slot[UW2_SEA_OFS_ANCHOR] & 0x20u) != 0u) {
        return 0;
    }
    heading = (unsigned)fleet[UW2_SEA_FLEET_HEADING];
    if (heading >= 8u) {
        return 0;
    }
    speed = uw2_sea_speed(slot, hero, a, heading);
    cur = (unsigned)slot[UW2_SEA_OFS_CURRENT];
    cur_dir = (cur >> 3) & 7u;
    cur_speed = cur & 7u;
    x = sea_rd16(fleet + UW2_SEA_FLEET_X);
    y = sea_rd16(fleet + UW2_SEA_FLEET_Y);
    old_part = x / UW2_SEA_PART_W;
    acc_x = (int)(int8_t)fleet[UW2_SEA_FLEET_ACC_X];
    acc_y = (int)(int8_t)fleet[UW2_SEA_FLEET_ACC_Y];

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
        vx = sea_dx[h] * (int)speed + sea_dx[cur_dir] * (int)cur_speed;
        vy = sea_dy[h] * (int)speed + sea_dy[cur_dir] * (int)cur_speed;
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
        if (step_x != 0 || step_y != 0) {
            nx = (unsigned)((int)x + step_x) % UW2_SEA_WORLD_W;
            ny = (unsigned)((int)y + step_y);
            if (ny < UW2_SEA_WORLD_H - 1u &&
                uw2_sea_passable(view, a, slot, nx, ny)) {
                fleet[UW2_SEA_FLEET_X] = (uint8_t)(nx & 0xFFu);
                fleet[UW2_SEA_FLEET_X + 1u] = (uint8_t)((nx >> 8) & 0xFFu);
                fleet[UW2_SEA_FLEET_Y] = (uint8_t)(ny & 0xFFu);
                fleet[UW2_SEA_FLEET_Y + 1u] = (uint8_t)((ny >> 8) & 0xFFu);
                fleet[UW2_SEA_FLEET_ACC_X] = (uint8_t)(int8_t)ax;
                fleet[UW2_SEA_FLEET_ACC_Y] = (uint8_t)(int8_t)ay;
                x = nx;
                y = ny;
                (void)uw2_sea_view_update(view, a, slot, x, y);
                sea_scroll(slot, hero, old_part != x / UW2_SEA_PART_W);
                return 1;
            }
        } else {
            fleet[UW2_SEA_FLEET_ACC_X] = (uint8_t)(int8_t)ax;
            fleet[UW2_SEA_FLEET_ACC_Y] = (uint8_t)(int8_t)ay;
            return 1;
        }
        last_step_x = step_x;
        last_step_y = step_y;
    }
    /* Blocked in all three directions: latch the accumulators so
     * the next tick tries again but does not "accumulate" a dash. */
    if (last_step_x < 0) {
        acc_x = 0;
    } else if (last_step_x > 0) {
        acc_x = 59;
    }
    if (last_step_y < 0) {
        acc_y = 0;
    } else if (last_step_y > 0) {
        acc_y = 59;
    }
    fleet[UW2_SEA_FLEET_ACC_X] = (uint8_t)(int8_t)acc_x;
    fleet[UW2_SEA_FLEET_ACC_Y] = (uint8_t)(int8_t)acc_y;
    return 0;
}

int uw2_sea_tick(uint8_t *slot, unsigned hero, const uw2_sea_assets *a,
                 uw2_sea_view *view, uint32_t *rng, uw2_sea_events *ev)
{
    uint8_t *fleet;
    unsigned tick;
    unsigned x;
    unsigned y;
    uw2_time_events tev;
    int day_changed;
    unsigned discovered;

    if (slot == NULL || a == NULL || view == NULL || rng == NULL ||
        !uw2_sea_is_at_sea(slot)) {
        return 0;
    }
    fleet = uw2_sea_fleet(slot, hero);
    if (fleet == NULL) {
        return 0;
    }
    if (ev != NULL) {
        memset(ev, 0, sizeof *ev);
        ev->discovered_port = UW2_SEA_NO_PORT;
        ev->near_port = UW2_SEA_NO_PORT;
        ev->near_fleet = UW2_SEA_NO_FLEET;
    }
    tick = (unsigned)slot[UW2_SEA_OFS_TICK];
    /* Wind is recomputed every 4 hours (ticks 0/12/24/36/48/60). On the
     * departure/load day the original checks every tick; here — by grid, [G]. */
    if ((tick % 12u) == 0u || tick == 0u) {
        sea_weather_check(slot, hero, a, rng, ev);
        if (ev != NULL) {
            ev->weather_changed = 1u;
        }
    }
    /* First other fleets (as 0x2025D), then own move (0x37479). */
    uw2_fleet_tick(slot, hero, a, rng);
    (void)sea_move(slot, hero, a, view);
    x = sea_rd16(fleet + UW2_SEA_FLEET_X);
    y = sea_rd16(fleet + UW2_SEA_FLEET_Y);
    (void)uw2_sea_view_update(view, a, slot, x, y);
    (void)uw2_sea_chart_around(slot, x, y);

    memset(&tev, 0, sizeof tev);
    day_changed = uw2_time_advance_tick(slot, hero, rng, &tev);
    if (day_changed) {
        sea_daily(slot, hero, rng);
        if (ev != NULL) {
            ev->day_changed = 1u;
        }
    }
    if (ev != NULL) {
        ev->game_end = tev.game_end;
    }
    /* Watch runs after the hours and redraw. In fog, distant ports are not searched. */
    discovered = uw2_sea_lookout_scan(slot, hero, a, rng);
    if (ev != NULL) {
        ev->discovered_port = discovered;
        ev->conditions = slot[UW2_SEA_OFS_CONDITIONS];
        ev->near_fleet = uw2_fleet_near(slot, hero);
        if (day_changed) {
            ev->near_port = UW2_SEA_NO_PORT;
        } else {
            ev->near_port = uw2_sea_near_port(slot, hero);
        }
    }
    return 1;
}

/* --- leaving port (after rations and setting the sea flag) ----------------- */

int uw2_sea_depart(uint8_t *slot, unsigned hero, const uw2_sea_assets *a,
                   uint32_t *rng, unsigned *message)
{
    uint8_t *fleet = uw2_sea_fleet(slot, hero);
    unsigned msg;

    if (slot == NULL || fleet == NULL || a == NULL) {
        return 0;
    }
    msg = uw2_sea_departure_message(slot, hero);
    if (message != NULL) {
        *message = msg;
    }
    if (msg == UW2_SEA_MSG_NO_NAV || msg == UW2_SEA_MSG_NO_FOOD) {
        return 0;
    }
    slot[UW2_SEA_OFS_PORT] = 0xFFu;
    fleet[UW2_SEA_FLEET_HEADING] = (uint8_t)UW2_SEA_STOPPED;
    uw2_sea_set_anchor(slot, 0);
    slot[UW2_SEA_OFS_DAYS] = 0u;
    (void)sea_consume(slot, hero, fleet, 1);
    (void)sea_consume(slot, hero, fleet, 0);
    uw2_sea_update_region(slot, hero, a, rng, 1);
    return 1;
}

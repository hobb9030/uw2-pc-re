/* uw2_shipinfo.c - "Ship Info" form: card data and geometry.
 *
 * See the header `uw2_shipinfo.h`; analysis in `notes/findings/port-screen.md` §17 and
 * research `JohanLi/.../game-details/fleet-info.md` (§"Ship Info").
 *
 * Every formula below comes from the card body (`image 0x1BE15`):
 *   `0x59AC` — ship slot record (`DS:0x54BC + 9*idx`; for the active fleet
 *              `[0xC76E] + 0x2B + 9*idx` — the same: `0x54BC − 0xE28 =
 *              0x4694`? no: 0x54BC − 0xE28 = 0x4694, while `0x59AC` for idx >= 10
 *              gives `0x54BC + 9*idx`, i.e. outside the active fleet);
 *   `0x598C` — provisions (`DS:0x5066 + 0x1E*idx`; 0x5066 − 0xE28 = 0x423E);
 *   `0x59CE` — instance (`DS:0x5624 + 0x18*n`; 0x5624 − 0xE28 = 0x47FC);
 *   `0x59DE` — model (`DS:0x5C3C + 0x0C*type`; 0x5C3C − 0xE28 = 0x4E14);
 *   `0x5952` — crewman (`DS:0x143A + 0x2A*n`).
 * Here everything is taken from the save SLOT (`uw2_save`), so offsets are in
 * slot coordinates (`0x… − 0xE28`), while image tables (gun names, wind) go
 * through `image + UW2_DS_OFFSET + DS-offset`.
 */
#include "uw2_shipinfo.h"

#include <string.h>

/* Offsets within the ship slot record (9 B) — from the card. */
#define SI_SLOT_CREW      0x00u
#define SI_SLOT_DUR       0x02u
#define SI_SLOT_DUR_MAX   0x03u
#define SI_SLOT_TACKING   0x04u
#define SI_SLOT_POWER     0x05u
#define SI_SLOT_GUNS      0x06u
#define SI_SLOT_INSTANCE  0x07u
#define SI_SLOT_STATUS    0x08u
#define SI_SLOT_ON        0x10u
#define SI_SLOT_ON_MASK   0x30u
#define SI_SLOT_GUNTYPE   0x07u

/* Instance record (0x18 B). */
#define SI_INST_TYPE      0x11u
#define SI_INST_GUNSP     0x13u
#define SI_INST_BUNK      0x14u
#define SI_INST_CAP       0x16u

/* Model record (0x0C B). */
#define SI_MODEL_TACKING  0x02u
#define SI_MODEL_POWER    0x03u
#define SI_MODEL_MINCREW  0x05u
#define SI_MODEL_CAP      0x06u

/* Provisions record (0x1E B). */
#define SI_PROV_WATER     0x00u
#define SI_PROV_FOOD      0x02u
#define SI_PROV_LUMBER    0x04u
#define SI_PROV_SHOT      0x06u
#define SI_PROV_LOOK      0x08u
#define SI_PROV_NAV       0x09u
#define SI_PROV_LOAD      0x0Au
#define SI_PROV_GOODQ     0x0Cu
#define SI_PROV_GOODS     0x16u
#define SI_PROV_GOODS_N   5u
#define SI_PROV_CAPTAIN   0x1Bu
#define SI_PROV_HEALTH    0x1Cu
#define SI_PROV_FIGURE    0x1Du

/* Crewman record (0x2A B). */
#define SI_SAILOR_LAST    0x09u
#define SI_SAILOR_PORTRAIT 0x12u
#define SI_SAILOR_SEA     0x15u
#define SI_SAILOR_NAVLVL  0x1Cu
#define SI_SAILOR_BATLVL  0x1Du

/* Wind "without heading": `mul byte [bx+0x8da]` with bx = ship TYPE (0..24). */
#define SI_DS_WIND        0x08DAu
#define SI_DS_GUNNAMES    UW2_SI_DS_GUNNAMES
#define SI_GUN_TYPES      8u

static unsigned rd16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static unsigned u_min(unsigned a, unsigned b)
{
    return (a < b) ? a : b;
}

static void copy_name(char *dst, size_t n, const uint8_t *src, size_t max)
{
    size_t i = 0;

    if (dst == NULL || n == 0u) {
        return;
    }
    for (; i + 1u < n && i < max && src[i] != 0u; i++) {
        dst[i] = (char)src[i];
    }
    dst[i] = '\0';
}

/* `0x5A8A(slot)`: water/10 + food/10 + timber + cannonballs + goods whose
 * presence byte (`+0x16+i`) is not 0xFF. */
static unsigned si_cargo(const uint8_t *prov)
{
    unsigned total;
    unsigned i;

    total = rd16(prov + SI_PROV_WATER) / 10u + rd16(prov + SI_PROV_FOOD) / 10u +
            rd16(prov + SI_PROV_LUMBER) + rd16(prov + SI_PROV_SHOT);
    for (i = 0; i < SI_PROV_GOODS_N; i++) {
        if (prov[SI_PROV_GOODS + i] != 0xFFu) {
            total += rd16(prov + SI_PROV_GOODQ + 2u * i);
        }
    }
    return total;
}

const char *uw2_si_gun_name(const uint8_t *image, size_t image_size,
                            unsigned gun_type)
{
    const size_t base = UW2_SI_DS_OFFSET + SI_DS_GUNNAMES;
    unsigned ptr;

    if (image == NULL || gun_type >= SI_GUN_TYPES ||
        base + 2u * gun_type + 1u >= image_size) {
        return NULL;
    }
    ptr = rd16(image + base + 2u * gun_type);
    if (ptr == 0u || UW2_SI_DS_OFFSET + (size_t)ptr >= image_size) {
        return NULL;
    }
    return (const char *)(image + UW2_SI_DS_OFFSET + (size_t)ptr);
}

unsigned uw2_si_row_percent(const uw2_si_card *c, unsigned row)
{
    if (c == NULL || row >= UW2_SI_ROWS || c->row_max[row] == 0u) {
        return 0u;
    }
    return u_min(100u, (100u * c->row_value[row]) / c->row_max[row]);
}

int uw2_si_first_ship(const uw2_save *s, unsigned slot, unsigned hero)
{
    const uint8_t *b;
    const uint8_t *fleet;
    unsigned fleet_id;
    unsigned i;

    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS) {
        return -1;
    }
    b = s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
    fleet_id = b[UW2_SAVE_OFS_SAILORS + (size_t)hero * UW2_SAVE_SAILOR_SIZE +
                 UW2_SAVE_SAILOR_FLEET];
    if (fleet_id >= UW2_SAVE_FLEETS) {
        return -1;
    }
    fleet = b + UW2_SAVE_OFS_FLEETS + (size_t)fleet_id * UW2_SAVE_FLEET_SIZE;
    for (i = 0; i < UW2_SAVE_FLEET_SHIPS_N; i++) {
        const uint8_t *sl = fleet + UW2_SAVE_FLEET_SHIPS +
                            (size_t)i * UW2_SAVE_SHIP_SLOT;

        if ((sl[SI_SLOT_STATUS] & SI_SLOT_ON_MASK) == SI_SLOT_ON) {
            return (int)i;
        }
    }
    return -1;
}

/* `0x1BD1C(slot)` — ship speed without wind and heading (wind by TYPE). */
static unsigned si_speed_s(const uint8_t *sl, const uint8_t *prov,
                           const uint8_t *model, const uint8_t *sailor,
                           const uint8_t *wind_table, unsigned type,
                           unsigned *wind_out)
{
    const unsigned power = sl[SI_SLOT_POWER];
    const unsigned crew = rd16(sl + SI_SLOT_CREW);
    const unsigned min_crew = model[SI_MODEL_MINCREW];
    const unsigned capacity = rd16(model + SI_MODEL_CAP);
    const unsigned load = rd16(prov + SI_PROV_LOAD);
    const unsigned nav_pct = prov[SI_PROV_NAV];
    const unsigned wind = wind_table[type];
    unsigned f;
    unsigned ratio;
    unsigned v;
    unsigned lf;
    unsigned lvl;
    unsigned sea;

    if (wind_out != NULL) {
        *wind_out = wind;
    }
    /* f = power * T * 4 / 150 */
    f = (power * wind * 4u) / 150u;
    /* navigation fraction: min(100, nav% * crew / minimum crew) */
    if (min_crew == 0u) {
        ratio = 100u;
    } else {
        ratio = u_min(100u, (nav_pct * crew) / min_crew);
    }
    v = (f * ratio) / 100u;
    /* cargo multiplier: `min(150, 180 − 100*cargo/capacity)`, the min is
     * UNSIGNED (`0x4B54`: `cmp ax,dx; jbe`). When overloaded (fraction > 180)
     * `180 − k` goes negative and as unsigned becomes huge, then
     * min yields 150 — that is how we compute it (division by 0 is impossible in the game). */
    if (capacity == 0u) {
        lf = 150u;
    } else {
        const unsigned k = (100u * load) / capacity;
        const unsigned d = (unsigned)((180u - k) & 0xFFFFu);

        lf = (d < 150u) ? d : 150u;
    }
    v = (v * lf) / 100u;
    /* Crewman's Navigation Level: v += v*L/10, cap 30 */
    lvl = (sailor != NULL) ? sailor[SI_SAILOR_NAVLVL] : 0u;
    lvl = u_min(30u, v + (v * lvl) / 10u);
    /* Seamanship: min(40, v*Sea/75) */
    sea = (sailor != NULL) ? sailor[SI_SAILOR_SEA] : 0u;
    return u_min(40u, (lvl * sea) / 75u);
}

int uw2_si_read(const uw2_save *s, unsigned slot, unsigned hero, unsigned ship,
                const uint8_t *image, size_t image_size, uw2_si_card *out)
{
    const uint8_t *b;
    const uint8_t *fleet;
    const uint8_t *sl;
    const uint8_t *prov;
    const uint8_t *inst;
    const uint8_t *tinst;
    const uint8_t *model;
    const uint8_t *sailor = NULL;
    unsigned fleet_id;
    unsigned type;
    unsigned crew;

    if (s == NULL || out == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS ||
        ship >= UW2_SAVE_FLEET_SHIPS_N) {
        return 0;
    }
    memset(out, 0, sizeof *out);
    b = s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
    fleet_id = b[UW2_SAVE_OFS_SAILORS + (size_t)hero * UW2_SAVE_SAILOR_SIZE +
                 UW2_SAVE_SAILOR_FLEET];
    if (fleet_id >= UW2_SAVE_FLEETS) {
        return 0;
    }
    fleet = b + UW2_SAVE_OFS_FLEETS + (size_t)fleet_id * UW2_SAVE_FLEET_SIZE;
    sl = fleet + UW2_SAVE_FLEET_SHIPS + (size_t)ship * UW2_SAVE_SHIP_SLOT;
    if ((sl[SI_SLOT_STATUS] & SI_SLOT_ON_MASK) != SI_SLOT_ON) {
        return 0;                   /* ship slot is empty */
    }
    out->ship = ship;
    out->instance = sl[SI_SLOT_INSTANCE];
    if (UW2_SAVE_OFS_SHIPINST + (size_t)out->instance * UW2_SAVE_SHIPINST_SIZE +
            UW2_SAVE_SHIPINST_SIZE > UW2_SAVE_SLOT_SIZE) {
        return 0;
    }
    inst = b + UW2_SAVE_OFS_SHIPINST +
           (size_t)out->instance * UW2_SAVE_SHIPINST_SIZE;
    type = inst[SI_INST_TYPE];
    out->type = type;
    if (type >= 25u ||
        UW2_SAVE_OFS_MODEL + (size_t)type * UW2_SAVE_MODEL_SIZE +
            UW2_SAVE_MODEL_SIZE > UW2_SAVE_SLOT_SIZE) {
        return 0;
    }
    model = b + UW2_SAVE_OFS_MODEL + (size_t)type * UW2_SAVE_MODEL_SIZE;
    tinst = b + UW2_SAVE_OFS_SHIPINST +
            (size_t)(type + UW2_SAVE_SHIPINST_ID_ADD) * UW2_SAVE_SHIPINST_SIZE;
    prov = b + UW2_SAVE_OFS_PROVISIONS +
           (size_t)ship * UW2_SAVE_PROVISION_SIZE;
    copy_name(out->name, sizeof out->name, inst, UW2_SAVE_SHIP_NAME_LEN);
    copy_name(out->model, sizeof out->model, tinst, UW2_SAVE_SHIP_NAME_LEN);

    /* ship slot */
    crew = rd16(sl + SI_SLOT_CREW);
    out->crew = crew;
    out->durability = sl[SI_SLOT_DUR];
    out->durability_max = sl[SI_SLOT_DUR_MAX];
    out->tacking = sl[SI_SLOT_TACKING];
    out->power = sl[SI_SLOT_POWER];
    out->guns = sl[SI_SLOT_GUNS];
    out->gun_type = (unsigned)(sl[SI_SLOT_STATUS] & SI_SLOT_GUNTYPE);
    /* instance */
    out->gun_spaces = inst[SI_INST_GUNSP];
    out->bunk = rd16(inst + SI_INST_BUNK);
    out->inst_capacity = rd16(inst + SI_INST_CAP);
    /* model */
    out->min_crew = model[SI_MODEL_MINCREW];
    out->model_tacking = model[SI_MODEL_TACKING];
    out->model_power = model[SI_MODEL_POWER];
    out->capacity = rd16(model + SI_MODEL_CAP);
    /* provisions */
    out->water = rd16(prov + SI_PROV_WATER) / 10u;
    out->food = rd16(prov + SI_PROV_FOOD) / 10u;
    out->lumber = rd16(prov + SI_PROV_LUMBER);
    out->shot = rd16(prov + SI_PROV_SHOT);
    out->look_pct = prov[SI_PROV_LOOK];
    out->nav_pct = prov[SI_PROV_NAV];
    out->nav = (out->nav_pct * crew) / 100u;
    out->look = (out->look_pct * crew) / 100u;
    out->combat = (crew >= out->nav + out->look) ? (crew - out->nav - out->look)
                                                 : 0u;
    out->cargo = si_cargo(prov);
    out->load_all = out->cargo + out->guns + crew;
    out->load_pct = (out->capacity > 0u)
                        ? u_min(100u, (100u * out->load_all) / out->capacity)
                        : 0u;
    out->health = prov[SI_PROV_HEALTH];
    out->figurehead = prov[SI_PROV_FIGURE];
    /* captain */
    out->captain = prov[SI_PROV_CAPTAIN];
    if (out->captain < UW2_SAVE_SAILORS) {
        const uint8_t *sp = b + UW2_SAVE_OFS_SAILORS +
                            (size_t)out->captain * UW2_SAVE_SAILOR_SIZE;

        sailor = sp;
        out->has_captain = 1;
        copy_name(out->captain_first, sizeof out->captain_first, sp, 9u);
        copy_name(out->captain_last, sizeof out->captain_last,
                  sp + SI_SAILOR_LAST, 9u);
        out->portrait = rd16(sp + SI_SAILOR_PORTRAIT);
        out->portrait_special = (sp[SI_SAILOR_PORTRAIT + 1] & 0xC0u) ? 1u : 0u;
        out->nav_level = sp[SI_SAILOR_NAVLVL];
        out->battle_level = sp[SI_SAILOR_BATLVL];
        out->seamanship = sp[SI_SAILOR_SEA];
    }
    /* speed — `0x1BD1C`, requires the image wind table */
    if (image != NULL &&
        UW2_SI_DS_OFFSET + SI_DS_WIND + 25u <= image_size) {
        out->speed_s = si_speed_s(sl, prov, model, sailor,
                                  image + UW2_SI_DS_OFFSET + SI_DS_WIND, type,
                                  &out->wind);
    }
    out->speed = (out->speed_s + 1u) / 2u;
    /* seven right-hand strings (order — record 41 of `MENU.DAT`) */
    out->row_value[0] = out->durability;
    out->row_max[0] = out->durability_max;
    out->row_value[1] = out->tacking;
    out->row_max[1] = out->model_tacking;
    out->row_value[2] = out->power;
    out->row_max[2] = out->model_power;
    out->row_value[3] = crew;
    out->row_max[3] = out->bunk;
    out->row_value[4] = out->health;
    out->row_max[4] = 100u;
    out->row_value[5] = out->cargo;
    out->row_max[5] = out->inst_capacity;
    out->row_value[6] = out->load_all;
    out->row_max[6] = out->capacity;
    out->valid = 1;
    return 1;
}

void uw2_si_layout_get(unsigned col, uw2_si_layout *out)
{
    unsigned i;

    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof *out);
    out->panel_x = (int)col * 8;
    out->panel_y = (int)UW2_SI_PANEL_Y;
    out->panel_w = (int)UW2_SI_PANEL_W * 8;
    out->panel_h = (int)UW2_SI_PANEL_H;
    out->text_left = (int)(col + UW2_SI_TEXT_LEFT_ADD);
    out->text_right = (int)(col + UW2_SI_PANEL_W - 2u);
    out->text_x = (int)(col + UW2_SI_TEXT_LEFT_ADD) * 8;
    out->ship_x = (int)(col + UW2_SI_SHIP_X_ADD) * 8;
    out->ship_y = UW2_SI_SHIP_Y;
    out->fig_x = (int)(col + UW2_SI_FIG_X_ADD) * 8;
    out->fig_y = UW2_SI_SHIP_Y;
    for (i = 0; i < 4u; i++) {
        const unsigned j = i % 2u;
        const unsigned r = i / 2u;

        out->icon_x[i] = (int)(col + UW2_SI_ICON_X_ADD + UW2_SI_ICON_DX * j) * 8;
        out->icon_y[i] = UW2_SI_ICON_Y + UW2_SI_ICON_DY * (int)r;
        out->num_x[i] = (int)(col + UW2_SI_NUM_X_ADD + UW2_SI_ICON_DX * j) * 8;
        out->num_y[i] = UW2_SI_NUM_Y + UW2_SI_ICON_DY * (int)r;
    }
    out->strip_x = (int)(col + UW2_SI_STRIP_X_ADD) * 8;
    out->strip_y = UW2_SI_STRIP_Y;
    out->strip_w = 8;
    out->strip_h = UW2_SI_STRIP_H;
    out->name_col = (int)UW2_SI_NAME_CENTRE;
    out->name_y = UW2_SI_Y_NAME;
    out->model_y = UW2_SI_Y_MODEL;
    out->captain_y = UW2_SI_Y_CAPTAIN;
    out->last_y = UW2_SI_Y_LASTNAME;
    out->guns_y = UW2_SI_Y_GUNS;
    out->gunsp_col = (int)(col + 10u);
    out->gunsp_y = UW2_SI_Y_GUNSP;
    out->mincrew_y = UW2_SI_Y_MINCREW;
    out->nav_y = UW2_SI_Y_NAV;
    out->look_y = UW2_SI_Y_LOOK;
    out->combat_y = UW2_SI_Y_COMBAT;
    out->load_y = UW2_SI_Y_LOAD;
    out->speed_y = UW2_SI_Y_SPEED;
    out->row_x = (int)(col + UW2_SI_ROW_X_ADD) * 8;
    for (i = 0; i < UW2_SI_ROWS; i++) {
        out->row_y[i] = UW2_SI_ROW_Y + UW2_SI_ROW_DY * (int)i;
        out->bar_x[i] = (int)(col + UW2_SI_BAR_COL_ADD);
        out->bar_y[i] = UW2_SI_BAR_Y + UW2_SI_ROW_DY * (int)i;
    }
}

void uw2_si_draw_planar4(uint8_t *canvas, int w, int h, const uint8_t *src,
                         int x0, int y0, int wbytes, int rows)
{
    if (canvas == NULL || src == NULL || wbytes <= 0 || rows <= 0) {
        return;
    }
    for (int row = 0; row < rows; row++) {
        for (int bx = 0; bx < wbytes; bx++) {
            const uint8_t *p = src + ((size_t)row * (size_t)wbytes +
                                      (size_t)bx) * 4u;

            for (int bit = 0; bit < 8; bit++) {
                const int px = x0 + bx * 8 + bit;
                const int py = y0 + row;
                unsigned v = 0;
                int plane;

                if (px < 0 || px >= w || py < 0 || py >= h) {
                    continue;
                }
                for (plane = 0; plane < 4; plane++) {
                    v |= (unsigned)((p[plane] >> (7 - bit)) & 1u) << plane;
                }
                canvas[(size_t)py * (size_t)w + (size_t)px] = (uint8_t)v;
            }
        }
    }
}

/* Long bar: `0x8F89(col, y)` — track and frame, `0x906A(col, y, %)` —
 * value. Sizes and colors come from the body (`notes/findings/port-screen.md` §17.3). */
void uw2_si_draw_bar(uint8_t *canvas, int w, int h, int col, int y,
                     unsigned percent, uint8_t red, uint8_t blue)
{
    const int x0 = col * 8 + 4;
    const int p = (int)u_min(100u, percent);

    if (canvas == NULL) {
        return;
    }
    /* 0x906(col+1, y, 13, 8, 5) — track background */
    for (int row = y; row < y + (int)UW2_SI_BAR_H; row++) {
        for (int x = (col + 1) * 8; x < (col + 1 + (int)UW2_SI_BAR_TRACK) * 8;
             x++) {
            if (x >= 0 && x < w && row >= 0 && row < h) {
                canvas[(size_t)row * (size_t)w + (size_t)x] =
                    (uint8_t)UW2_SI_BAR_INK;
            }
        }
    }
    /* 0x3BB5: two "light ends" — x0..x0+5 and x0+106..x0+111 */
    for (int row = y; row < y + (int)UW2_SI_BAR_H; row++) {
        for (int k = 0; k < UW2_SI_BAR_W; k++) {
            const int x = x0 + k;

            if (!(k < 6 || k > UW2_SI_BAR_W - 7)) {
                continue;
            }
            if (x >= 0 && x < w && row >= 0 && row < h) {
                canvas[(size_t)row * (size_t)w + (size_t)x] =
                    (uint8_t)UW2_SI_BAR_INK;
            }
        }
    }
    /* 0x38D4: outer frame in color 0 (x0..x0+111, y..y+7) and inner
     * (x0+5..x0+106, y+1..y+6) */
    for (int k = 0; k < UW2_SI_BAR_W; k++) {
        for (int which = 0; which < 2; which++) {
            const int x = x0 + k;
            const int yy = (which == 0) ? y : (y + (int)UW2_SI_BAR_H - 1);

            if (x >= 0 && x < w && yy >= 0 && yy < h) {
                canvas[(size_t)yy * (size_t)w + (size_t)x] = 0u;
            }
        }
    }
    for (int row = y; row < y + (int)UW2_SI_BAR_H; row++) {
        const int xs[2] = { x0, x0 + UW2_SI_BAR_W - 1 };

        for (int which = 0; which < 2; which++) {
            if (xs[which] >= 0 && xs[which] < w && row >= 0 && row < h) {
                canvas[(size_t)row * (size_t)w + (size_t)xs[which]] = 0u;
            }
        }
    }
    for (int k = 0; k <= UW2_SI_BAR_INNER_W - (int)UW2_SI_BAR_INNER_ADD; k++) {
        const int x = x0 + UW2_SI_BAR_INNER_ADD + k;

        for (int which = 0; which < 2; which++) {
            const int yy = (which == 0) ? (y + 1)
                                        : (y + (int)UW2_SI_BAR_H - 2);

            if (x >= 0 && x < w && yy >= 0 && yy < h) {
                canvas[(size_t)yy * (size_t)w + (size_t)x] = 0u;
            }
        }
    }
    for (int row = y + 1; row < y + (int)UW2_SI_BAR_H - 1; row++) {
        const int xs[2] = { x0 + UW2_SI_BAR_INNER_ADD,
                            x0 + UW2_SI_BAR_INNER_W };

        for (int which = 0; which < 2; which++) {
            if (xs[which] >= 0 && xs[which] < w && row >= 0 && row < h) {
                canvas[(size_t)row * (size_t)w + (size_t)xs[which]] = 0u;
            }
        }
    }
    /* 0x370A: lines in color 7 — top and left of the outer frame, bottom and right
     * of the inner one */
    for (int k = 0; k < UW2_SI_BAR_W; k++) {
        const int x = x0 + k;

        if (x >= 0 && x < w && y >= 0 && y < h) {
            canvas[(size_t)y * (size_t)w + (size_t)x] = 7u;
        }
    }
    for (int row = y; row < y + (int)UW2_SI_BAR_H; row++) {
        if (x0 >= 0 && x0 < w && row >= 0 && row < h) {
            canvas[(size_t)row * (size_t)w + (size_t)x0] = 7u;
        }
    }
    for (int k = 0; k <= UW2_SI_BAR_INNER_W - (int)UW2_SI_BAR_INNER_ADD; k++) {
        const int x = x0 + UW2_SI_BAR_INNER_ADD + k;
        const int yy = y + (int)UW2_SI_BAR_H - 2;

        if (x >= 0 && x < w && yy >= 0 && yy < h) {
            canvas[(size_t)yy * (size_t)w + (size_t)x] = 7u;
        }
    }
    for (int row = y + 1; row < y + (int)UW2_SI_BAR_H - 1; row++) {
        const int xx = x0 + UW2_SI_BAR_INNER_W;

        if (xx >= 0 && xx < w && row >= 0 && row < h) {
            canvas[(size_t)row * (size_t)w + (size_t)xx] = 7u;
        }
    }
    /* 0x906A: value — 0..100 pixels in red (color 2) from x0+6, the remainder
     * in blue (color 1) up to x0+105 */
    for (int row = y + 2; row <= y + (int)UW2_SI_BAR_H - 3; row++) {
        for (int k = 0; k < (int)UW2_SI_BAR_VALUE_W; k++) {
            const int x = x0 + UW2_SI_BAR_VALUE_X + k;
            uint8_t ink;

            if (x >= w || x < 0 || row < 0 || row >= h) {
                continue;
            }
            if (k < p) {
                ink = red;
            } else if (p < 100) {
                ink = blue;
            } else {
                continue;
            }
            canvas[(size_t)row * (size_t)w + (size_t)x] = ink;
        }
    }
}

/* Card string formatting: `%[-][w]s`, `%[-][w]d`, `%%`; everything else
 * (including color ESC codes) is copied as is. */
void uw2_si_fmt(char *out, size_t n, const char *tpl, const uw2_si_arg *args,
                unsigned nargs)
{
    size_t o = 0;
    unsigned used = 0;

    if (out == NULL || n == 0u) {
        return;
    }
    out[0] = '\0';
    if (tpl == NULL) {
        return;
    }
    for (const char *p = tpl; *p != '\0'; ) {
        int left = 0;
        int width = 0;
        int is_long = 0;
        char conv;

        if (*p != '%') {
            if (o + 1u < n) {
                out[o++] = *p;
            }
            p++;
            continue;
        }
        p++;
        if (*p == '%') {
            if (o + 1u < n) {
                out[o++] = '%';
            }
            p++;
            continue;
        }
        if (*p == '-') {
            left = 1;
            p++;
        }
        while (*p >= '0' && *p <= '9') {
            width = width * 10 + (int)(*p - '0');
            p++;
        }
        conv = *p;
        if (conv == '\0') {
            break;
        }
        p++;
        if (conv == 'l') {          /* `%ld` — long integer (journal, 384) */
            is_long = 1;
            conv = *p;
            if (conv == '\0') {
                break;
            }
            p++;
        }
        if (conv != 's' && conv != 'd' && conv != 'i' && conv != 'u') {
            continue;               /* not our form — skip */
        }
        {
            char tmp[40];
            size_t len;
            const uw2_si_arg *a = (used < nargs) ? &args[used] : NULL;

            used++;
            if (conv == 's') {
                const char *s = (a != NULL && a->is_str && a->sv != NULL)
                                    ? a->sv
                                    : "";
                size_t sl = strlen(s);

                len = 0;
                if (!left) {
                    for (int k = (int)sl; k < width; k++) {
                        if (len + 1u < sizeof tmp) {
                            tmp[len++] = ' ';
                        }
                    }
                }
                for (size_t k = 0; k < sl && len + 1u < sizeof tmp; k++) {
                    tmp[len++] = s[k];
                }
                if (left) {
                    for (int k = (int)sl; k < width; k++) {
                        if (len + 1u < sizeof tmp) {
                            tmp[len++] = ' ';
                        }
                    }
                }
            } else {
                int v = (a != NULL && !a->is_str) ? a->iv : 0;
                long lv = (is_long != 0)
                              ? ((a != NULL) ? ((a->is_long != 0) ? a->lv
                                                                  : (long)a->iv)
                                             : 0L)
                              : (long)v;
                char digits[24];
                size_t dl = 0;
                unsigned long uv = (lv < 0) ? (unsigned long)(-lv)
                                            : (unsigned long)lv;
                const int neg = (lv < 0) ? 1 : 0;

                do {
                    digits[dl++] = (char)('0' + (int)(uv % 10UL));
                    uv /= 10UL;
                } while (uv != 0UL && dl < sizeof digits);
                len = 0;
                if (neg != 0 && len + 1u < sizeof tmp) {
                    tmp[len++] = '-';
                }
                {
                    const int total = (int)dl + neg;

                    if (!left) {
                        for (int k = total; k < width; k++) {
                            if (len + 1u < sizeof tmp) {
                                tmp[len++] = ' ';
                            }
                        }
                    }
                    for (size_t k = dl; k > 0u; k--) {
                        if (len + 1u < sizeof tmp) {
                            tmp[len++] = digits[k - 1u];
                        }
                    }
                    if (left) {
                        for (int k = total; k < width; k++) {
                            if (len + 1u < sizeof tmp) {
                                tmp[len++] = ' ';
                            }
                        }
                    }
                }
            }
            for (size_t k = 0; k < len && o + 1u < n; k++) {
                out[o++] = tmp[k];
            }
        }
    }
    out[o] = '\0';
}

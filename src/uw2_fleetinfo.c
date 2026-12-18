/* uw2_fleetinfo.c - "Fleet Info" form: panel numbers and geometry.
 *
 * See the `uw2_fleetinfo.h` header; analysis — `notes/findings/port-screen.md` §16 and
 * research `JohanLi/.../game-details/fleet-info.md`.
 */
#include "uw2_fleetinfo.h"

#include <string.h>

static unsigned rd16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

void uw2_fi_position(const uint8_t *image, size_t image_size, unsigned index,
                     int *x, int *y)
{
    unsigned x8 = 0;
    unsigned y16 = 0;

    if (x != NULL) {
        *x = 0;
    }
    if (y != NULL) {
        *y = 0;
    }
    if (image == NULL || index >= UW2_FI_POSITIONS ||
        UW2_FI_POS_IMAGE + 2u * index + 1u >= image_size) {
        return;
    }
    x8 = image[UW2_FI_POS_IMAGE + 2u * index];
    y16 = image[UW2_FI_POS_IMAGE + 2u * index + 1u];
    /* research: sprite point = (8*x, 16*y) */
    if (x != NULL) {
        *x = (int)x8 * 8;
    }
    if (y != NULL) {
        *y = (int)y16 * 16;
    }
}

/* Ship speed on the panel (research: "The sailing score", `0x2283E`). */
static unsigned fi_speed(const uint8_t *prov, const uint8_t *model,
                         const uint8_t *captain, const uint8_t *wind_table,
                         unsigned direction, unsigned heading, unsigned crew,
                         unsigned power, unsigned type)
{
    unsigned nav_pct;
    unsigned load;
    unsigned nav_ratio;
    unsigned load_factor;
    unsigned wind;
    unsigned speed;
    unsigned nav_level = 0;
    unsigned sea = 0;
    unsigned diff;

    if (model == NULL || wind_table == NULL) {
        return 0;
    }
    nav_pct = prov[0x09];
    load = rd16(prov + 0x0A);
    if (captain != NULL) {
        nav_level = captain[0x1C];
        sea = captain[0x15];
    }
    /* navigation ratio = min(100, floor(nav% * crew / min crew)) */
    {
        const unsigned min_crew = model[0x05];

        nav_ratio = (min_crew > 0u) ? (nav_pct * crew) / min_crew : 100u;
        if (nav_ratio > 100u) {
            nav_ratio = 100u;
        }
    }
    /* load factor = min(150, 180 − min(180, floor(100 * load / capacity))) */
    {
        const unsigned cap = rd16(model + 0x06);
        unsigned k = (cap > 0u) ? (100u * load) / cap : 180u;

        if (k > 180u) {
            k = 180u;
        }
        load_factor = 180u - k;
        if (load_factor > 150u) {
            load_factor = 150u;
        }
    }
    /* wind = wind_table[|D − H| * 8 + type] */
    diff = (direction > heading) ? (direction - heading) : (heading - direction);
    wind = wind_table[diff * 8u + type];
    speed = ((nav_ratio * wind * power) / 100u) * load_factor / 100u;
    speed += (speed * nav_level) / 10u;
    if (speed > 30u) {
        speed = 30u;
    }
    speed = (speed * sea) / 75u;
    if (speed > 40u) {
        speed = 40u;
    }
    return speed;
}

int uw2_fi_read(const uw2_save *s, unsigned slot, unsigned hero, uw2_fi_info *out)
{
    const uint8_t *b;
    const uint8_t *fleet;
    const uint8_t *slots;
    unsigned fleet_id;
    unsigned guns_a[8];
    unsigned guns_b[8];

    if (s == NULL || out == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS) {
        return 0;
    }
    memset(out, 0, sizeof *out);
    out->durability = 0xFFFFu;
    b = s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
    fleet_id = b[UW2_SAVE_OFS_SAILORS + (size_t)hero * UW2_SAVE_SAILOR_SIZE +
                 UW2_SAVE_SAILOR_FLEET];
    if (fleet_id >= UW2_SAVE_FLEETS) {
        return 1;                       /* no fleet — "You have no ship." */
    }
    fleet = b + UW2_SAVE_OFS_FLEETS + (size_t)fleet_id * UW2_SAVE_FLEET_SIZE;
    out->commodore = fleet[0x2A];
    slots = fleet + UW2_SAVE_FLEET_SHIPS;
    /* Commodore: sailor record `0x5952` (`DS:0x143A + 0x2A*n` = slot
 * `+0x0612 + 0x2A*n`). From it — name/surname, levels `+0x1C`/`+0x1D` and
 * word `+0x12` (KAO record number for the portrait). */
    if (out->commodore < UW2_SAVE_SAILORS) {
        const uint8_t *sp = b + UW2_SAVE_OFS_SAILORS +
                            (size_t)out->commodore * UW2_SAVE_SAILOR_SIZE;

        out->has_commodore = 1;
        /* name — `+0`, surname — `+9`, 9 bytes each (research `sailors.md`) */
        for (unsigned k = 0; k + 1u < sizeof out->comm_first && k < 9u &&
                             sp[k] != 0u; k++) {
            out->comm_first[k] = (char)sp[k];
        }
        for (unsigned k = 0; k + 1u < sizeof out->comm_last && k < 9u &&
                             sp[9u + k] != 0u; k++) {
            out->comm_last[k] = (char)sp[9u + k];
        }
        out->portrait = rd16(sp + 0x12);
        out->portrait_special = ((sp[0x13] & 0xC0u) != 0u) ? 1u : 0u;
        out->nav_level = sp[0x1C];
        out->battle_level = sp[0x1D];
    }
    /* image tables for "Battles" — unavailable through saving: the gun
 * factors are passed by the caller (see uw2_fi_battles) */
    memset(guns_a, 0, sizeof guns_a);
    memset(guns_b, 0, sizeof guns_b);
    for (unsigned i = 0; i < UW2_SAVE_FLEET_SHIPS_N; i++) {
        const uint8_t *sl = slots + (size_t)i * UW2_SAVE_SHIP_SLOT;

        if ((sl[UW2_SAVE_SHIP_STATUS] & UW2_SAVE_SHIP_ON_MASK) != UW2_SAVE_SHIP_ON) {
            continue;
        }
        out->slot[out->ships] = i;
        {
            const unsigned inst = sl[UW2_SAVE_SHIP_INSTANCE];
            const size_t at = UW2_SAVE_OFS_SHIPINST +
                              (size_t)inst * UW2_SAVE_SHIPINST_SIZE;

            out->type[out->ships] =
                (at + 0x11u < UW2_SAVE_SLOT_SIZE) ? b[at + 0x11u] : 0u;
        }
        out->crew += rd16(sl + 0x00);
        out->guns += sl[0x06];
        if (sl[0x02] < out->durability) {
            out->durability = (unsigned)sl[0x02];
        }
        out->ships++;
    }
    if (out->ships == 0u) {
        out->durability = 0u;
    }
    return 1;
}

/* "Battles" by the research formula: image tables `0x36F5E`/`0x36F6E` are needed. */
unsigned uw2_fi_battles(const uw2_save *s, unsigned slot, unsigned hero,
                        const uint8_t *image, size_t image_size)
{
    const uint8_t *b;
    const uint8_t *fleet;
    const uint8_t *slots;
    unsigned fleet_id;
    unsigned total = 0;

    if (s == NULL || s->data == NULL || image == NULL ||
        UW2_FI_GUNA_IMAGE + 8u > image_size || UW2_FI_GUNB_IMAGE + 8u > image_size) {
        return 0;
    }
    b = s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
    fleet_id = b[UW2_SAVE_OFS_SAILORS + (size_t)hero * UW2_SAVE_SAILOR_SIZE +
                 UW2_SAVE_SAILOR_FLEET];
    if (fleet_id >= UW2_SAVE_FLEETS) {
        return 0;
    }
    fleet = b + UW2_SAVE_OFS_FLEETS + (size_t)fleet_id * UW2_SAVE_FLEET_SIZE;
    slots = fleet + UW2_SAVE_FLEET_SHIPS;
    for (unsigned i = 0; i < UW2_SAVE_FLEET_SHIPS_N; i++) {
        const uint8_t *sl = slots + (size_t)i * UW2_SAVE_SHIP_SLOT;
        const uint8_t *prov;
        unsigned crew;
        unsigned available;
        unsigned guns;
        unsigned gtype;
        unsigned factor;
        unsigned L;
        unsigned N;

        if ((sl[UW2_SAVE_SHIP_STATUS] & UW2_SAVE_SHIP_ON_MASK) != UW2_SAVE_SHIP_ON) {
            continue;
        }
        prov = b + UW2_SAVE_OFS_PROVISIONS + (size_t)i * UW2_SAVE_PROVISION_SIZE;
        crew = rd16(sl + 0x00);
        L = prov[0x08];
        N = prov[0x09];
        if (L + N >= 100u) {
            available = 0;
        } else {
            available = (crew * (100u - L - N)) / 100u;
        }
        if (available > 300u) {
            available = 300u;
        }
        guns = sl[0x06];
        gtype = (unsigned)(sl[UW2_SAVE_SHIP_STATUS] & 0x07u);
        factor = 2u * image[UW2_FI_GUNA_IMAGE + gtype] +
                 image[UW2_FI_GUNB_IMAGE + gtype];
        total += 2u * (unsigned)sl[0x02] + available;
        if (guns > 0u) {
            const unsigned use = (guns < available) ? guns : available;

            total += (use * factor) / 10u;
        }
    }
    return total;
}

/* "Tacking" and "Power" — for the ship with the lowest speed (research). */
void uw2_fi_fill_speed(uw2_fi_info *out, const uw2_save *s, unsigned slot,
                       unsigned hero, const uint8_t *image, size_t image_size)
{
    const uint8_t *b;
    const uint8_t *fleet;
    const uint8_t *slots;
    const uint8_t *wind;
    const uint8_t *sailors;
    unsigned fleet_id;
    unsigned direction;
    unsigned heading;
    unsigned best = 0xFFFFu;

    if (out == NULL || s == NULL || s->data == NULL || image == NULL ||
        UW2_FI_WIND_IMAGE + 160u > image_size) {
        return;
    }
    b = s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
    sailors = b + UW2_SAVE_OFS_SAILORS;
    fleet_id = sailors[(size_t)hero * UW2_SAVE_SAILOR_SIZE + UW2_SAVE_SAILOR_FLEET];
    if (fleet_id >= UW2_SAVE_FLEETS) {
        return;
    }
    fleet = b + UW2_SAVE_OFS_FLEETS + (size_t)fleet_id * UW2_SAVE_FLEET_SIZE;
    slots = fleet + UW2_SAVE_FLEET_SHIPS;
    wind = image + UW2_FI_WIND_IMAGE;
    direction = ((unsigned)b[0x0D] >> 3) & 0x07u;   /* bits 3..5 of byte +0x0D */
    heading = fleet[0x1A];
    for (unsigned k = 0; k < out->ships; k++) {
        const unsigned i = out->slot[k];
        const uint8_t *sl = slots + (size_t)i * UW2_SAVE_SHIP_SLOT;
        const uint8_t *prov = b + UW2_SAVE_OFS_PROVISIONS +
                              (size_t)i * UW2_SAVE_PROVISION_SIZE;
        const uint8_t *model = b + UW2_SAVE_OFS_MODEL +
                               (size_t)out->type[k] * UW2_SAVE_MODEL_SIZE;
        const unsigned captain = prov[0x1B];
        const uint8_t *sailor = NULL;
        unsigned sp;

        if (captain < UW2_SAVE_SAILORS && (captain & 0x80u) == 0u) {
            sailor = sailors + (size_t)captain * UW2_SAVE_SAILOR_SIZE;
        }
        sp = fi_speed(prov, model, sailor, wind, direction, heading,
                      rd16(sl + 0x00), sl[0x05], out->type[k]);
        out->speed[k] = sp;
        if (sp < best) {
            best = sp;
            out->slowest = i;
            out->tacking = sl[0x04];
            out->power = sl[0x05];
        }
    }
}

void uw2_fi_draw_sea(uint8_t *canvas, int w, int h, const uint8_t *sea_rec,
                     size_t sea_size)
{
    const uint8_t *tile;

    if (canvas == NULL || sea_rec == NULL ||
        UW2_FI_SEA_TILE_OFF + 16u * 16u > sea_size) {
        return;
    }
    /* 16x16 planar tile: byte = plane*32 + row*2 + (px>>3) */
    tile = sea_rec + UW2_FI_SEA_TILE_OFF;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            const int cx = x % 16;
            const int cy = y % 16;
            unsigned v = 0;

            for (unsigned p = 0; p < 4u; p++) {
                const uint8_t byte = tile[p * 32u + (unsigned)cy * 2u +
                                          ((unsigned)cx >> 3)];

                v = (v << 1) | (((unsigned)byte >> (7 - (cx & 7))) & 1u);
            }
            canvas[(size_t)y * (size_t)w + (size_t)x] = (uint8_t)v;
        }
    }
}

/* Panel border: colors 13, 14, 10, 0 with inset 1..4 (research `0x225A4`). */
static void fi_hline(uint8_t *canvas, int w, int y, int x0, int x1, uint8_t col)
{
    for (int x = x0; x <= x1; x++) {
        if (x >= 0 && x < w && y >= 0 && y < 400) {
            canvas[(size_t)y * (size_t)w + (size_t)x] = col;
        }
    }
}

int uw2_fi_draw_panel(uint8_t *canvas, int w, int h, int no_ships)
{
    static const uint8_t outline[4] = { 13u, 14u, 10u, 0u };
    const int y0 = (int)UW2_FI_PANEL_Y;

    if (canvas == NULL || w <= 0 || h <= 0) {
        return 0;
    }
    (void)no_ships;
    for (int i = 0; i < (int)UW2_FI_PANEL_H; i++) {
        fi_hline(canvas, w, y0 + i, 0, w - 1, 0u);
    }
    for (unsigned k = 0; k < 4u; k++) {
        const uint8_t col = outline[k];
        const int inset = (int)k;

        fi_hline(canvas, w, y0 + inset, 0, w - 1, col);
        fi_hline(canvas, w, y0 + (int)UW2_FI_PANEL_H - 1 - inset, 0, w - 1, col);
        for (int y = y0 + inset; y < y0 + (int)UW2_FI_PANEL_H - inset; y++) {
            if (y >= 0 && y < h) {
                canvas[(size_t)y * (size_t)w + (size_t)inset] = col;
                canvas[(size_t)y * (size_t)w + (size_t)(w - 1 - inset)] = col;
            }
        }
    }
    /* left part x 5..255, y 309..394 in color 8 */
    for (int y = y0 + 5; y <= y0 + 90 && y < h; y++) {
        for (int x = 5; x <= 255 && x < w; x++) {
            canvas[(size_t)y * (size_t)w + (size_t)x] = (uint8_t)UW2_FI_LEFT_INK;
        }
    }
    return 1;
}

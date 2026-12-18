/* uw2_crewlist.c - ship list (`0x1E5F6`) and Assign Crew panel
 * (`0x1F297`): data, fractions, and hit rectangles.
 *
 * See the header `uw2_crewlist.h`; analysis in `notes/findings/port-screen.md` §20.
 */
#include "uw2_crewlist.h"

#include <string.h>

static unsigned rd16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static unsigned u_min(unsigned a, unsigned b)
{
    return (a < b) ? a : b;
}

static void copy_name(char *dst, size_t n, const uint8_t *src)
{
    size_t i = 0;

    if (dst == NULL || n == 0u) {
        return;
    }
    for (; i + 1u < n && i < UW2_SAVE_SHIP_NAME_LEN && src[i] != 0u; i++) {
        dst[i] = (char)src[i];
    }
    dst[i] = '\0';
}

/* Speed without wind and heading — `0xFC4:0xC0DC` = image `0x1BD1C` (the same as in
 * the Ship Info card: wind `DS:0x08DA + TYPE`, navigation fraction, cargo
 * multiplier, NavLevel/Seamanship). Here it is needed only for `Spd`, so
 * we compute it by the same rules (`uw2_si_read` requires the card for that). */
static unsigned cl_speed_s(const uint8_t *sl, const uint8_t *prov,
                           const uint8_t *model, const uint8_t *sailor,
                           const uint8_t *wind_table, unsigned type)
{
    const unsigned power = sl[0x05];
    const unsigned crew = rd16(sl);
    const unsigned min_crew = model[0x05];
    const unsigned capacity = rd16(model + 0x06);
    const unsigned load = rd16(prov + 0x0A);
    const unsigned wind = wind_table[type];
    unsigned f;
    unsigned ratio;
    unsigned v;
    unsigned lf;
    unsigned lvl;
    unsigned sea;

    f = (power * wind * 4u) / 150u;
    if (min_crew == 0u) {
        ratio = 100u;
    } else {
        ratio = u_min(100u, (prov[0x09] * crew) / min_crew);
    }
    v = (f * ratio) / 100u;
    if (capacity == 0u) {
        lf = 150u;
    } else {
        const unsigned k = (100u * load) / capacity;
        const unsigned d = (unsigned)((180u - k) & 0xFFFFu);

        lf = (d < 150u) ? d : 150u;
    }
    v = (v * lf) / 100u;
    lvl = (sailor != NULL) ? sailor[0x1C] : 0u;
    lvl = u_min(30u, v + (v * lvl) / 10u);
    sea = (sailor != NULL) ? sailor[0x15] : 0u;
    return u_min(40u, (lvl * sea) / 75u);
}

int uw2_cl_read(const uw2_save *s, unsigned slot, unsigned hero,
                const uint8_t *image, size_t image_size, uw2_cl_list *out)
{
    const uint8_t *b;
    const uint8_t *fl;
    const uint8_t *wind_table = NULL;
    unsigned fleet;
    unsigned i;

    if (s == NULL || out == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS) {
        return 0;
    }
    memset(out, 0, sizeof *out);
    b = s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
    fleet = b[UW2_SAVE_OFS_SAILORS + (size_t)hero * 0x2Au + UW2_SAVE_SAILOR_FLEET];
    if (fleet >= UW2_SAVE_FLEETS) {
        return 0;
    }
    fl = b + UW2_SAVE_OFS_FLEETS + (size_t)fleet * UW2_SAVE_FLEET_SIZE;
    if (image != NULL && UW2_CL_DS_OFFSET + 0x08DAu + 25u <= image_size) {
        wind_table = image + UW2_CL_DS_OFFSET + 0x08DAu;
    }
    for (i = 0; i < UW2_SAVE_FLEET_SHIPS_N; i++) {
        const uint8_t *sl = fl + UW2_SAVE_FLEET_SHIPS +
                            (size_t)i * UW2_SAVE_SHIP_SLOT;
        const uint8_t *prov = b + UW2_SAVE_OFS_PROVISIONS +
                              (size_t)i * UW2_SAVE_PROVISION_SIZE;
        uw2_cl_row *r;

        if ((sl[UW2_SAVE_SHIP_STATUS] & UW2_SAVE_SHIP_ON_MASK) != UW2_SAVE_SHIP_ON) {
            continue;
        }
        r = &out->row[out->rows];
        memset(r, 0, sizeof *r);
        r->slot = i;
        r->instance = sl[UW2_SAVE_SHIP_INSTANCE];
        if (UW2_SAVE_OFS_SHIPINST + (size_t)r->instance * UW2_SAVE_SHIPINST_SIZE +
                UW2_SAVE_SHIPINST_SIZE <= UW2_SAVE_SLOT_SIZE) {
            const uint8_t *inst = b + UW2_SAVE_OFS_SHIPINST +
                                  (size_t)r->instance * UW2_SAVE_SHIPINST_SIZE;

            copy_name(r->name, sizeof r->name, inst);
            out->row[out->rows].instance = r->instance;
            r->scrapped = ((prov[0x1B] & 0x80u) != 0u) ? 1 : 0;
            r->crew = rd16(sl);
            r->nav_pct = prov[0x09];
            r->look_pct = prov[0x08];
            r->nav = (r->nav_pct * r->crew) / 100u;
            r->look = (r->look_pct * r->crew) / 100u;
            r->combat = (r->crew >= r->nav + r->look) ? (r->crew - r->nav - r->look)
                                                      : 0u;
            /* cargo + guns + crew (`0x5ADF`) and model capacity (`+6`) */
            {
                const unsigned type = inst[0x11];
                const uint8_t *model = b + UW2_SAVE_OFS_MODEL +
                                       (size_t)type * UW2_SAVE_MODEL_SIZE;
                unsigned cargo;
                unsigned cap;
                unsigned k;

                if (type >= 25u) {
                    model = NULL;
                }
                cargo = rd16(prov) / 10u + rd16(prov + 2) / 10u +
                        rd16(prov + 4) + rd16(prov + 6);
                for (k = 0; k < 5u; k++) {
                    if (prov[0x16 + k] != 0xFFu) {
                        cargo += rd16(prov + 0x0C + 2u * k);
                    }
                }
                cap = (model != NULL) ? rd16(model + 0x06) : 0u;
                r->load_pct = (cap > 0u)
                                  ? u_min(100u, (100u * (cargo + sl[6] + r->crew)) /
                                                    cap)
                                  : 0u;
                /* Spd = (S + 1) / 2 — `0xFC4:0xC0DC` */
                if (model != NULL && wind_table != NULL) {
                    const unsigned cap_i = prov[0x1B];
                    const uint8_t *sailor = NULL;
                    unsigned ss;

                    if (cap_i < UW2_SAVE_SAILORS && (cap_i & 0x80u) == 0u) {
                        sailor = b + UW2_SAVE_OFS_SAILORS +
                                 (size_t)cap_i * 0x2Au;
                    }
                    ss = cl_speed_s(sl, prov, model, sailor, wind_table, type);
                    r->speed = (ss + 1u) / 2u;
                }
            }
        }
        out->rows++;
    }
    out->valid = 1;
    return 1;
}

unsigned uw2_cl_height(unsigned rows)
{
    return (rows + UW2_CL_HEIGHT_EXTRA) * UW2_CL_ROW_H;
}

void uw2_ac_shares(const uw2_save *s, unsigned slot, unsigned ship,
                   uint8_t shares[3])
{
    const uint8_t *b;

    if (shares == NULL) {
        return;
    }
    shares[0] = 0;
    shares[1] = 0;
    shares[2] = 100;
    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS ||
        ship >= UW2_SAVE_FLEET_SHIPS_N) {
        return;
    }
    b = s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
    {
        const uint8_t *prov = b + UW2_SAVE_OFS_PROVISIONS +
                              (size_t)ship * UW2_SAVE_PROVISION_SIZE;

        shares[0] = prov[0x09];                  /* navigation % */
        shares[1] = prov[0x08];                  /* lookouts % */
        shares[2] = (uint8_t)((prov[0x08] + prov[0x09] < 100u)
                                  ? (100u - prov[0x08] - prov[0x09])
                                  : 0u);
    }
}

void uw2_ac_adjust(uint8_t shares[3], int cell)
{
    if (shares == NULL || cell < 0) {
        return;
    }
    if ((cell & 1) != 0) {
        /* right arrow: a++; b--, and if b = 0 — c-- */
        if (shares[0] < UW2_AC_SHARE_MAX) {
            shares[0]++;
            if (shares[1] != 0u) {
                shares[1]--;
            } else if (shares[2] != 0u) {
                shares[2]--;
            }
        }
    } else {
        /* left arrow: a--; b++ */
        if (shares[0] != 0u) {
            shares[0]--;
            shares[1]++;
        }
    }
}

unsigned uw2_ac_hitboxes(int out[][4])
{
    unsigned n = 0;

    if (out == NULL) {
        return 0;
    }
    for (int r = 0; r < (int)UW2_AC_ROWS; r++) {
        for (int a = 0; a < 2; a++) {
            const int col = (int)UW2_AC_MARGIN_COL + (a + 1) * 11;

            out[n][0] = col * 8;                        /* x1 */
            out[n][1] = ((int)UW2_AC_MARGIN_COL + a * 11) * 8 + UW2_AC_CELL_X2_ADD;
            out[n][2] = (r << 5) + UW2_AC_ROW_Y0;       /* y1 */
            out[n][3] = (r + 8) << 5;                   /* y2 */
            n++;
        }
    }
    /* the panel itself: `mov word [bx+…], 0x198/0x270/0xE0/0x160` */
    out[n][0] = 0x198;
    out[n][1] = 0x270;
    out[n][2] = 0x0E0;
    out[n][3] = 0x160;
    n++;
    return n;
}

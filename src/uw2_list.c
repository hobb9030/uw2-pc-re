/* uw2_list.c - generic list `0x15544(type, count)`: type table and geometry.
 *
 * See the header `uw2_list.h`; analysis in `notes/findings/port-screen.md` §23.
 */
#include "uw2_list.h"

#include <stdio.h>
#include <string.h>

/* Type table `DS:0x122C` (21 records of 10 bytes, types 0..20) — FALLBACK
 * COPY in case the image is absent. Checked by a gate against the image bytes.
 * CORRECTION §25.1: 21 records, not 20 — type 20 "Region" (item shop
 * list, 61, 112, 15 columns, 8 rows); after that other data begins. */
static const uint16_t lst_table[UW2_LST_TYPES][5] = {
    { 59,  32, 17, 10, 0 }, { 54,  32, 22, 10, 0 }, { 59, 112, 17, 10, 0 },
    { 58, 120, 18, 10, 0 }, { 52, 112, 24, 10, 0 }, { 60, 120, 16, 10, 0 },
    { 58,  32, 18, 10, 0 }, { 49, 112, 27, 10, 0 }, { 63, 208, 12,  8, 0 },
    { 45, 176, 31, 10, 0 }, { 55,  64, 20, 10, 0 }, { 49, 112, 27, 10, 0 },
    { 58, 120, 18, 10, 0 }, { 53, 112, 19, 10, 0 }, { 58,  64, 18, 10, 0 },
    { 69, 128,  7,  6, 0 }, { 64, 128, 12, 10, 0 }, { 62, 128, 14, 10, 0 },
    { 50, 112, 26, 10, 0 }, { 71, 112,  5, 10, 0 }, { 61, 112, 15,  8, 0 }
};

static unsigned rd16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static unsigned u_min(unsigned a, unsigned b)
{
    return (a < b) ? a : b;
}

/* Fill in geometry from the `DS:0x122C` record (v0, v1, v2, v3, v4). */
static int lst_geom_fill(unsigned type, unsigned count, const unsigned v[5],
                         uw2_lst_geom *out)
{
    const unsigned t = type & UW2_LST_TYPE_MASK;

    if (out == NULL || t >= UW2_LST_TYPES) {
        return 0;
    }
    memset(out, 0, sizeof *out);
    out->type = t;
    out->map_result = (type & UW2_LST_FLAG_MAP) != 0u;
    out->redraw = (type & UW2_LST_FLAG_REDRAW) != 0u;
    out->v0 = v[0];
    out->v1 = v[1];
    out->width_cols = v[2];
    out->max_rows = v[3];
    out->scroll = v[4];
    /* `0x15598`: `0x4B54(max_rows, count)` → `[0xA560]` */
    out->rows = u_min(out->max_rows, count);
    out->col = v[0] + 1u;                  /* `(v0 + 1) << 3` — X1 of rows */
    out->y = v[1] + UW2_LST_Y_ADD;         /* `add di,0x20` */
    /* `0x155A9`..`0x155C7`: if scroll + rows > count → scroll = count − rows */
    out->first_row = v[4];
    if (v[4] + out->rows > count) {
        out->first_row = (count > out->rows) ? (count - out->rows) : 0u;
    }
    out->field_col = (int)v[0] - (int)UW2_LST_FIELD_DX;
    out->field_y = (int)v[1];
    out->field_w = (int)v[2] + (int)UW2_LST_FIELD_W_ADD;
    out->field_h = (int)(UW2_LST_ROW_H * v[3] + UW2_LST_H_ADD);
    out->text_col = v[0] + 1u;                     /* `[0x87F8]` */
    out->text_right = v[0] + v[2] + UW2_LST_TEXT_RIGHT_ADD;   /* `[0x87FA]` */
    return 1;
}

int uw2_lst_geom_get(unsigned type, unsigned count, const uint8_t *image,
                     size_t image_size, uw2_lst_geom *out)
{
    const unsigned t = type & UW2_LST_TYPE_MASK;
    unsigned v[5];
    unsigned i;

    if (out == NULL || t >= UW2_LST_TYPES) {
        return 0;
    }
    if (image != NULL &&
        UW2_LST_DS_OFFSET + (size_t)UW2_LST_DS_TABLE +
                (size_t)UW2_LST_ENTRY * UW2_LST_TYPES <= image_size) {
        const uint8_t *p = image + UW2_LST_DS_OFFSET + UW2_LST_DS_TABLE +
                           (size_t)t * UW2_LST_ENTRY;

        for (i = 0; i < 5u; i++) {
            v[i] = rd16(p + 2u * i);
        }
    } else {
        for (i = 0; i < 5u; i++) {
            v[i] = lst_table[t][i];
        }
    }
    return lst_geom_fill(type, count, v, out);
}

/* --- live type table `DS:0x122C` -------------------------------------- */

void uw2_lst_live_init(uw2_lst_live *t, const uint8_t *image,
                       size_t image_size)
{
    unsigned i;
    unsigned k;

    if (t == NULL) {
        return;
    }
    memset(t, 0, sizeof *t);
    for (i = 0; i < UW2_LST_TYPES; i++) {
        for (k = 0; k < 5u; k++) {
            t->v[i][k] = (uint16_t)lst_table[i][k];
        }
    }
    if (image != NULL &&
        UW2_LST_DS_OFFSET + (size_t)UW2_LST_DS_TABLE +
                (size_t)UW2_LST_ENTRY * UW2_LST_TYPES <= image_size) {
        const uint8_t *p = image + UW2_LST_DS_OFFSET + UW2_LST_DS_TABLE;

        for (i = 0; i < UW2_LST_TYPES; i++) {
            for (k = 0; k < 5u; k++) {
                t->v[i][k] = (uint16_t)rd16(p + (size_t)i * UW2_LST_ENTRY +
                                            2u * k);
            }
        }
    }
}

int uw2_lst_live_geom(const uw2_lst_live *t, unsigned type, unsigned count,
                      uw2_lst_geom *out)
{
    const unsigned ty = type & UW2_LST_TYPE_MASK;
    unsigned v[5];
    unsigned k;

    if (t == NULL || out == NULL || ty >= UW2_LST_TYPES) {
        return 0;
    }
    for (k = 0; k < 5u; k++) {
        v[k] = t->v[ty][k];
    }
    return lst_geom_fill(type, count, v, out);
}

int uw2_lst_live_move(uw2_lst_live *t, unsigned type, unsigned col, unsigned y)
{
    const unsigned ty = type & UW2_LST_TYPE_MASK;

    if (t == NULL || ty >= UW2_LST_TYPES) {
        return 0;
    }
    if (t->v[ty][0] == (uint16_t)col && t->v[ty][1] == (uint16_t)y) {
        return 0;
    }
    t->v[ty][0] = (uint16_t)col;             /* `15066: add [bx+0x122C], ax` */
    t->v[ty][1] = (uint16_t)y;               /* `1506A: add [bx+0x122E], di` */
    return 1;
}

int uw2_lst_live_scroll(uw2_lst_live *t, unsigned type, unsigned scroll)
{
    const unsigned ty = type & UW2_LST_TYPE_MASK;

    if (t == NULL || ty >= UW2_LST_TYPES) {
        return 0;
    }
    if (t->v[ty][4] == (uint16_t)scroll) {
        return 0;
    }
    t->v[ty][4] = (uint16_t)scroll;          /* `15378: mov [bx+0x1234], ax`  */
    return 1;
}

/* --- list rows -------------------------------------------------------- */
static const uint8_t *lst_slot(const uw2_save *s, unsigned slot)
{
    return s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
}

/* Protagonist's fleet: `0xFC4:0x12ACA` and the whole `0x59AC`/`0x598C` family work with
 * the ACTIVE fleet, that is, the fleet of the hero from the slot header. */
static const uint8_t *lst_fleet(const uw2_save *s, unsigned slot)
{
    const uint8_t *b;
    unsigned hero = 0;
    unsigned fleet;

    if (!uw2_save_protagonist(s, slot, &hero)) {
        return NULL;
    }
    b = lst_slot(s, slot);
    fleet = b[UW2_SAVE_OFS_SAILORS + (size_t)hero * UW2_SAVE_SAILOR_SIZE +
              UW2_SAVE_SAILOR_FLEET];
    if (fleet >= UW2_SAVE_FLEETS) {
        return NULL;
    }
    return b + UW2_SAVE_OFS_FLEETS + (size_t)fleet * UW2_SAVE_FLEET_SIZE;
}

static const uint8_t *lst_prov(const uint8_t *b, unsigned ship)
{
    return b + UW2_SAVE_OFS_PROVISIONS + (size_t)ship * UW2_SAVE_PROVISION_SIZE;
}

static const uint8_t *lst_inst(const uint8_t *b, unsigned inst)
{
    if (inst >= 0xFFu ||
        (size_t)(UW2_SAVE_OFS_SHIPINST + (size_t)inst * UW2_SAVE_SHIPINST_SIZE +
                 UW2_SAVE_SHIPINST_SIZE) > UW2_SAVE_SLOT_SIZE) {
        return NULL;
    }
    return b + UW2_SAVE_OFS_SHIPINST + (size_t)inst * UW2_SAVE_SHIPINST_SIZE;
}

static const uint8_t *lst_sailor(const uint8_t *b, unsigned who)
{
    if (who >= UW2_SAVE_SAILORS) {
        return NULL;
    }
    return b + UW2_SAVE_OFS_SAILORS + (size_t)who * UW2_SAVE_SAILOR_SIZE;
}

static unsigned lst_u16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

/* Ship instance name (`0x59CE(al)` = `DS:0x5624 + 0x18·al` = slot
 * `+0x47FC`, name at the start of the record, up to 9 bytes — as for type 0). */
static const char *lst_inst_name(const uint8_t *inst, char *out, size_t out_n)
{
    size_t n = 0;

    if (out == NULL || out_n == 0u) {
        return "";
    }
    while (inst != NULL && n + 1u < out_n && n < 9u && inst[n] != 0u) {
        out[n] = (char)inst[n];
        n++;
    }
    out[n] = '\0';
    return out;
}

/* Port name (`0x59EE(al)` = `DS:0x5D68 + 0x14·al` = slot `+0x4F40`, name at +4). */
static const char *lst_port_name(const uint8_t *b, unsigned port)
{
    if (port >= 130u) {
        return NULL;
    }
    return (const char *)(b + UW2_SAVE_OFS_PORTS +
                          (size_t)port * UW2_SAVE_PORT_SIZE +
                          UW2_LST_PORT_NAME);
}

/* Ship load `0x5A8A(al)`: food/10 + timber + cannonballs + water/10 + goods
 * (`provisions` of the slot at `+0x423E + 0x1E·n`). Verified by the code:
 * `05AAB idiv 0xA` (food), `05AAE add [si+6]`, `05AB6 add [si+2]/10` (water),
 * `05AC9..05AD5` — five goods `+0x16+k != 0xFF`. */
static unsigned lst_load(const uint8_t *b, unsigned ship)
{
    const uint8_t *p = lst_prov(b, ship);
    unsigned load = lst_u16(p + 2u) / 10u;          /* food */
    unsigned k;

    load += lst_u16(p + 4u);                        /* timber */
    load += lst_u16(p + 6u);                        /* cannonballs */
    load += lst_u16(p) / 10u;                       /* water */
    for (k = 0; k < 5u; k++) {
        if (p[0x16 + k] != 0xFFu) {
            load += lst_u16(p + 0x0C + 2u * k);
        }
    }
    return load;
}

/* String from the image by DS offset (or fallback text). */
static const char *lst_ds(const uint8_t *image, size_t image_size, uint16_t ds,
                          const char *fallback)
{
    if (image != NULL && UW2_LST_DS_OFFSET + (size_t)ds < image_size) {
        return (const char *)(image + UW2_LST_DS_OFFSET + ds);
    }
    return fallback;
}

/* Name from the pointer-word table `DS:0x92A` (goods) / `DS:0xA1E`
 * (duties). */
static const char *lst_name_of(const uint8_t *image, size_t image_size,
                               uint16_t table, unsigned idx)
{
    const size_t at = UW2_LST_DS_OFFSET + (size_t)table + 2u * (size_t)idx;

    if (image == NULL || UW2_LST_DS_OFFSET + (size_t)table + 2u * (size_t)idx +
                             2u > image_size) {
        return NULL;
    }
    return lst_ds(image, image_size,
                  (uint16_t)((unsigned)image[at] | ((unsigned)image[at + 1] << 8)),
                  "?");
}

/* --- Wages (`0x20AC9`) ---------------------------------------------------- */
static int lst_roster_index(const uint8_t *b, unsigned sailor)
{
    for (unsigned i = 0; i < 30u; i++) {
        if (b[UW2_WG_OFS_ROSTER + i] == (uint8_t)sailor) {
            return (int)i;
        }
    }
    return -1;
}

unsigned uw2_wg_ask(const uw2_save *s, unsigned slot, unsigned sailor,
                    unsigned spokesman, unsigned *wage)
{
    const uint8_t *b;
    const uint8_t *sa;
    int ri;

    if (wage != NULL) {
        *wage = 0;
    }
    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS) {
        return 0;
    }
    b = lst_slot(s, slot);
    sa = lst_sailor(b, sailor);
    if (sa == NULL) {
        return 0;
    }
    /* `0x20ADA`: the crewman is sought in the roster; if not found, the index stays 0 */
    ri = lst_roster_index(b, sailor);
    if (ri < 0) {
        ri = 0;
    }
    /* `0x20B03`: loyalty >= 80 → 220, the pay is not changed */
    if (sa[UW2_WG_LOYALTY] >= UW2_WG_LOYALTY_MIN) {
        return UW2_WG_E_NO_WORRY;
    }
    if (wage != NULL) {
        *wage = (unsigned)b[UW2_WG_OFS_WAGES + (size_t)ri] * UW2_WG_WAGE_SCALE;
    }
    /* `0x20B38`: the crewman is the herald himself (`0x8F3F`) → 221, otherwise 222 with the name */
    return (sailor == spokesman) ? UW2_WG_E_OWN : UW2_WG_E_OTHER;
}

unsigned uw2_wg_offer(uw2_save *s, unsigned slot, unsigned sailor,
                      unsigned new_wage)
{
    uint8_t *b;
    uint8_t *sa;
    int ri;
    unsigned old;

    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS ||
        sailor >= UW2_SAVE_SAILORS) {
        return 0;
    }
    b = s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
    sa = b + UW2_SAVE_OFS_SAILORS + (size_t)sailor * UW2_SAVE_SAILOR_SIZE;
    ri = lst_roster_index(b, sailor);
    if (ri < 0) {
        ri = 0;
    }
    old = (unsigned)b[UW2_WG_OFS_WAGES + (size_t)ri] * UW2_WG_WAGE_SCALE;
    /* `0x20B9C: cmp di,si; jbe` — pay below the current one → 224, change nothing */
    if (new_wage < old) {
        return UW2_WG_E_LOW;
    }
    /* `0x20BC5`: loyalty += (new − old)/5, not above 100 */
    {
        unsigned loy = (unsigned)sa[UW2_WG_LOYALTY] +
                       (new_wage - old) / UW2_WG_RAISE_DIV;

        sa[UW2_WG_LOYALTY] = (uint8_t)((loy < UW2_WG_CAP) ? loy : UW2_WG_CAP);
    }
    /* `0x20BEB`: roster wage = new / 10 */
    b[UW2_WG_OFS_WAGES + (size_t)ri] =
        (uint8_t)(new_wage / UW2_WG_WAGE_SCALE);
    return UW2_WG_E_THANKS;
}

/* Good category (`0x1E5F:0x62A4` = image 0x24894): thresholds `DS:0x986`. */
unsigned uw2_lg_category(unsigned good, const uint8_t *image,
                         size_t image_size)
{
    unsigned i;

    for (i = 0; i < UW2_LG_CAT_N; i++) {
        unsigned thr = 0;

        if (image != NULL &&
            UW2_LST_DS_OFFSET + UW2_LG_DS_CAT + i < image_size) {
            thr = image[UW2_LST_DS_OFFSET + UW2_LG_DS_CAT + i];
        } else {
            /* fallback copy of the threshold table `DS:0x986` */
            static const uint8_t fallback[UW2_LG_CAT_N] = {
                6, 10, 17, 21, 26, 31, 33, 36, 40, 46
            };

            thr = fallback[i];
        }
        /* `cmp byte [si+0x986], al ; ja` — threshold STRICTLY greater than the good */
        if (thr > good) {
            return i;
        }
    }
    return 0;
}

int uw2_lg_best_port(const uw2_save *s, unsigned slot, unsigned good,
                     const uint8_t *image, size_t image_size,
                     unsigned *value_out)
{
    const uint8_t *b;
    unsigned cat;
    unsigned best = 0;
    unsigned best_port = 0xFFu;

    if (value_out != NULL) {
        *value_out = 0;
    }
    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS ||
        good >= UW2_LG_BASEPRICES) {
        return -1;
    }
    b = lst_slot(s, slot);
    cat = uw2_lg_category(good, image, image_size);
    /* `0x1CB91`: loop over 100 ports; `si += 0x25`, display `+= 0x14` */
    for (unsigned i = 0; i < UW2_LG_PORTS; i++) {
        const uint8_t *meta = b + UW2_LG_META_OFS +
                              (size_t)i * UW2_LG_META_SIZE;
        const uint8_t *disp = b + UW2_LG_PORTS_OFS +
                              (size_t)i * UW2_LG_PORT_SIZE;
        const unsigned rate = (unsigned)meta[UW2_LG_META_RATES + cat] + 50u;
        unsigned value;
        unsigned market;

        if ((disp[UW2_LG_PORT_FLAGS] & UW2_LG_VISITED) == 0u) {
            continue;
        }
        market = meta[UW2_LG_META_MARKET];
        if (market >= UW2_LG_MARKETS) {
            continue;
        }
        if (meta[UW2_LG_META_SPECID] == (uint8_t)good) {
            /* `ax = 0xC8` — divisor 200: half the normal price */
            const unsigned base = (unsigned)meta[UW2_LG_META_SPECB] |
                                  ((unsigned)meta[UW2_LG_META_SPECB + 1u] << 8);

            value = (rate * base) / (unsigned)UW2_LG_DIV_SPEC;
        } else {
            /* `0x5A0E(market)` = `DS:0x7604 + 0x80 * market` = slot `+0x67DC` */
            const uint8_t *mk = b + UW2_LG_MARKET_OFS +
                                (size_t)market * UW2_LG_MARKET_SIZE;
            const unsigned base = (unsigned)mk[2u * good] |
                                  ((unsigned)mk[2u * good + 1u] << 8);

            value = (rate * base) / (unsigned)UW2_LG_DIV;
        }
        if (value > best) {
            best = value;
            best_port = i;
        }
    }
    if (best_port == 0xFFu) {
        return -1;
    }
    if (value_out != NULL) {
        *value_out = best;
    }
    return (int)best_port;
}

unsigned uw2_lg_message(const uw2_save *s, unsigned slot, unsigned hero)
{
    const uint8_t *b;
    const uint8_t *p;

    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS) {
        return UW2_LG_E_NO_CLERK;
    }
    b = lst_slot(s, slot);
    /* `0x1CD1C`: protagonist's skill `[+0x28] & 2` → 848 */
    p = lst_sailor(b, hero);
    if (p != NULL && (p[0x28] & UW2_LG_SKILL_ACCT) != 0u) {
        return UW2_LG_E_PROTAGONIST;
    }
    /* `0x1CD53`: accountant (duty 4) in the roster */
    for (unsigned i = 0; i < 30u; i++) {
        const unsigned who = b[0x1D85u + i];
        const uint8_t *sa;

        if (who == 0xFFu) {
            continue;
        }
        sa = lst_sailor(b, who);
        if (sa == NULL || sa[UW2_SAVE_SAILOR_DUTY] != UW2_LG_DUTY_CLERK) {
            continue;
        }
        return ((sa[0x28] & UW2_LG_SKILL_ACCT) != 0u) ? UW2_LG_E_BOOKKEEPER
                                                     : UW2_LG_E_NO_SKILL;
    }
    return UW2_LG_E_NO_CLERK;
}

unsigned uw2_lg_collect(const uw2_save *s, unsigned slot, unsigned hero,
                        unsigned totals[UW2_LST_GOODS_TOTAL],
                        uint8_t ids[UW2_LST_GOODS_TOTAL])
{
    const uint8_t *b;
    const uint8_t *fl;
    unsigned n = 0;

    if (totals == NULL || ids == NULL) {
        return 0;
    }
    for (unsigned i = 0; i < UW2_LST_GOODS_TOTAL; i++) {
        totals[i] = 0;
        ids[i] = 0xFFu;
    }
    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS) {
        return 0;
    }
    (void)hero;
    b = lst_slot(s, slot);
    fl = lst_fleet(s, slot);
    if (fl == NULL) {
        return 0;
    }
    /* `0x1CC8C`..`0x1CCE4`: over all 10 fleet slots, 5 goods each */
    for (unsigned i = 0; i < UW2_SAVE_FLEET_SHIPS_N; i++) {
        const uint8_t *sl = fl + UW2_SAVE_FLEET_SHIPS +
                            (size_t)i * UW2_SAVE_SHIP_SLOT;
        const uint8_t *p = lst_prov(b, i);

        if ((sl[UW2_SAVE_SHIP_STATUS] & UW2_SAVE_SHIP_ON_MASK) !=
            UW2_SAVE_SHIP_ON) {
            continue;
        }
        for (unsigned k = 0; k < 5u; k++) {
            const unsigned id = p[0x16 + k];
            unsigned qty;

            if (id == 0xFFu || id >= UW2_LST_GOODS_TOTAL) {
                continue;
            }
            if (totals[id] == 0u) {
                ids[n++] = (uint8_t)id;
            }
            qty = (unsigned)p[0x0C + 2u * k] |
                  ((unsigned)p[0x0D + 2u * k] << 8);
            totals[id] += qty;
        }
    }
    return n;
}

int uw2_lst_row_get(unsigned type, unsigned record, const uw2_save *s,
                    unsigned slot, unsigned hero, const uint8_t *image,
                    size_t image_size, const unsigned *totals,
                    const uint8_t *colony, size_t colony_size,
                    const uw2_text_bank *msg, uw2_lst_row *out)
{
    const unsigned t = type & UW2_LST_TYPE_MASK;
    const uint8_t *b;
    const uint8_t *fl;

    if (out == NULL) {
        return 0;
    }
    memset(out, 0, sizeof *out);
    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS) {
        return 0;
    }
    b = lst_slot(s, slot);
    fl = lst_fleet(s, slot);
    if (fl == NULL) {
        return 0;
    }
    (void)hero;
    switch (t) {
    case 0: {                       /* `0x1435D`: ship name, len + 2 */
        const uint8_t *sl;
        const uint8_t *inst;
        size_t len = 0;

        if (record >= UW2_SAVE_FLEET_SHIPS_N) {
            return 0;
        }
        sl = fl + UW2_SAVE_FLEET_SHIPS + (size_t)record * UW2_SAVE_SHIP_SLOT;
        inst = lst_inst(b, sl[UW2_SAVE_SHIP_INSTANCE]);
        if (inst == NULL) {
            return 0;
        }
        while (len + 1u < sizeof out->text && len < 9u && inst[len] != 0u) {
            out->text[len] = (char)inst[len];
            len++;
        }
        out->text[len] = '\0';
        out->len = (unsigned)len + 2u;      /* `inc ax; inc ax` */
        return 1;
    }
    case 1: {                       /* `0x1447D`: good, padding to 15, "%6d" */
        const char *nm = lst_name_of(image, image_size, UW2_LST_DS_GOODS,
                                     record);
        const unsigned total =
            (totals != NULL && record < UW2_LST_GOODS_TOTAL) ? totals[record]
                                                            : 0u;
        char num[16];
        size_t n;

        if (nm == NULL) {
            return 0;
        }
        n = (size_t)snprintf(out->text, sizeof out->text, "%s", nm);
        while (n < UW2_LST_GOODS_PAD && n + 1u < sizeof out->text) {
            out->text[n++] = ' ';
        }
        (void)snprintf(num, sizeof num, "%6d", (int)total);
        (void)snprintf(out->text + n, sizeof out->text - n, "%s", num);
        out->len = UW2_LST_GOODS_LEN;
        return 1;
    }
    case 6: {                       /* `0x1452A`: "%s %s" — first and last name */
        const uint8_t *sa = lst_sailor(b, record);
        char first[UW2_LST_SAILOR_LEN + 1];
        char last[UW2_LST_SAILOR_LEN + 1];
        size_t l1 = 0;
        size_t l2 = 0;

        if (sa == NULL) {
            return 0;
        }
        for (; l1 < UW2_LST_SAILOR_LEN && sa[l1] != 0u; l1++) {
            first[l1] = (char)sa[l1];
        }
        first[l1] = '\0';
        for (; l2 < UW2_LST_SAILOR_LEN && sa[9 + l2] != 0u; l2++) {
            last[l2] = (char)sa[9 + l2];
        }
        last[l2] = '\0';
        (void)snprintf(out->text, sizeof out->text, "%s %s", first, last);
        out->len = (unsigned)(l1 + l2 + 1u);   /* `add ax,si; inc ax` */
        return 1;
    }
    case 9: {                       /* `0x1455C`: crewman + ship/position */
        const uint8_t *sa = lst_sailor(b, record);
        int ship = -1;
        const char *tail = NULL;
        size_t n = 0;
        size_t k;

        if (sa == NULL) {
            return 0;
        }
        for (unsigned i = 0; i < UW2_SAVE_FLEET_SHIPS_N; i++) {
            if (lst_prov(b, i)[0x1B] == (uint8_t)record) {
                ship = (int)i;
                break;
            }
        }
        /* row color: `DS:0xA5B0` "C6" for the captain, otherwise `DS:0xA5B4` "C0" */
        n = (size_t)snprintf(out->text, sizeof out->text, "%s",
                             lst_ds(image, image_size,
                                    (uint16_t)((ship >= 0) ? UW2_LST_DS_COL_CAP
                                                           : UW2_LST_DS_COL_PLAIN),
                                    (ship >= 0) ? "\x1b" "C6" : "\x1b" "C0"));
        for (k = 0; k < UW2_LST_SAILOR_LEN && sa[k] != 0u &&
                    n + 1u < sizeof out->text; k++) {
            out->text[n++] = (char)sa[k];
        }
        for (; k < UW2_LST_MATE_PAD && n + 1u < sizeof out->text; k++) {
            out->text[n++] = ' ';
        }
        if (ship >= 0) {
            const uint8_t *sl = fl + UW2_SAVE_FLEET_SHIPS +
                                (size_t)ship * UW2_SAVE_SHIP_SLOT;
            const uint8_t *inst = lst_inst(b, sl[UW2_SAVE_SHIP_INSTANCE]);

            tail = (inst != NULL) ? (const char *)inst : "";
        } else {
            tail = lst_name_of(image, image_size, UW2_LST_DS_DUTY,
                               sa[UW2_SAVE_SAILOR_DUTY]);
            if (tail == NULL) {
                tail = "";
            }
        }
        (void)snprintf(out->text + n, sizeof out->text - n, "%s", tail);
        out->len = (unsigned)UW2_LST_MATE_PAD + (unsigned)strlen(tail);
        (void)snprintf(out->text + strlen(out->text),
                       sizeof out->text - strlen(out->text), "%s",
                       lst_ds(image, image_size, 0xA5BAu, "\x1b" "C0"));
        return 1;
    }
    case 2: {                       /* `0x14421`: ship name, width = len */
        const uint8_t *sl;
        const uint8_t *inst;
        char nm[16];

        if (record >= UW2_SAVE_FLEET_SHIPS_N) {
            return 0;
        }
        sl = fl + UW2_SAVE_FLEET_SHIPS + (size_t)record * UW2_SAVE_SHIP_SLOT;
        inst = lst_inst(b, sl[UW2_SAVE_SHIP_INSTANCE]);
        if (inst == NULL) {
            return 0;
        }
        (void)snprintf(out->text, sizeof out->text, "%s",
                       lst_inst_name(inst, nm, sizeof nm));
        out->len = (unsigned)strlen(out->text);
        return 1;
    }
    case 3:
    case 12: {                      /* `0x1444B`: "%s %s" — first and last name */
        const uint8_t *sa = lst_sailor(b, record);
        char first[UW2_LST_SAILOR_LEN + 1];
        char last[UW2_LST_SAILOR_LEN + 1];
        size_t l1 = 0;
        size_t l2 = 0;

        if (sa == NULL) {
            return 0;
        }
        for (; l1 < UW2_LST_SAILOR_LEN && sa[l1] != 0u; l1++) {
            first[l1] = (char)sa[l1];
        }
        first[l1] = '\0';
        for (; l2 < UW2_LST_SAILOR_LEN && sa[9 + l2] != 0u; l2++) {
            last[l2] = (char)sa[9 + l2];
        }
        last[l2] = '\0';
        (void)snprintf(out->text, sizeof out->text, "%s %s", first, last);
        out->len = (unsigned)(l1 + l2 + 1u);   /* `add ax,si; inc ax` */
        return 1;
    }
    case 4: {                       /* `0x144C9`: "%-17s %5d", width 0x17 */
        const uint8_t *sl;
        const uint8_t *inst;
        char nm[16];
        int remaining;

        if (record >= UW2_SAVE_FLEET_SHIPS_N) {
            return 0;
        }
        sl = fl + UW2_SAVE_FLEET_SHIPS + (size_t)record * UW2_SAVE_SHIP_SLOT;
        inst = lst_inst(b, sl[UW2_SAVE_SHIP_INSTANCE]);
        if (inst == NULL) {
            return 0;
        }
        /* `0x144F4`: `[si+0x16] − 0x5A8A(record)`, then `neg` */
        remaining = (int)lst_u16(inst + 0x16) - (int)lst_load(b, record);
        (void)snprintf(out->text, sizeof out->text,
                       lst_ds(image, image_size, UW2_LST_DS_FMT_SPACE,
                              "%-17s %5d"),
                       lst_inst_name(inst, nm, sizeof nm), remaining);
        out->len = UW2_LST_TYPE4_LEN;
        return 1;
    }
    case 5: {                       /* `0x1450F`: port name (`0x59EE` + 4) */
        const char *nm = lst_port_name(b, record);

        if (nm == NULL) {
            return 0;
        }
        (void)snprintf(out->text, sizeof out->text, "%s", nm);
        out->len = (unsigned)strlen(out->text);
        return 1;
    }
    case 7: {                       /* `0x14631`: name(17) + "%4d/%4d" */
        const uint8_t *sl;
        const uint8_t *inst;
        char nm[16];
        size_t n;

        if (record >= UW2_SAVE_FLEET_SHIPS_N) {
            return 0;
        }
        sl = fl + UW2_SAVE_FLEET_SHIPS + (size_t)record * UW2_SAVE_SHIP_SLOT;
        inst = lst_inst(b, sl[UW2_SAVE_SHIP_INSTANCE]);
        if (inst == NULL) {
            return 0;
        }
        n = (size_t)snprintf(out->text, sizeof out->text, "%s",
                             lst_inst_name(inst, nm, sizeof nm));
        /* `0x14674`: `cmp [bp-2],0x11; jl` — pad with spaces to 17 */
        for (; n < UW2_LST_PAD17 && n + 1u < sizeof out->text; n++) {
            out->text[n] = ' ';
        }
        (void)snprintf(out->text + n, sizeof out->text - n,
                       lst_ds(image, image_size, UW2_LST_DS_FMT_CREW,
                              "%4d/%4d"),
                       (int)lst_u16(sl), (int)lst_u16(inst + 0x14));
        out->len = UW2_LST_TYPE7_LEN;
        return 1;
    }
    case 8:                         /* `0x1471A`: table `DS:0x990` */
    case 15:                        /* `0x14765`: `DS:0xAA0` — material */
    case 16:                        /* `0x14782`: `DS:0xAAC` — figure */
    case 17: {                      /* `0x1479F`: `DS:0x9CE` — guns */
        const uint16_t table = (t == 8u) ? (uint16_t)UW2_LST_DS_TBL_GOODSTYPE
                              : (t == 15u) ? (uint16_t)UW2_LST_DS_TBL_MATERIAL
                              : (t == 16u) ? (uint16_t)UW2_LST_DS_TBL_FIGURE
                                           : (uint16_t)UW2_LST_DS_TBL_GUNS;
        const char *nm = (record < UW2_LST_TBL_MAX)
                             ? lst_name_of(image, image_size, table, record)
                             : NULL;

        if (nm == NULL) {
            return 0;
        }
        (void)snprintf(out->text, sizeof out->text, "%s", nm);
        out->len = (unsigned)strlen(out->text);
        return 1;
    }
    case 10: {                      /* `0x1438E`: wear marker + name + C0 */
        const uint8_t *sl;
        const uint8_t *inst;
        const uint8_t *typ;
        char nm[16];
        const char *name;
        int mark = 0;

        if (record >= UW2_SAVE_FLEET_SHIPS_N) {
            return 0;
        }
        sl = fl + UW2_SAVE_FLEET_SHIPS + (size_t)record * UW2_SAVE_SHIP_SLOT;
        inst = lst_inst(b, sl[UW2_SAVE_SHIP_INSTANCE]);
        if (inst == NULL) {
            return 0;
        }
        /* `0x59DE(inst[0x11])` = `DS:0x5C3C + 0x0C·n` = slot `+0x4E14` */
        typ = b + UW2_LST_TYPES_OFS + (size_t)inst[0x11] * UW2_LST_TYPES_SIZE;
        if (sl[2] < sl[3]) {
            mark = 1;                             /* `0x143B1: jb` */
        } else if ((int8_t)typ[2] > (int8_t)sl[4]) {
            mark = 1;                             /* `0x143B9: ja` */
        } else if ((int8_t)typ[3] > (int8_t)sl[5]) {
            mark = 1;                             /* `0x143C1: jbe` — otherwise */
        }
        name = lst_inst_name(inst, nm, sizeof nm);
        (void)snprintf(out->text, sizeof out->text, "%s%s%s",
                       mark ? lst_ds(image, image_size, UW2_LST_DS_MARK_WEAR,
                                     "\x1b" "C2")
                            : "",
                       name,
                       lst_ds(image, image_size, UW2_LST_DS_COL_RESET,
                              "\x1b" "C0"));
        out->len = (unsigned)strlen(name) + 2u;   /* `0x4B28` + `inc ax;inc ax` */
        return 1;
    }
    case 11: {                      /* `0x14696`: name(17) + water "%4d/%4d" */
        const uint8_t *prov = lst_prov(b, record);
        const uint8_t *sl;
        const uint8_t *inst;
        char nm[16];
        unsigned water;
        long free_room;
        size_t n;

        if (record >= UW2_SAVE_FLEET_SHIPS_N) {
            return 0;
        }
        sl = fl + UW2_SAVE_FLEET_SHIPS + (size_t)record * UW2_SAVE_SHIP_SLOT;
        inst = lst_inst(b, sl[UW2_SAVE_SHIP_INSTANCE]);
        if (inst == NULL) {
            return 0;
        }
        n = (size_t)snprintf(out->text, sizeof out->text, "%s",
                             lst_inst_name(inst, nm, sizeof nm));
        for (; n < UW2_LST_PAD17 && n + 1u < sizeof out->text; n++) {
            out->text[n] = ' ';
        }
        /* `0x146F0`: water `word[provisions]` / 10; free space =
         * `inst+0x16` − `0x5A8A`; it prints water and water + free */
        water = lst_u16(prov) / 10u;
        free_room = (long)lst_u16(inst + 0x16) - (long)lst_load(b, record);
        (void)snprintf(out->text + n, sizeof out->text - n,
                       lst_ds(image, image_size, UW2_LST_DS_FMT_WATER,
                              "%4d/%4d"),
                       (int)water, (int)((long)water + free_room));
        out->len = UW2_LST_TYPE7_LEN;
        return 1;
    }
    case 14: {                      /* `0x143FD`: instance name `0x59CE` */
        const uint8_t *inst = lst_inst(b, record);
        char nm[16];

        if (inst == NULL) {
            return 0;
        }
        /* `0x1440A`: `bx = 0x5624 + 0x18·n` → `0x41C7(bx)`; width `0x4B28` */
        (void)snprintf(out->text, sizeof out->text, "%s",
                       lst_inst_name(inst, nm, sizeof nm));
        out->len = (unsigned)strlen(out->text);
        return 1;
    }
    case 13: {                      /* `0x14737`: item marker + name */
        const size_t at = UW2_LST_ITEMS_OFS + (size_t)record * UW2_LST_ITEMS_SIZE;

        if ((size_t)UW2_LST_ITEMS_OFS + (size_t)UW2_LST_ITEMS_SIZE *
                                            (size_t)UW2_LST_ITEMS_MAX >
                UW2_SAVE_SLOT_SIZE ||
            record >= UW2_LST_ITEMS_MAX || at + UW2_LST_ITEMS_SIZE >
                                                UW2_SAVE_SLOT_SIZE) {
            return 0;
        }
        {
            const uint8_t *ir = b + at;
            const char *name = (const char *)(ir + UW2_LST_ITEM_NAME);
            const int used = (ir[UW2_LST_ITEMS_FLAG] & UW2_LST_ITEMS_USED) != 0;

            (void)snprintf(out->text, sizeof out->text, "%s%s",
                           used ? lst_ds(image, image_size,
                                         UW2_LST_DS_MARK_ITEM, "\x1b" "C2*\x1b" "C0")
                                : lst_ds(image, image_size,
                                         UW2_LST_DS_MARK_PLAIN, " "),
                           name);
            out->len = (unsigned)strlen(name) + 1u;   /* `0x4B28` + `inc ax` */
            return 1;
        }
    }
    case 18: {                      /* `0x147BC`: name from `COLONY.DAT` */
        const size_t at = (size_t)record * UW2_LST_COLONY_REC;
        char nm[64];
        size_t n = 0;

        if (colony == NULL || record >= UW2_LST_COLONY_N ||
            at + UW2_LST_COLONY_REC > colony_size) {
            return 0;
        }
        while (n + 1u < sizeof nm && n < UW2_LST_COLONY_REC &&
               colony[at + n] != 0u) {
            nm[n] = (char)colony[at + n];
            n++;
        }
        nm[n] = '\0';
        (void)snprintf(out->text, sizeof out->text, "%s", nm);
        out->len = (unsigned)strlen(out->text);
        return 1;
    }
    case 19:                        /* `0x147E7`: "%4d" — fleet number */
        (void)snprintf(out->text, sizeof out->text,
                       lst_ds(image, image_size, UW2_LST_DS_FMT_FLEET, "%4d"),
                       (int)record);
        out->len = UW2_LST_TYPE19_LEN;
        return 1;
    case 20: {                      /* `0x147F7`: message 465 + record */
        const char *txt = (msg != NULL)
                              ? uw2_text_at(msg, (size_t)UW2_LST_TYPE20_MSG +
                                                     (size_t)record, 0u)
                              : NULL;

        if (txt == NULL) {
            return 0;
        }
        (void)snprintf(out->text, sizeof out->text, "%s", txt);
        out->len = UW2_LST_TYPE20_LEN;
        return 1;
    }
    default:
        return 0;
    }
}

int uw2_lst_row_get_slot(unsigned type, unsigned record, const uint8_t *b,
                         unsigned hero, const uint8_t *image,
                         size_t image_size, uw2_lst_row *out)
{
    const unsigned t = type & UW2_LST_TYPE_MASK;
    const uint8_t *sa;

    if (out == NULL) {
        return 0;
    }
    memset(out, 0, sizeof *out);
    if (b == NULL) {
        return 0;
    }
    if (t == 3u || t == 6u || t == 12u) {
        char first[UW2_LST_SAILOR_LEN + 1];
        char last[UW2_LST_SAILOR_LEN + 1];
        size_t l1 = 0;
        size_t l2 = 0;

        sa = lst_sailor(b, record);
        if (sa == NULL) {
            return 0;
        }
        for (; l1 < UW2_LST_SAILOR_LEN && sa[l1] != 0u; l1++) {
            first[l1] = (char)sa[l1];
        }
        first[l1] = '\0';
        for (; l2 < UW2_LST_SAILOR_LEN && sa[9 + l2] != 0u; l2++) {
            last[l2] = (char)sa[9 + l2];
        }
        last[l2] = '\0';
        (void)snprintf(out->text, sizeof out->text, "%s %s", first, last);
        out->len = (unsigned)(l1 + l2 + 1u);
        return 1;
    }
    if (t == 9u) {                   /* crewman + ship/position */
        const uint8_t *fl;
        unsigned fleet;
        unsigned ship = 0u;
        int found = 0;
        const char *tail = NULL;
        size_t n = 0;
        size_t k;

        sa = lst_sailor(b, record);
        if (sa == NULL || hero >= UW2_SAVE_SAILORS) {
            return 0;
        }
        fleet = b[UW2_SAVE_OFS_SAILORS +
                  (size_t)hero * UW2_SAVE_SAILOR_SIZE +
                  UW2_SAVE_SAILOR_FLEET];
        if (fleet >= UW2_SAVE_FLEETS) {
            return 0;
        }
        fl = b + UW2_SAVE_OFS_FLEETS + (size_t)fleet * UW2_SAVE_FLEET_SIZE;
        for (unsigned i = 0; i < UW2_SAVE_FLEET_SHIPS_N; i++) {
            if (lst_prov(b, i)[0x1B] == (uint8_t)record) {
                ship = i;
                found = 1;
                break;
            }
        }
        n = (size_t)snprintf(out->text, sizeof out->text, "%s",
                             lst_ds(image, image_size,
                                    (uint16_t)(found ? UW2_LST_DS_COL_CAP
                                                     : UW2_LST_DS_COL_PLAIN),
                                    found ? "\x1b" "C6" : "\x1b" "C0"));
        for (k = 0; k < UW2_LST_SAILOR_LEN && sa[k] != 0u &&
                    n + 1u < sizeof out->text; k++) {
            out->text[n++] = (char)sa[k];
        }
        for (; k < UW2_LST_MATE_PAD && n + 1u < sizeof out->text; k++) {
            out->text[n++] = ' ';
        }
        if (found) {
            const uint8_t *sl = fl + UW2_SAVE_FLEET_SHIPS +
                                (size_t)ship * UW2_SAVE_SHIP_SLOT;
            const uint8_t *inst = lst_inst(b, sl[UW2_SAVE_SHIP_INSTANCE]);

            tail = (inst != NULL) ? (const char *)inst : "";
        } else {
            tail = lst_name_of(image, image_size, UW2_LST_DS_DUTY,
                               sa[UW2_SAVE_SAILOR_DUTY]);
            if (tail == NULL) {
                tail = "";
            }
        }
        (void)snprintf(out->text + n, sizeof out->text - n, "%s", tail);
        out->len = (unsigned)UW2_LST_MATE_PAD + (unsigned)strlen(tail);
        (void)snprintf(out->text + strlen(out->text),
                       sizeof out->text - strlen(out->text), "%s",
                       lst_ds(image, image_size, 0xA5BAu, "\x1b" "C0"));
        return 1;
    }
    return 0;
}

/* --- window title (`0x14E29`..`0x14E6D`) -------------------------------- */

const char *uw2_lst_title(const uw2_text_bank *menu, unsigned type,
                          char *buf, size_t buf_n)
{
    const char *item;

    if (menu == NULL || buf == NULL || buf_n == 0u) {
        return NULL;
    }
    item = uw2_text_at(menu, (size_t)UW2_LST_MENU_TITLES,
                       (size_t)(type & UW2_LST_TYPE_MASK));
    if (item == NULL) {
        return NULL;
    }
    (void)snprintf(buf, buf_n, "%s", item);
    return buf;
}

int uw2_lst_title_col(const uw2_lst_geom *g, const char *title)
{
    const unsigned c2 = g->width_cols + UW2_LST_C2_ADD;
    const unsigned w = (title != NULL) ? (unsigned)strlen(title) : 0u;

    /* `0x14E4A`..`0x14E53`: `ax = width − c2` → `neg` → `+1` → `+1` →
     * `shr ax,1` (LOGICAL SHIFT, 16-bit!) → `+ v0`. If the title is wider than
     * the window (type 19: "Fleet Number" = 12 with c2 = 7), the difference goes
     * negative, `shr` gives 0x7FFE, and the text runs off the screen — that is how it is in the game too. */
    return (int)((unsigned)g->v0 + (((c2 - w + 2u) & 0xFFFFu) >> 1));
}

/* --- cursor row highlight (`0x13104`) --------------------------------- */

int uw2_lst_cursor_draw(uint8_t *canvas, int canvas_w, int canvas_h,
                        const uw2_lst_geom *g, unsigned cursor)
{
    int box[UW2_LST_WINDOW_MAX][4];
    const unsigned n = uw2_lst_hitboxes(g, box);
    int x;
    int y;

    if (canvas == NULL || g == NULL || cursor >= n) {
        return 0;
    }
    /* `0x1310C`: `si = [0xA568] << 3 + 0xC20C` — row rectangle;
     * `0x13147`: height = y2 − y1, width = (x2 − x1)/8 columns, x = x1/8 */
    for (y = box[cursor][2]; y < box[cursor][3]; y++) {
        for (x = box[cursor][0]; x < box[cursor][1]; x++) {
            if (x >= 0 && x < canvas_w && y >= 0 && y < canvas_h) {
                canvas[(size_t)y * (size_t)canvas_w + (size_t)x] ^=
                    UW2_LST_CURSOR_XOR;
            }
        }
    }
    return 1;
}

unsigned uw2_lst_hitboxes(const uw2_lst_geom *g, int out[][4])
{
    unsigned n = 0;

    if (g == NULL || out == NULL) {
        return 0;
    }
    /* `0x155CF`..`0x155FC`: `rows` rows of 16 pixels each */
    for (unsigned i = 0; i < g->rows; i++) {
        const int x1 = (int)g->col * 8;
        const int y1 = (int)g->y + (int)UW2_LST_ROW_H * (int)i;

        out[n][0] = x1;
        out[n][1] = x1 + (int)g->width_cols * 8;
        out[n][2] = y1;
        out[n][3] = y1 + (int)UW2_LST_ROW_H;
        n++;
    }
    return n;
}

/* --- list window frame (`0x1496C`) ---------------------------------------- */

/* `0x2A7` mode 0: block `w` bytes × `h` rows, source — consecutive at `w·4`
 * bytes per row, destination — `xcol·8` pixels, all four planes
 * ARE OVERWRITTEN (source pixel zero yields color 0). */
static void lst_blit(uint8_t *canvas, int cw, int ch, const uint8_t *rec,
                     size_t rec_size, unsigned ofs, int xcol, int y,
                     int w, int h)
{
    int r;

    if (canvas == NULL || rec == NULL || w <= 0 || h <= 0) {
        return;
    }
    for (r = 0; r < h; r++) {
        const size_t row_at = (size_t)ofs + (size_t)r * (size_t)w * 4u;
        const int yy = y + r;
        int b;

        if (row_at + (size_t)w * 4u > rec_size) {
            return;
        }
        for (b = 0; b < w; b++) {
            const uint8_t *pl = rec + row_at + (size_t)b * 4u;
            int bit;

            for (bit = 0; bit < 8; bit++) {
                uint8_t c = 0;
                int k;
                const int xx = xcol * 8 + b * 8 + bit;

                for (k = 0; k < 4; k++) {
                    if ((pl[k] & (uint8_t)(0x80u >> bit)) != 0u) {
                        c |= (uint8_t)(1u << k);
                    }
                }
                if (yy >= 0 && yy < ch && xx >= 0 && xx < cw) {
                    canvas[(size_t)yy * (size_t)cw + (size_t)xx] = c;
                }
            }
        }
    }
}

int uw2_lst_frame_draw(uint8_t *canvas, int canvas_w, int canvas_h,
                       const uint8_t *record, size_t record_size,
                       const uw2_lst_geom *g)
{
    const int a = (int)g->v0;
    const int b = (int)g->v1;
    const int c2 = (int)g->width_cols + (int)UW2_LST_C2_ADD;   /* v2 + 2 */
    const int d = (int)g->field_h;                             /* 16·v3 + 0x28 */
    int i;

    if (canvas == NULL || record == NULL || g == NULL) {
        return 0;
    }
    if ((size_t)UW2_LST_OFS_WELL_B + 0x80u > record_size) {
        return 0;
    }
    /* order — as in the body `0x1496C` (call addresses in parentheses) */
    lst_blit(canvas, canvas_w, canvas_h, record, record_size, UW2_LST_OFS_TL,
             a, b, 1, 8);                                      /* 14A5A */
    for (i = 0; i < c2; i++) {
        lst_blit(canvas, canvas_w, canvas_h, record, record_size,
                 UW2_LST_OFS_TOP, a + 1 + i, b, 1, 8);         /* 14A8A */
    }
    lst_blit(canvas, canvas_w, canvas_h, record, record_size, UW2_LST_OFS_TR,
             a + c2 + 1, b, 1, 8);                             /* 14ABE */
    for (i = 0; d - 0x10 > i; i += 8) {
        lst_blit(canvas, canvas_w, canvas_h, record, record_size,
                 UW2_LST_OFS_LEFT, a, b + 8 + i, 1, 8);        /* 14AEC */
    }
    lst_blit(canvas, canvas_w, canvas_h, record, record_size,
             UW2_LST_OFS_RIGHT1, a + c2 + 1, b + 8, 1, 8);     /* 14B24 */
    lst_blit(canvas, canvas_w, canvas_h, record, record_size,
             UW2_LST_OFS_SEP_L, a, b + 0x10, 1, 8);            /* 14B51 */
    for (i = 0; i < c2; i++) {
        lst_blit(canvas, canvas_w, canvas_h, record, record_size,
                 UW2_LST_OFS_SEP, a + 1 + i, b + 0x10, 1, 8);  /* 14B82 */
    }
    lst_blit(canvas, canvas_w, canvas_h, record, record_size,
             UW2_LST_OFS_SEP_R, a + c2 + 1, b + 0x10, 1, 8);   /* 14BBC */
    lst_blit(canvas, canvas_w, canvas_h, record, record_size,
             UW2_LST_OFS_IN_TL, a, b + 0x18, 1, 8);            /* 14BEC */
    for (i = 0; c2 - 2 > i; i++) {
        lst_blit(canvas, canvas_w, canvas_h, record, record_size,
                 UW2_LST_OFS_IN_TOP, a + 1 + i, b + 0x18, 1, 8);   /* 14C1A */
    }
    lst_blit(canvas, canvas_w, canvas_h, record, record_size,
             UW2_LST_OFS_IN_TR, a + c2 - 1, b + 0x18, 1, 8);   /* 14C53 */
    for (i = 0; d - 0x28 > i; i += 8) {
        lst_blit(canvas, canvas_w, canvas_h, record, record_size,
                 UW2_LST_OFS_IN_R, a + c2 - 1, b + 0x20 + i, 1, 8);  /* 14C84 */
    }
    lst_blit(canvas, canvas_w, canvas_h, record, record_size, UW2_LST_OFS_BL,
             a, b + d - 8, 1, 8);                              /* 14CC2 */
    for (i = 0; c2 - 2 > i; i++) {
        lst_blit(canvas, canvas_w, canvas_h, record, record_size,
                 UW2_LST_OFS_SEP, a + 1 + i, b + d - 8, 1, 8); /* 14CF1 */
    }
    lst_blit(canvas, canvas_w, canvas_h, record, record_size, UW2_LST_OFS_BR,
             a + c2 - 1, b + d - 8, 1, 8);                     /* 14D2A */
    for (i = 0; d - 0x38 > i; i += 8) {
        lst_blit(canvas, canvas_w, canvas_h, record, record_size,
                 UW2_LST_OFS_WELL_L, a + c2, b + i + 0x28, 1, 8);  /* 14D65 */
        lst_blit(canvas, canvas_w, canvas_h, record, record_size,
                 UW2_LST_OFS_WELL_R, a + c2 + 1, b + i + 0x28, 1, 8);
    }
    lst_blit(canvas, canvas_w, canvas_h, record, record_size,
             UW2_LST_OFS_WELL_T, a + c2, b + 0x18, 2, 16);     /* 14DD0 */
    lst_blit(canvas, canvas_w, canvas_h, record, record_size,
             UW2_LST_OFS_WELL_B, a + c2, b + d - 0x10, 2, 16); /* 14DFF */
    return 1;
}

/* --- scroll bar (`0x14805`) ----------------------------------------- */

static void lst_rect(uint8_t *canvas, int cw, int ch, const int r[5])
{
    int y;
    int x;

    for (y = r[2]; y <= r[3]; y++) {
        if (y < 0 || y >= ch) {
            continue;
        }
        for (x = r[0]; x <= r[1]; x++) {
            if (x >= 0 && x < cw) {
                canvas[(size_t)y * (size_t)cw + (size_t)x] = (uint8_t)r[4];
            }
        }
    }
}

unsigned uw2_lst_scroll_get(const uw2_lst_geom *g, unsigned count,
                            unsigned scroll, uw2_lst_scroll *s,
                            int rects[3][5])
{
    unsigned n = 0;
    const unsigned c2 = g->width_cols + UW2_LST_C2_ADD;
    const unsigned d = (unsigned)g->field_h;

    if (g == NULL || s == NULL) {
        return 0;
    }
    memset(s, 0, sizeof *s);
    /* `0x149C6`: `[0xC1E8] = d − 0x3A` */
    s->track = (d > UW2_LST_SCROLL_TRACK) ? (d - UW2_LST_SCROLL_TRACK) : 0u;
    /* `0x149D8`: v3 >= count → thumb along the whole track, otherwise v3·track/count */
    if (g->max_rows >= count) {
        s->thumb = s->track;
    } else {
        s->thumb = (count > 0u) ? (g->max_rows * s->track) / count : 0u;
        if (s->thumb == 0u) {
            s->thumb = 1u;                       /* `0x14A06: [0xC1CA] = 1` */
        }
    }
    /* `0x14A15`: `[0xC1DC] = max(0, count − v3)` */
    s->max_scroll = (count > g->max_rows) ? (count - g->max_rows) : 0u;
    /* `0x14A29`: `[0xC1D2] = (v0 + c2) << 3`, `[0x14A36]` `[0xC1D4] = v1 + 0x29` */
    s->x1 = (int)((g->v0 + c2) * 8u) + UW2_LST_SCROLL_DX1;
    s->x2 = (int)((g->v0 + c2) * 8u) + UW2_LST_SCROLL_DX2;
    s->y = (int)g->v1 + (int)UW2_LST_SCROLL_Y_ADD;
    /* `0x1480A`..`0x14831`: `[0xC1E2] = v4·(track − thumb)/[0xC1DC]` */
    if (s->max_scroll > 0u && s->track > s->thumb) {
        s->off = (unsigned)(((unsigned long)scroll *
                             (unsigned long)(s->track - s->thumb)) /
                            (unsigned long)s->max_scroll);
    }
    /* three rectangles `0x14838`, `0x14858`, `0x14888` */
    if (s->off != 0u) {
        rects[n][0] = s->x1;
        rects[n][1] = s->x2;
        rects[n][2] = s->y;
        rects[n][3] = s->y + (int)s->off - 1;
        rects[n][4] = (int)UW2_LST_SCROLL_TRACK_COLOR;
        n++;
    }
    rects[n][0] = s->x1;
    rects[n][1] = s->x2;
    rects[n][2] = s->y + (int)s->off;
    rects[n][3] = s->y + (int)s->off + (int)s->thumb - 1;
    rects[n][4] = (int)UW2_LST_SCROLL_THUMB_COLOR;
    n++;
    if (s->off + s->thumb < s->track) {
        rects[n][0] = s->x1;
        rects[n][1] = s->x2;
        rects[n][2] = s->y + (int)s->off + (int)s->thumb;
        rects[n][3] = s->y + (int)s->track - 1;
        rects[n][4] = (int)UW2_LST_SCROLL_TRACK_COLOR;
        n++;
    }
    return n;
}

int uw2_lst_scroll_draw(uint8_t *canvas, int canvas_w, int canvas_h,
                        const uw2_lst_scroll *s, const int rects[3][5],
                        unsigned nrects)
{
    unsigned i;

    if (canvas == NULL || s == NULL || rects == NULL) {
        return 0;
    }
    for (i = 0; i < nrects && i < 3u; i++) {
        lst_rect(canvas, canvas_w, canvas_h, rects[i]);
    }
    return 1;
}

/* --- key loop `0x1541A` ------------------------------------------------ */

/* Tail of `0x150C4` (`0x152D2`): key-driven scroll (the keyboard path —
 * `[0xA556] == 0`, the mouse was not ported). `0x15302`..`0x15384`:
 * offset `[0xC1D6]` from the key (−1/+1/∓v3), plus the current v4, clamped to
 * `[0, limit]`; if it changed — redraw the bar and the rows. */
static int lst_page_scroll(unsigned key, const uw2_lst_geom *g, unsigned count,
                           uw2_lst_sel *sel)
{
    unsigned long max_scroll = (count > g->max_rows) ? (count - g->max_rows) : 0u;
    long delta = 0;
    long target;

    if (key == UW2_LST_KEY_UP_NUM || key == UW2_LST_KEY_UP) {
        delta = -1;
    } else if (key == UW2_LST_KEY_DOWN_NUM || key == UW2_LST_KEY_DOWN) {
        delta = 1;
    } else if (key == UW2_LST_KEY_LEFT_NUM || key == UW2_LST_KEY_LEFT) {
        delta = -(long)g->max_rows;              /* `0x15321: neg ax` */
    } else if (key == UW2_LST_KEY_RIGHT_NUM || key == UW2_LST_KEY_RIGHT) {
        delta = (long)g->max_rows;               /* `0x1530B` */
    } else {
        return UW2_LST_STEP_NONE;                /* `[0xC1D6] = 0` */
    }
    target = (long)sel->scroll + delta;
    if (target < 0) {
        target = 0;                              /* `0x15346` */
    }
    if ((unsigned long)target > max_scroll) {
        target = (long)max_scroll;               /* `0x15357` */
    }
    if ((unsigned)target == sel->scroll) {
        return UW2_LST_STEP_NONE;                /* `0x1536A: je` */
    }
    sel->scroll = (unsigned)target;
    return UW2_LST_STEP_SCROLL;
}

unsigned uw2_lst_step(unsigned key, const uw2_lst_geom *g, unsigned count,
                      uw2_lst_sel *sel, unsigned *index_out)
{
    const unsigned rows = g->rows;              /* `[0xA560]` */
    unsigned long max_scroll;
    unsigned saved;                             /* `[0xA562]` */
    int scroll_changed = 0;                     /* `di` = 1 → call 0x150C4 */
    unsigned res;

    if (g == NULL || sel == NULL || rows == 0u) {
        return UW2_LST_STEP_NONE;
    }
    max_scroll = (count > g->max_rows) ? (count - g->max_rows) : 0u;
    saved = sel->cursor;
    /* `0x15444` — first switch: pages (0x1C/0x36, 0x1D/0x34) and Esc (0x30).
     * For pages at the EDGE of the list the key is replaced (`si = 0x32` — "down",
     * `si = 0x38` — "up"), and then the second switch works. */
    if (key == UW2_LST_KEY_RIGHT || key == UW2_LST_KEY_RIGHT_NUM) {
        if (sel->scroll == max_scroll) {
            key = UW2_LST_KEY_DOWN_NUM;         /* `0x15476: si = 0x32` */
        } else {
            scroll_changed = 1;                 /* `0x15471: di = 1` */
        }
    } else if (key == UW2_LST_KEY_LEFT || key == UW2_LST_KEY_LEFT_NUM) {
        if (sel->scroll == 0u) {
            key = UW2_LST_KEY_UP_NUM;           /* `0x1548A: si = 0x38` */
        } else {
            scroll_changed = 1;
        }
    } else if (key == UW2_LST_KEY_ESC0) {
        key = UW2_LST_KEY_ESC;                  /* `0x1548F: si = 0x1B` */
    }
    /* `0x15492` — second switch: window cursor `[0xA568]` */
    if (key == UW2_LST_KEY_UP || key == UW2_LST_KEY_UP_NUM) {
        if (sel->cursor == 0u) {
            scroll_changed = 1;                 /* `0x154B0` — scroll by 1 */
        } else {
            sel->cursor--;
        }
    } else if (key == UW2_LST_KEY_DOWN || key == UW2_LST_KEY_DOWN_NUM) {
        if (rows - sel->cursor - 1u == 0u) {
            scroll_changed = 1;                 /* `0x154C3` */
        } else {
            sel->cursor++;
        }
    }
    res = (sel->cursor != saved) ? UW2_LST_STEP_CURSOR : UW2_LST_STEP_NONE;
    /* `0x154DA`: scrolling — only if `di != 0` and input came from the keyboard */
    if (scroll_changed != 0) {
        /* `0x14EC3(si)` in the keyboard path (`[0xA556] == 0`) returns si back */
        if (lst_page_scroll(key, g, count, sel) == UW2_LST_STEP_SCROLL) {
            res = UW2_LST_STEP_SCROLL;
        }
    }
    /* `0x154F2`: exit via Esc (0x1B) and Enter (0x0D) */
    if (key == UW2_LST_KEY_ESC) {
        return UW2_LST_STEP_CANCEL;
    }
    if (key == UW2_LST_KEY_ENTER) {
        if (index_out != NULL) {
            *index_out = sel->scroll + sel->cursor;
        }
        return UW2_LST_STEP_SELECT;
    }
    return res;
}

/* --- mouse: dragging the window `0x14EC3` and clicks `0x150C4` ----------------- */

/* `[0xC1D2]` — scrollbar column in pixels: `0x14A29` stores
 * `(v0 + v2 + 2) << 3`. */
static int lst_scrollbar_x(const uw2_lst_geom *g)
{
    return (int)((g->v0 + g->width_cols + UW2_LST_C2_ADD) * 8u);
}

int uw2_lst_drag_hit(const uw2_lst_geom *g, int mx, int my)
{
    int x0;
    int x1;
    int y0;

    if (g == NULL) {
        return 0;
    }
    x0 = (int)((g->v0 + UW2_LST_DRAG_X_ADD) * 8u);
    x1 = lst_scrollbar_x(g) + (int)UW2_LST_CLICK_X_ADD;
    y0 = (int)g->v1;
    /* `14EF8`..`14F2D`: `(v0+2)<<3 <= mx < [0xC1D2]+0x10`, `v1 <= my < v1+16` */
    return (mx >= x0 && mx < x1 && my >= y0 &&
            my < y0 + (int)UW2_LST_DRAG_TITLE_H) ? 1 : 0;
}

void uw2_lst_drag_begin(const uw2_lst_geom *g, int mx, int my,
                        uw2_lst_drag *d)
{
    if (g == NULL || d == NULL) {
        return;
    }
    /* `14F43`..`14F62`: signed "/8" (cdq/xor/sub/sar 3 — toward zero) and difference */
    d->dcol = (int)g->v0 - (mx / 8);
    d->dy = (int)g->v1 - my;
}

void uw2_lst_drag_move(const uw2_lst_geom *g, const uw2_lst_drag *d, int mx,
                       int my, int *col, int *y)
{
    int c;
    int yy;

    if (g == NULL || d == NULL) {
        return;
    }
    /* `14F7D`: `idiv 8` — column; `14F86`/`14F8C`: capture offsets */
    c = mx / 8 + d->dcol;
    yy = my + d->dy;
    /* `14F92`..`14FC3`: column in [0, 0x4C − v2] */
    if (c < 0) {
        c = 0;
    } else if ((int)g->width_cols + c + (int)UW2_LST_DRAG_W_ADD >
               (int)UW2_LST_DRAG_COLS) {
        c = (int)UW2_LST_DRAG_MAX_COL - (int)g->width_cols;
    }
    /* `14FC6`..`15003`: y in [0, 0x168 − 16·v3] */
    if (yy < 0) {
        yy = 0;
    } else if ((int)g->max_rows * (int)UW2_LST_ROW_H + yy +
                   (int)UW2_LST_H_ADD > (int)UW2_LST_DRAG_ROWS) {
        yy = (int)UW2_LST_DRAG_MAX_Y -
             (int)g->max_rows * (int)UW2_LST_ROW_H;
    }
    if (col != NULL) {
        *col = c;
    }
    if (y != NULL) {
        *y = yy;
    }
}

/* One contour point: XOR with color 15 (`0x0B33: xor byte ptr es:[di], dh`, and
 * color 0x0F is set at `0x14E9C`) — like the cursor highlight (§25.3). */
static void lst_xor_px(uint8_t *canvas, int cw, int ch, int x, int y)
{
    if (x >= 0 && x < cw && y >= 0 && y < ch) {
        canvas[(size_t)y * (size_t)cw + (size_t)x] ^= (uint8_t)UW2_LST_DRAG_COLOR;
    }
}

void uw2_lst_drag_rect(const uw2_lst_geom *g, int col, int y, int r[4])
{
    if (g == NULL || r == NULL) {
        return;
    }
    /* `14E7A`: ax = column·8 (left edge), bx = (v2+column)·8 + 0x1F
     * (right), dx = y (top), [bp+8] = 16·v3 + y + 0x27 (bottom) */
    r[0] = col * 8;
    r[1] = y;
    r[2] = (int)((g->width_cols + (unsigned)col) * 8u) + (int)UW2_LST_DRAG_X_END;
    r[3] = (int)g->max_rows * (int)UW2_LST_ROW_H + y + (int)UW2_LST_DRAG_H_ADD;
}

int uw2_lst_drag_outline(uint8_t *canvas, int canvas_w, int canvas_h,
                         const uw2_lst_geom *g, int col, int y)
{
    int r[4];
    int x1;
    int x2;
    int y1;
    int y2;
    int k;

    if (canvas == NULL || g == NULL) {
        return 0;
    }
    uw2_lst_drag_rect(g, col, y, r);
    x1 = r[0];
    y1 = r[1];
    x2 = r[2];
    y2 = r[3];
    for (k = x1; k <= x2; k++) {
        lst_xor_px(canvas, canvas_w, canvas_h, k, y1);
        lst_xor_px(canvas, canvas_w, canvas_h, k, y2);
    }
    for (k = y1; k <= y2; k++) {
        lst_xor_px(canvas, canvas_w, canvas_h, x1, k);
        lst_xor_px(canvas, canvas_w, canvas_h, x2, k);
    }
    return 1;
}

int uw2_lst_drag_commit(const uw2_lst_geom *g, int col, int y, int *dcol,
                        int *dy)
{
    int dc;
    int dw;

    if (g == NULL) {
        return 0;
    }
    /* `15045`..`15053`: shift = (column − v0, y − v1) */
    dc = col - (int)g->v0;
    dw = y - (int)g->v1;
    if (dcol != NULL) {
        *dcol = dc;
    }
    if (dy != NULL) {
        *dy = dw;
    }
    return (dc != 0 || dw != 0) ? 1 : 0;      /* `15053`: both zero — no shift */
}

unsigned uw2_lst_click(const uw2_lst_geom *g, unsigned count, int mx, int my,
                       uw2_lst_sel *sel, unsigned *step, int *grab)
{
    uw2_lst_scroll sc;
    int rects[3][5];
    int sbx;
    int track_y;
    int cx;
    int bx;
    int dx;
    unsigned key;

    if (step != NULL) {
        *step = UW2_LST_STEP_NONE;
    }
    if (grab != NULL) {
        *grab = -1;
    }
    if (g == NULL || sel == NULL) {
        return 0u;
    }
    (void)uw2_lst_scroll_get(g, count, sel->scroll, &sc, rects);
    sbx = lst_scrollbar_x(g);                             /* `[0xC1D2]` */
    track_y = (int)g->v1 + (int)UW2_LST_SCROLL_Y_ADD;     /* `[0xC1D4]` */
    /* `150F2`..`1513A`: outside the window — Esc */
    if (mx < (int)g->v0 * 8) {
        return UW2_LST_KEY_ESC;
    }
    if (mx >= sbx + (int)UW2_LST_CLICK_X_ADD) {
        return UW2_LST_KEY_ESC;
    }
    if (my < (int)g->v1) {
        return UW2_LST_KEY_ESC;
    }
    if (my >= (int)g->v1 +
                  (int)g->max_rows * (int)UW2_LST_ROW_H + (int)UW2_LST_H_ADD) {
        return UW2_LST_KEY_ESC;
    }
    /* `1513F`..`1519F`: scrollbar column, track, thumb */
    cx = (mx >= sbx && mx < sbx + 16) ? 1 : 0;
    bx = (mx >= sbx + (int)UW2_LST_THUMB_DX1 &&
          mx < sbx + (int)UW2_LST_THUMB_DX2) ? 1
                                            : 0;
    dx = (sc.max_scroll >= 1u && bx != 0 &&
          my >= track_y + (int)sc.off &&
          my < track_y + (int)sc.off + (int)sc.thumb) ? 1 : 0;
    if (dx != 0) {
        /* `151A8`: thumb capture — `si = [0xC1D4] − my + [0xC1E2]` */
        if (grab != NULL) {
            *grab = track_y - my + (int)sc.off;
        }
        return 0u;
    }
    key = UW2_LST_KEY_ENTER;
    if (cx != 0) {
        /* `15254`: "up" arrow — my in [v1+0x18, [0xC1D4]−1] */
        if (my >= (int)g->v1 + (int)UW2_LST_CLICK_UP_Y && my < track_y - 1) {
            key = UW2_LST_KEY_UP_NUM;
        } else if (my >= track_y + (int)sc.track + 1) {
            /* `15277`: "down" arrow — below the track */
            key = UW2_LST_KEY_DOWN_NUM;
        }
        if (bx != 0) {
            if (my >= track_y && my < track_y + (int)sc.off) {
                key = UW2_LST_KEY_LEFT_NUM;       /* `152A0`: above the thumb */
            } else if (my >= track_y + (int)sc.off + (int)sc.thumb &&
                       my < track_y + (int)sc.track) {
                key = UW2_LST_KEY_RIGHT_NUM;      /* `152C1`: below the thumb */
            }
        }
    }
    if (key == UW2_LST_KEY_ENTER) {
        return key;                               /* `152C9`: return 0x0D */
    }
    /* `152D2`: scroll by the received key, return 0 */
    if (lst_page_scroll(key, g, count, sel) == UW2_LST_STEP_SCROLL &&
        step != NULL) {
        *step = UW2_LST_STEP_SCROLL;
    }
    return 0u;
}

int uw2_lst_thumb_move(const uw2_lst_geom *g, unsigned count, int grab, int my,
                       unsigned *scroll)
{
    uw2_lst_scroll sc;
    int rects[3][5];
    int y;
    unsigned long v;

    if (g == NULL || scroll == NULL) {
        return 0;
    }
    (void)uw2_lst_scroll_get(g, count, *scroll, &sc, rects);
    if (sc.track <= sc.thumb) {
        return 0;                                 /* nothing to divide */
    }
    /* `151C7`..`151EA`: y = my + si with clamping */
    y = my + grab;
    if (y < sc.y) {
        y = sc.y;
    }
    if (y > sc.y - (int)sc.thumb + (int)sc.track) {
        y = sc.y - (int)sc.thumb + (int)sc.track;
    }
    /* `151F6`..`1520C`: scroll = (y − [0xC1D4])·[0xC1DC] / (track−thumb) */
    v = (unsigned long)(y - sc.y) * (unsigned long)sc.max_scroll /
        (unsigned long)(sc.track - sc.thumb);
    if (v == (unsigned long)*scroll) {
        return 0;                                 /* `15210: je` */
    }
    *scroll = (unsigned)v;
    return 1;
}

int uw2_lst_hover(const uw2_lst_geom *g, int mx, int my, unsigned *cursor)
{
    int box[UW2_LST_WINDOW_MAX][4];
    const unsigned n = uw2_lst_hitboxes(g, box);

    /* `13236`..`13269`: iterate over `[0xA560]` rectangles of `DS:0xC20C` */
    for (unsigned i = 0; i < n; i++) {
        if (mx < box[i][0] || mx >= box[i][1]) {
            continue;
        }
        if (my < box[i][2] || my >= box[i][3]) {
            continue;
        }
        if (cursor != NULL) {
            *cursor = i;                          /* `13269: mov [0xA568], bx` */
        }
        return 1;
    }
    return 0;                                     /* `13275: [0xA558] = 0 */
}

/* --- number entry `0x5742` -------------------------------------------------- */

unsigned uw2_num_accept(unsigned long cur, unsigned long max, unsigned long value,
                        int cancelled, unsigned long *out)
{
    if (cancelled != 0) {
        /* `0x5794`: cancel `[0x8E9E]` — exit the loop without range checking */
        if (out != NULL) {
            *out = value;
        }
        return UW2_NUM_CANCEL;
    }
    /* `0x577C`..`0x5792`: accept only if cur <= value <= max */
    if (value < cur || value > max) {
        return UW2_NUM_RETRY;
    }
    if (out != NULL) {
        *out = value;
    }
    return UW2_NUM_OK;
}

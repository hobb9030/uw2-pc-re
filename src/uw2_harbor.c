/* uw2_harbor.c - Harbor: Supply (doc-first [D], session 25).
 * Rules — buildings.md «Harbor command dialogue» and supplyCommand/
 * supplyPrice in ordinary-dialogue.ts.
 */
#include "uw2_harbor.h"

#include <stdio.h>
#include <string.h>

enum {
    PH_MODE = 1,
    PH_SHIP,
    PH_RES,
    PH_QTY,
    PH_NOGOLD,
    PH_MOOR_MENU,
    PH_MOOR_STORE_LIST,
    PH_MOOR_STORE_CONFIRM,
    PH_MOOR_COMM_LIST,
    PH_MOOR_COMM_CONFIRM,
    PH_MOOR_EXCH_OUT,
    PH_MOOR_EXCH_IN,
    PH_MOOR_EXCH_CONFIRM,
    PH_MOOR_MSG
};

typedef struct {
    const char *s;
    long v;
} hb_arg;

static uint32_t hb_gold(const uint8_t *slot)
{
    return (uint32_t)slot[UW2_HB_OFS_GOLD] |
           ((uint32_t)slot[UW2_HB_OFS_GOLD + 1u] << 8) |
           ((uint32_t)slot[UW2_HB_OFS_GOLD + 2u] << 16) |
           ((uint32_t)slot[UW2_HB_OFS_GOLD + 3u] << 24);
}

static void hb_gold_store(uint8_t *slot, uint32_t g)
{
    slot[UW2_HB_OFS_GOLD] = (uint8_t)(g & 0xFFu);
    slot[UW2_HB_OFS_GOLD + 1u] = (uint8_t)((g >> 8) & 0xFFu);
    slot[UW2_HB_OFS_GOLD + 2u] = (uint8_t)((g >> 16) & 0xFFu);
    slot[UW2_HB_OFS_GOLD + 3u] = (uint8_t)((g >> 24) & 0xFFu);
}

static const char *hb_skip_speaker(const char *s)
{
    if (s != NULL && s[0] == '|') {
        const char *close = strchr(s + 1, '|');

        if (close != NULL) {
            close++;
            if (*close == '\n') {
                close++;
            }
            return close;
        }
    }
    return s;
}

static void hb_fmt(const char *tpl, const hb_arg *args, unsigned nargs,
                   char *out, size_t cap)
{
    size_t o = 0u;
    unsigned a = 0u;
    const char *p;

    if (out == NULL || cap == 0u) {
        return;
    }
    out[0] = '\0';
    if (tpl == NULL) {
        return;
    }
    p = hb_skip_speaker(tpl);
    while (*p != '\0' && o + 1u < cap) {
        if (p[0] == '%' && p[1] == '%') {
            out[o++] = '%';
            p += 2;
            continue;
        }
        if (p[0] == '%' && p[1] == 's') {
            const char *s = (a < nargs && args[a].s != NULL) ? args[a].s : "";

            a++;
            while (*s != '\0' && o + 1u < cap) {
                out[o++] = *s++;
            }
            p += 2;
            continue;
        }
        if (p[0] == '%' &&
            (p[1] == 'd' || p[1] == 'u' ||
             (p[1] == 'l' && (p[2] == 'd' || p[2] == 'u')))) {
            char nb[32];
            const long v = (a < nargs) ? args[a].v : 0;
            const int is_long = (p[1] == 'l');
            const int is_u = (p[1] == 'u') || (is_long && p[2] == 'u');

            a++;
            (void)snprintf(nb, sizeof nb, is_u ? "%lu" : "%ld",
                           (unsigned long)v);
            for (const char *q = nb; *q != '\0' && o + 1u < cap; q++) {
                out[o++] = *q;
            }
            p += is_long ? 3 : 2;
            continue;
        }
        out[o++] = *p++;
    }
    out[o] = '\0';
}

static const char *hb_template(const uw2_hb_env *e, unsigned num)
{
    if (e == NULL) {
        return NULL;
    }
    if (num >= 1000u) {
        return (e->msg2 != NULL) ? uw2_text_at(e->msg2, num - 1000u, 0) : NULL;
    }
    return (e->msg != NULL) ? uw2_text_at(e->msg, num, 0) : NULL;
}

static void hb_arg_s(hb_arg *a, const char *s)
{
    a->s = s;
    a->v = 0;
}

static void hb_arg_n(hb_arg *a, long v)
{
    a->s = NULL;
    a->v = v;
}

static void hb_show(uw2_hb_state *hb, const uw2_hb_env *e, unsigned num,
                    int kind, const hb_arg *args, unsigned nargs)
{
    hb->msg = num;
    hb->kind = kind;
    hb_fmt(hb_template(e, num), args, nargs, hb->text, sizeof hb->text);
}

static void hb_finish(uw2_hb_state *hb)
{
    hb->active = 0;
    hb->kind = UW2_HB_KIND_NONE;
    hb->phase = 0u;
}

static const uint8_t *hb_fleet(const uw2_hb_env *e)
{
    unsigned fleet_id;

    if (e == NULL || e->slot == NULL || e->hero >= 120u) {
        return NULL;
    }
    fleet_id = (unsigned)e->slot[UW2_HB_OFS_SAILOR +
                                (size_t)e->hero * UW2_HB_SAILOR_SIZE +
                                UW2_HB_SAILOR_FLEET];
    if (fleet_id >= UW2_HB_FLEET_LAST) {
        return NULL;
    }
    return e->slot + UW2_HB_OFS_FLEETS +
           (size_t)fleet_id * UW2_HB_FLEET_SIZE;
}

static unsigned hb_gather_active(uw2_hb_state *hb, const uw2_hb_env *e,
                                 int skip_flagship)
{
    const uint8_t *fl = hb_fleet(e);
    unsigned n = 0u;
    unsigned i;

    memset(hb->list_labels, 0, sizeof hb->list_labels);
    hb->ship_n = 0u;
    if (fl == NULL || e == NULL || e->slot == NULL) {
        return 0u;
    }
    for (i = 0u; i < UW2_HB_MAX_SHIPS; i++) {
        const uint8_t *ss = fl + UW2_HB_FLEET_SHIPS +
                            (size_t)i * UW2_HB_SHIP_SLOT;
        const uint8_t *inst;
        char name[20];
        size_t len = 0u;

        if (ss[0] == 0xFFu ||
            (ss[UW2_HB_SHIP_FLAGS] & UW2_HB_SHIP_ON_MASK) !=
                UW2_HB_SHIP_ON) {
            continue;
        }
        if (skip_flagship &&
            e->slot[UW2_HB_OFS_SUPPLY +
                    (size_t)i * UW2_HB_SUPPLY_SIZE + 0x1Bu] ==
                (uint8_t)e->hero) {
            continue;
        }
        inst = e->slot + UW2_HB_OFS_INST +
               (size_t)ss[UW2_HB_SHIP_INST] * UW2_HB_INST_SIZE;
        while (len + 1u < sizeof name && len < 16u && inst[len] != 0u) {
            name[len] = (char)inst[len];
            len++;
        }
        name[len] = '\0';
        hb->ship_slot[n] = i;
        (void)snprintf(hb->list_labels[n], sizeof hb->list_labels[n],
                       "%u: %s", n + 1u, name);
        hb->list_ids[n] = i;
        n++;
    }
    hb->ship_n = n;
    return n;
}

static unsigned hb_gather(uw2_hb_state *hb, const uw2_hb_env *e)
{
    return hb_gather_active(hb, e, 0);
}

static void hb_open_mode(uw2_hb_state *hb, const uw2_hb_env *e)
{
    hb_show(hb, e, UW2_HB_MSG_HDR, UW2_HB_KIND_CHOICE, NULL, 0u);
    (void)snprintf(hb->list_labels[0], sizeof hb->list_labels[0], "%s",
                   "Load");
    (void)snprintf(hb->list_labels[1], sizeof hb->list_labels[1], "%s",
                   "Unload");
    hb->choice_items = 2u;
    hb->choice_epoch++;
    hb->phase = PH_MODE;
    hb->input_max = 0u;
}

static void hb_open_ships(uw2_hb_state *hb, const uw2_hb_env *e)
{
    if (hb_gather(hb, e) == 0u) {
        hb_finish(hb);
        return;
    }
    hb->kind = UW2_HB_KIND_LIST;
    hb->list_type = 7u;
    hb->list_count = hb->ship_n;
    hb->list_cursor = 0u;
    hb->list_scroll = 0u;
    hb->msg = 0u;
    hb->text[0] = '\0';
    hb->input_max = 0u;
    hb->phase = PH_SHIP;
}

static void hb_open_res(uw2_hb_state *hb, const uw2_hb_env *e)
{
    static const char *const names[4] = { "Water", "Food", "Lumber",
                                          "Shot" };
    unsigned i;

    hb_show(hb, e, UW2_HB_MSG_HDR, UW2_HB_KIND_CHOICE, NULL, 0u);
    for (i = 0u; i < 4u; i++) {
        (void)snprintf(hb->list_labels[i], sizeof hb->list_labels[i], "%s",
                       names[i]);
    }
    hb->choice_items = 4u;
    hb->choice_epoch++;
    hb->phase = PH_RES;
    hb->input_max = 0u;
}

static uint8_t *hb_supply(uw2_hb_state *hb, const uw2_hb_env *e)
{
    return e->slot + UW2_HB_OFS_SUPPLY +
           (size_t)hb->selected_slot * UW2_HB_SUPPLY_SIZE;
}

static unsigned hb_u16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static void hb_wr16(uint8_t *p, unsigned v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static unsigned hb_capacity(const uw2_hb_env *e, unsigned ship_slot)
{
    const uint8_t *fl = hb_fleet(e);
    const uint8_t *ss;
    const uint8_t *inst;

    if (fl == NULL) {
        return 0u;
    }
    ss = fl + UW2_HB_FLEET_SHIPS + (size_t)ship_slot * UW2_HB_SHIP_SLOT;
    inst = e->slot + UW2_HB_OFS_INST +
           (size_t)ss[UW2_HB_SHIP_INST] * UW2_HB_INST_SIZE;
    return hb_u16(inst + UW2_HB_INST_CAP);
}

static unsigned hb_used(const uint8_t *sup)
{
    unsigned used = hb_u16(sup + UW2_HB_SUP_WATER) / 10u +
                    hb_u16(sup + UW2_HB_SUP_FOOD) / 10u +
                    hb_u16(sup + UW2_HB_SUP_LUMBER) +
                    hb_u16(sup + UW2_HB_SUP_SHOT);
    unsigned c;

    for (c = 0u; c < UW2_HB_GOODS_N; c++) {
        if (sup[UW2_HB_SUP_HAVE + c] != 0xFFu) {
            used += hb_u16(sup + UW2_HB_SUP_GOODS + 2u * c);
        }
    }
    return used;
}

static unsigned hb_price(const uw2_hb_env *e, unsigned resource)
{
    unsigned base, modifier;

    if (resource == 0u) {
        return 0u;
    }
    if (e->port >= 100u) {
        /* Supply port: metarecord history is not stored in the save;
         * documented initial fallback (before the first regular
         * port) — Food 31, Lumber 147, Shot 186. [G] */
        return (resource == 1u) ? 31u : ((resource == 2u) ? 147u : 186u);
    }
    base = (resource == 1u) ? 20u : ((resource == 2u) ? 90u : 120u);
    modifier = e->slot[UW2_HB_OFS_META + (size_t)e->port * UW2_HB_META_SIZE +
                       ((resource == 2u) ? UW2_HB_META_LUMBER
                                         : UW2_HB_META_FOODSHOT)];
    return (base * (modifier + 50u)) / 100u;
}

static unsigned hb_amount(const uint8_t *sup, unsigned resource)
{
    if (resource == 0u) {
        return hb_u16(sup + UW2_HB_SUP_WATER) / 10u;
    }
    if (resource == 1u) {
        return hb_u16(sup + UW2_HB_SUP_FOOD) / 10u;
    }
    if (resource == 2u) {
        return hb_u16(sup + UW2_HB_SUP_LUMBER);
    }
    return hb_u16(sup + UW2_HB_SUP_SHOT);
}

static void hb_open_res_choice(uw2_hb_state *hb, const uw2_hb_env *e,
                               unsigned resource)
{
    const uint8_t *sup = hb_supply(hb, e);
    unsigned price = hb_price(e, resource);
    unsigned maximum = 0u;
    hb_arg args[2];
    unsigned nargs = 0u;

    hb->resource = resource;
    hb->price = price;
    if (hb->mode == 0u) {                        /* Load */
        unsigned freecap = hb_capacity(e, hb->selected_slot);
        unsigned used = hb_used(sup);
        uint32_t gold = hb_gold(e->slot);

        freecap = (freecap > used) ? (freecap - used) : 0u;
        if (price > 0u && gold < price) {
            hb_show(hb, e, UW2_HB_MSG_NO_GOLD, UW2_HB_KIND_MSG, NULL, 0u);
            hb->phase = PH_NOGOLD;
            hb->input_max = 0u;
            return;
        }
        maximum = (price == 0u) ? freecap
                                : ((gold / price < freecap)
                                       ? gold / price
                                       : freecap);
        if (resource == 0u) {
            hb_arg_n(&args[0], (long)maximum);
            nargs = 1u;
            hb_show(hb, e, UW2_HB_MSG_WATER, UW2_HB_KIND_NUM, args, nargs);
        } else {
            hb_arg_n(&args[0], (long)price);
            hb_arg_n(&args[1], (long)maximum);
            nargs = 2u;
            hb_show(hb, e, (resource == 1u) ? UW2_HB_MSG_FOOD
                                            : ((resource == 2u)
                                                   ? UW2_HB_MSG_LUMBER
                                                   : UW2_HB_MSG_SHOT),
                    UW2_HB_KIND_NUM, args, nargs);
        }
    } else {                                     /* Unload */
        maximum = hb_amount(sup, resource);
        hb_arg_s(&args[0], (resource == 2u) ? "planks" : "barrels");
        hb_arg_n(&args[1], (long)maximum);
        hb_show(hb, e, UW2_HB_MSG_DUMP, UW2_HB_KIND_NUM, args, 2u);
    }
    hb->maximum = maximum;
    hb->input_max = maximum;
    hb->phase = PH_QTY;
}

/* --- Moor: Store / Commission / Exchange ------------------------------- */

static uint8_t *hb_supply_rec(const uw2_hb_env *e, unsigned record)
{
    return e->slot + UW2_HB_OFS_SUPPLY +
           (size_t)record * UW2_HB_SUPPLY_SIZE;
}

static uint8_t *hb_active_ship(const uw2_hb_env *e, unsigned slot)
{
    const uint8_t *fl = hb_fleet(e);

    if (fl == NULL) {
        return NULL;
    }
    return (uint8_t *)fl + UW2_HB_FLEET_SHIPS +
           (size_t)slot * UW2_HB_SHIP_SLOT;
}

static uint8_t *hb_reserve_ship(const uw2_hb_env *e, unsigned slot)
{
    return e->slot + UW2_HB_OF_RESERVE +
           (size_t)slot * UW2_HB_SHIP_SLOT;
}

static unsigned hb_active_count(const uw2_hb_env *e, int skip_flagship)
{
    const uint8_t *fl = hb_fleet(e);
    unsigned n = 0u;
    unsigned i;

    if (fl == NULL) {
        return 0u;
    }
    for (i = 0u; i < UW2_HB_MAX_SHIPS; i++) {
        const uint8_t *ss = fl + UW2_HB_FLEET_SHIPS +
                            (size_t)i * UW2_HB_SHIP_SLOT;

        if (ss[0] == 0xFFu ||
            (ss[UW2_HB_SHIP_FLAGS] & UW2_HB_SHIP_ON_MASK) !=
                UW2_HB_SHIP_ON) {
            continue;
        }
        if (skip_flagship &&
            hb_supply_rec(e, i)[0x1Bu] == (uint8_t)e->hero) {
            continue;
        }
        n++;
    }
    return n;
}

static unsigned hb_roster_count(const uw2_hb_env *e)
{
    unsigned n = 0u;
    unsigned i;

    for (i = 0u; i < UW2_HB_MATE_ROSTER_N; i++) {
        if (e->slot[UW2_HB_OF_MATE_ROSTER + i] != 0xFFu) {
            n++;
        }
    }
    return n;
}

/* 0xFC4:0x2FE9: the protagonist, if he is not the captain of an active ship;
 * otherwise the first roster sailor with duty > 2 (not the captain). */
static int hb_choose_captain(const uw2_hb_env *e, unsigned *captain)
{
    const uint8_t *fl = hb_fleet(e);
    unsigned i;
    int hero_busy = 0;

    if (fl != NULL) {
        for (i = 0u; i < UW2_HB_MAX_SHIPS; i++) {
            const uint8_t *ss = fl + UW2_HB_FLEET_SHIPS +
                                (size_t)i * UW2_HB_SHIP_SLOT;

            if (ss[0] == 0xFFu ||
                (ss[UW2_HB_SHIP_FLAGS] & UW2_HB_SHIP_ON_MASK) !=
                    UW2_HB_SHIP_ON) {
                continue;
            }
            if (hb_supply_rec(e, i)[0x1Bu] == (uint8_t)e->hero) {
                hero_busy = 1;
                break;
            }
        }
    }
    if (!hero_busy) {
        *captain = e->hero;
        return 1;
    }
    for (i = 0u; i < UW2_HB_MATE_ROSTER_N; i++) {
        unsigned id = e->slot[UW2_HB_OF_MATE_ROSTER + i];

        if (id == 0xFFu || id >= UW2_HB_SAILORS) {
            continue;
        }
        if (e->slot[UW2_HB_OFS_SAILOR +
                    (size_t)id * UW2_HB_SAILOR_SIZE +
                    UW2_HB_SAILOR_DUTY] > 2u) {
            *captain = id;
            return 1;
        }
    }
    return 0;
}

static void hb_dock_info(const uw2_hb_env *e, unsigned *docked,
                         unsigned *capacity)
{
    unsigned d = 0u, unused = 0u;
    const unsigned marker = (unsigned)(e->port | 0x80u) & 0xFFu;
    unsigned i;

    for (i = 0u; i < UW2_HB_RESERVE_N; i++) {
        const uint8_t *ss = e->slot + UW2_HB_OF_RESERVE +
                            (size_t)i * UW2_HB_SHIP_SLOT;
        const unsigned st = ss[UW2_HB_SHIP_STATUS] & UW2_HB_SHIP_ON_MASK;

        if (st == UW2_HB_SHIP_ON &&
            hb_supply_rec(e, i + UW2_HB_MAX_SHIPS)[0x1Bu] ==
                (uint8_t)marker) {
            d++;
        } else if (st != UW2_HB_SHIP_ON && st != UW2_HB_SHIP_OFF) {
            unused++;
        }
    }
    *docked = d;
    *capacity = (d + unused < 5u) ? (d + unused) : 5u;
}

/* Collect ships docked at this port; «N: name» labels. */
static void hb_gather_docked(uw2_hb_state *hb, const uw2_hb_env *e)
{
    const unsigned marker = (unsigned)(e->port | 0x80u) & 0xFFu;
    unsigned unused = 0u;
    unsigned n = 0u;
    unsigned i;

    memset(hb->list_labels, 0, sizeof hb->list_labels);
    for (i = 0u; i < UW2_HB_RESERVE_N; i++) {
        const uint8_t *ss = e->slot + UW2_HB_OF_RESERVE +
                            (size_t)i * UW2_HB_SHIP_SLOT;
        const unsigned st = ss[UW2_HB_SHIP_STATUS] & UW2_HB_SHIP_ON_MASK;
        const unsigned record = i + UW2_HB_MAX_SHIPS;

        if (st == UW2_HB_SHIP_ON &&
            hb_supply_rec(e, record)[0x1Bu] == (uint8_t)marker) {
            const uint8_t *inst = e->slot + UW2_HB_OFS_INST +
                                  (size_t)ss[UW2_HB_SHIP_INST] *
                                      UW2_HB_INST_SIZE;
            char name[20];
            size_t len = 0u;

            while (len + 1u < sizeof name && len < 16u &&
                   inst[len] != 0u) {
                name[len] = (char)inst[len];
                len++;
            }
            name[len] = '\0';
            hb->list_ids[n] = record;
            (void)snprintf(hb->list_labels[n],
                           sizeof hb->list_labels[n], "%u: %s",
                           n + 1u, name);
            n++;
        } else if (st != UW2_HB_SHIP_ON && st != UW2_HB_SHIP_OFF) {
            unused++;
        }
    }
    hb->ship_n = n;
    hb->mo_docked_n = n;
    hb->mo_capacity = (n + unused < 5u) ? (n + unused) : 5u;
}

/* 0x30555: swap of a 9-byte ship slot and a 0x1E supply record
 * between an active fleet slot (0..9) and a reserve record (10..39). */
static void hb_swap_slots(uw2_hb_state *hb, const uw2_hb_env *e,
                          unsigned active_slot, unsigned record)
{
    uint8_t *a;
    uint8_t *r;
    uint8_t t9[UW2_HB_SHIP_SLOT];
    uint8_t tsup[UW2_HB_SUPPLY_SIZE];

    (void)hb;
    if (active_slot >= UW2_HB_MAX_SHIPS || record < UW2_HB_MAX_SHIPS ||
        record >= UW2_HB_MAX_SHIPS + UW2_HB_RESERVE_N) {
        return;
    }
    a = hb_active_ship(e, active_slot);
    r = hb_reserve_ship(e, record - UW2_HB_MAX_SHIPS);
    if (a == NULL || r == NULL) {
        return;
    }
    memcpy(t9, a, sizeof t9);
    memcpy(a, r, sizeof t9);
    memcpy(r, t9, sizeof t9);
    a = hb_supply_rec(e, active_slot);
    r = hb_supply_rec(e, record);
    memcpy(tsup, a, sizeof tsup);
    memcpy(a, r, sizeof tsup);
    memcpy(r, tsup, sizeof tsup);
}

static void hb_moor_store(uw2_hb_state *hb, const uw2_hb_env *e);
static void hb_moor_commission(uw2_hb_state *hb, const uw2_hb_env *e);
static void hb_moor_exchange(uw2_hb_state *hb, const uw2_hb_env *e);

static void hb_moor_menu(uw2_hb_state *hb, const uw2_hb_env *e)
{
    unsigned docked, capacity;
    hb_arg a[2];

    hb_dock_info(e, &docked, &capacity);
    hb->mo_docked_n = docked;
    hb->mo_capacity = capacity;
    if (docked > 0u) {
        hb_arg_n(&a[0], (long)docked);
        hb_arg_n(&a[1], (long)capacity);
        hb_show(hb, e, UW2_HB_MSG_MOOR_KEEP, UW2_HB_KIND_CHOICE, a, 2u);
    } else {
        hb_arg_n(&a[0], (long)capacity);
        hb_show(hb, e, UW2_HB_MSG_MOOR_NONE, UW2_HB_KIND_CHOICE, a, 1u);
    }
    (void)snprintf(hb->list_labels[0], sizeof hb->list_labels[0], "%s",
                   "Store");
    (void)snprintf(hb->list_labels[1], sizeof hb->list_labels[1], "%s",
                   "Commission");
    (void)snprintf(hb->list_labels[2], sizeof hb->list_labels[2], "%s",
                   "Exchange");
    hb->choice_items = 3u;
    hb->choice_epoch++;
    hb->input_max = 0u;
    hb->phase = PH_MOOR_MENU;
}

static void hb_moor_store(uw2_hb_state *hb, const uw2_hb_env *e)
{
    unsigned docked, capacity;

    if (hb_active_count(e, 0) == 0u) {
        hb_moor_menu(hb, e);
        return;
    }
    if (hb_gather_active(hb, e, 1) == 0u) {
        hb_show(hb, e, UW2_HB_MSG_MOOR_ONLY, UW2_HB_KIND_MSG, NULL, 0u);
        hb->phase = PH_MOOR_MSG;
        return;
    }
    hb_dock_info(e, &docked, &capacity);
    if (docked >= capacity) {
        hb_show(hb, e, UW2_HB_MSG_MOOR_FULL, UW2_HB_KIND_MSG, NULL, 0u);
        hb->phase = PH_MOOR_MSG;
        return;
    }
    hb_show(hb, e, UW2_HB_MSG_MOOR_WHICH, UW2_HB_KIND_LIST, NULL, 0u);
    hb->list_type = 7u;
    hb->list_count = hb->ship_n;
    hb->list_cursor = 0u;
    hb->list_scroll = 0u;
    hb->input_max = 0u;
    hb->phase = PH_MOOR_STORE_LIST;
}

static void hb_store_do(uw2_hb_state *hb, const uw2_hb_env *e)
{
    unsigned free_slot = 0xFFFFu;
    unsigned i;
    unsigned active_slot = hb->selected_slot;
    unsigned record;
    uint8_t *as;
    uint8_t *rs;
    uint8_t *a_ship;
    uint8_t *r_ship;
    unsigned cap;

    for (i = 0u; i < UW2_HB_RESERVE_N; i++) {
        const uint8_t *ss = e->slot + UW2_HB_OF_RESERVE +
                            (size_t)i * UW2_HB_SHIP_SLOT;
        const unsigned st = ss[UW2_HB_SHIP_STATUS] & UW2_HB_SHIP_ON_MASK;

        if (st != UW2_HB_SHIP_ON && st != UW2_HB_SHIP_OFF) {
            free_slot = i;
            break;
        }
    }
    if (free_slot == 0xFFFFu) {
        hb_show(hb, e, UW2_HB_MSG_MOOR_FULL, UW2_HB_KIND_MSG, NULL, 0u);
        hb->phase = PH_MOOR_MSG;
        return;
    }
    record = free_slot + UW2_HB_MAX_SHIPS;
    hb_swap_slots(hb, e, active_slot, record);
    as = hb_supply_rec(e, active_slot);
    rs = hb_supply_rec(e, record);
    as[0x1Bu] = 0xFFu;
    as[0x1Cu] = 0u;
    rs[0x1Cu] = 0u;
    cap = rs[0x1Bu];
    if (cap < UW2_HB_SAILORS && cap != e->hero) {
        e->slot[UW2_HB_OFS_SAILOR + (size_t)cap * UW2_HB_SAILOR_SIZE +
                UW2_HB_SAILOR_DUTY] = UW2_HB_DUTY_NAV;
    }
    rs[0x1Bu] = (uint8_t)(e->port | 0x80u);
    a_ship = hb_active_ship(e, active_slot);
    r_ship = hb_reserve_ship(e, free_slot);
    if (a_ship != NULL) {
        a_ship[0] = 0u;
        a_ship[1] = 0u;
    }
    if (r_ship != NULL) {
        r_ship[0] = 0u;
        r_ship[1] = 0u;
    }
    hb_show(hb, e, UW2_HB_MSG_MOOR_STORED, UW2_HB_KIND_MSG, NULL, 0u);
    hb->phase = PH_MOOR_MSG;
}

static void hb_moor_commission(uw2_hb_state *hb, const uw2_hb_env *e)
{
    unsigned active, roster, limit, cap;

    hb_gather_docked(hb, e);
    if (hb->mo_docked_n == 0u) {
        hb_show(hb, e, UW2_HB_MSG_MOOR_NODOCK, UW2_HB_KIND_MSG, NULL, 0u);
        hb->phase = PH_MOOR_MSG;
        return;
    }
    active = hb_active_count(e, 0);
    roster = hb_roster_count(e);
    limit = (roster + 1u < 10u) ? roster + 1u : 10u;
    if (active >= limit || !hb_choose_captain(e, &cap)) {
        hb_show(hb, e, UW2_HB_MSG_MOOR_NOMATE, UW2_HB_KIND_MSG, NULL, 0u);
        hb->phase = PH_MOOR_MSG;
        return;
    }
    hb_show(hb, e, UW2_HB_MSG_MOOR_COMM, UW2_HB_KIND_LIST, NULL, 0u);
    hb->list_type = 7u;
    hb->list_count = hb->ship_n;
    hb->list_cursor = 0u;
    hb->list_scroll = 0u;
    hb->input_max = 0u;
    hb->phase = PH_MOOR_COMM_LIST;
}

static void hb_commission_do(uw2_hb_state *hb, const uw2_hb_env *e)
{
    unsigned free_slot = 0xFFFFu;
    unsigned i;
    unsigned record = hb->mo_selected_record;
    unsigned cap;
    uint8_t *as;
    uint8_t *rs;
    uint8_t *a_ship;
    uint8_t *r_ship;

    for (i = 0u; i < UW2_HB_MAX_SHIPS; i++) {
        const uint8_t *ss = hb_active_ship(e, i);

        if (ss != NULL &&
            (ss[UW2_HB_SHIP_FLAGS] & UW2_HB_SHIP_ON_MASK) !=
                UW2_HB_SHIP_ON) {
            free_slot = i;
            break;
        }
    }
    if (free_slot == 0xFFFFu || !hb_choose_captain(e, &cap)) {
        hb_show(hb, e, UW2_HB_MSG_MOOR_NOMATE, UW2_HB_KIND_MSG, NULL, 0u);
        hb->phase = PH_MOOR_MSG;
        return;
    }
    hb_swap_slots(hb, e, free_slot, record);
    as = hb_supply_rec(e, free_slot);
    rs = hb_supply_rec(e, record);
    as[0x1Cu] = 0u;
    as[0x1Bu] = (uint8_t)cap;
    rs[0x1Cu] = 0u;
    rs[0x1Bu] = (uint8_t)(e->port | 0x80u);
    a_ship = hb_active_ship(e, free_slot);
    r_ship = hb_reserve_ship(e, record - UW2_HB_MAX_SHIPS);
    if (a_ship != NULL) {
        a_ship[0] = 0u;
        a_ship[1] = 0u;
    }
    if (r_ship != NULL) {
        r_ship[0] = 0u;
        r_ship[1] = 0u;
    }
    if (cap < UW2_HB_SAILORS) {
        e->slot[UW2_HB_OFS_SAILOR + (size_t)cap * UW2_HB_SAILOR_SIZE +
                UW2_HB_SAILOR_DUTY] = UW2_HB_DUTY_CAPTAIN;
    }
    hb_show(hb, e, UW2_HB_MSG_MOOR_READY, UW2_HB_KIND_MSG, NULL, 0u);
    hb->phase = PH_MOOR_MSG;
}

static void hb_moor_exchange(uw2_hb_state *hb, const uw2_hb_env *e)
{
    unsigned docked, capacity;

    if (hb_active_count(e, 0) == 0u) {
        hb_moor_menu(hb, e);
        return;
    }
    hb_dock_info(e, &docked, &capacity);
    if (docked == 0u) {
        hb_show(hb, e, UW2_HB_MSG_MOOR_NODOCK, UW2_HB_KIND_MSG, NULL, 0u);
        hb->phase = PH_MOOR_MSG;
        return;
    }
    if (hb_gather_active(hb, e, 0) == 0u) {
        hb_moor_menu(hb, e);
        return;
    }
    hb_show(hb, e, UW2_HB_MSG_MOOR_WHICH, UW2_HB_KIND_LIST, NULL, 0u);
    hb->list_type = 7u;
    hb->list_count = hb->ship_n;
    hb->list_cursor = 0u;
    hb->list_scroll = 0u;
    hb->input_max = 0u;
    hb->phase = PH_MOOR_EXCH_OUT;
}

static void hb_exchange_do(uw2_hb_state *hb, const uw2_hb_env *e)
{
    unsigned active_slot = hb->selected_slot;
    unsigned record = hb->mo_selected_record;
    uint8_t *a_ship = hb_active_ship(e, active_slot);
    uint8_t *in_ship = hb_reserve_ship(e, record - UW2_HB_MAX_SHIPS);
    uint8_t *as;
    uint8_t *rs;
    unsigned out_crew = 0u, in_max = 0u, new_crew;

    if (a_ship != NULL) {
        out_crew = hb_u16(a_ship);
    }
    if (in_ship != NULL) {
        const uint8_t *inst = e->slot + UW2_HB_OFS_INST +
                              (size_t)in_ship[UW2_HB_SHIP_INST] *
                                  UW2_HB_INST_SIZE;

        in_max = hb_u16(inst + UW2_HB_INST_MAXCREW);
    }
    hb_swap_slots(hb, e, active_slot, record);
    a_ship = hb_active_ship(e, active_slot);
    in_ship = hb_reserve_ship(e, record - UW2_HB_MAX_SHIPS);
    as = hb_supply_rec(e, active_slot);
    rs = hb_supply_rec(e, record);
    new_crew = (out_crew < in_max) ? out_crew : in_max;
    if (a_ship != NULL) {
        a_ship[0] = (uint8_t)(new_crew & 0xFFu);
        a_ship[1] = (uint8_t)((new_crew >> 8) & 0xFFu);
    }
    if (in_ship != NULL) {
        in_ship[0] = 0u;
        in_ship[1] = 0u;
    }
    as[0x1Cu] = rs[0x1Cu];
    rs[0x1Cu] = 0u;
    as[0x1Bu] = rs[0x1Bu];
    rs[0x1Bu] = (uint8_t)(e->port | 0x80u);
    hb_show(hb, e, UW2_HB_MSG_MOOR_SWAP, UW2_HB_KIND_MSG, NULL, 0u);
    hb->phase = PH_MOOR_MSG;
}

void uw2_hb_reset(uw2_hb_state *hb)
{
    if (hb != NULL) {
        memset(hb, 0, sizeof *hb);
    }
}

unsigned uw2_hb_begin(uw2_hb_state *hb, const uw2_hb_env *env,
                      unsigned command)
{
    if (hb == NULL || env == NULL || env->slot == NULL) {
        return UW2_HB_OUT_DONE;
    }
    uw2_hb_reset(hb);
    if (command == UW2_HB_CMD_SUPPLY) {
        if (hb_gather(hb, env) == 0u) {
            return UW2_HB_OUT_DONE;
        }
        hb->active = 1;
        hb->command = command;
        hb->mode = 0u;
        hb_open_mode(hb, env);
        return UW2_HB_OUT_STILL;
    }
    if (command == UW2_HB_CMD_MOOR) {
        hb->active = 1;
        hb->command = command;
        hb_moor_menu(hb, env);
        return UW2_HB_OUT_STILL;
    }
    return UW2_HB_OUT_DONE;
}

unsigned uw2_hb_advance(uw2_hb_state *hb, const uw2_hb_env *env)
{
    if (hb == NULL || env == NULL || !hb->active) {
        return UW2_HB_OUT_DONE;
    }
    if (hb->phase == PH_NOGOLD) {
        hb_open_mode(hb, env);
        return UW2_HB_OUT_STILL;
    }
    if (hb->phase == PH_MOOR_MSG) {
        hb_moor_menu(hb, env);
        return hb->active ? UW2_HB_OUT_STILL : UW2_HB_OUT_DONE;
    }
    hb_finish(hb);
    return UW2_HB_OUT_DONE;
}

unsigned uw2_hb_input(uw2_hb_state *hb, const uw2_hb_env *env, uint32_t value)
{
    uint8_t *sup;
    unsigned resource;
    unsigned quantity = (unsigned)value;

    if (hb == NULL || env == NULL || env->slot == NULL || !hb->active ||
        hb->kind != UW2_HB_KIND_NUM || hb->phase != PH_QTY) {
        return UW2_HB_OUT_DONE;
    }
    if (quantity > hb->maximum) {
        return UW2_HB_OUT_STILL;
    }
    if (quantity == 0u) {
        hb_open_mode(hb, env);
        return UW2_HB_OUT_STILL;
    }
    sup = hb_supply(hb, env);
    resource = hb->resource;
    if (hb->mode == 0u) {                        /* Load */
        if (resource == 0u) {
            hb_wr16(sup + UW2_HB_SUP_WATER,
                    hb_u16(sup + UW2_HB_SUP_WATER) + quantity * 10u);
        } else if (resource == 1u) {
            hb_wr16(sup + UW2_HB_SUP_FOOD,
                    hb_u16(sup + UW2_HB_SUP_FOOD) + quantity * 10u);
        } else if (resource == 2u) {
            hb_wr16(sup + UW2_HB_SUP_LUMBER,
                    hb_u16(sup + UW2_HB_SUP_LUMBER) + quantity);
        } else {
            hb_wr16(sup + UW2_HB_SUP_SHOT,
                    hb_u16(sup + UW2_HB_SUP_SHOT) + quantity);
        }
        if (hb->price > 0u) {
            hb_gold_store(env->slot,
                          hb_gold(env->slot) - (uint32_t)hb->price * quantity);
        }
    } else {                                     /* Unload */
        if (resource == 0u) {
            hb_wr16(sup + UW2_HB_SUP_WATER,
                    hb_u16(sup + UW2_HB_SUP_WATER) - quantity * 10u);
        } else if (resource == 1u) {
            hb_wr16(sup + UW2_HB_SUP_FOOD,
                    hb_u16(sup + UW2_HB_SUP_FOOD) - quantity * 10u);
        } else if (resource == 2u) {
            hb_wr16(sup + UW2_HB_SUP_LUMBER,
                    hb_u16(sup + UW2_HB_SUP_LUMBER) - quantity);
        } else {
            hb_wr16(sup + UW2_HB_SUP_SHOT,
                    hb_u16(sup + UW2_HB_SUP_SHOT) - quantity);
        }
    }
    hb_open_mode(hb, env);
    return UW2_HB_OUT_STILL;
}

unsigned uw2_hb_answer(uw2_hb_state *hb, const uw2_hb_env *env, int yes)
{
    if (hb == NULL || env == NULL || !hb->active ||
        hb->kind != UW2_HB_KIND_YN) {
        return UW2_HB_OUT_DONE;
    }
    if (hb->phase == PH_MOOR_STORE_CONFIRM) {
        if (!yes) {
            hb_moor_store(hb, env);
        } else {
            hb_store_do(hb, env);
        }
        return hb->active ? UW2_HB_OUT_STILL : UW2_HB_OUT_DONE;
    }
    if (hb->phase == PH_MOOR_COMM_CONFIRM) {
        if (!yes) {
            hb_moor_commission(hb, env);
        } else {
            hb_commission_do(hb, env);
        }
        return hb->active ? UW2_HB_OUT_STILL : UW2_HB_OUT_DONE;
    }
    if (hb->phase == PH_MOOR_EXCH_CONFIRM) {
        if (!yes) {
            hb_moor_exchange(hb, env);
        } else {
            hb_exchange_do(hb, env);
        }
        return hb->active ? UW2_HB_OUT_STILL : UW2_HB_OUT_DONE;
    }
    return UW2_HB_OUT_DONE;
}

unsigned uw2_hb_list_select(uw2_hb_state *hb, const uw2_hb_env *env,
                            int index)
{
    hb_arg a[1];

    if (hb == NULL || env == NULL || !hb->active ||
        hb->kind != UW2_HB_KIND_LIST) {
        return UW2_HB_OUT_DONE;
    }
    if (hb->phase == PH_SHIP) {
        if (index < 0) {
            hb_open_mode(hb, env);
            return UW2_HB_OUT_STILL;
        }
        if ((unsigned)index >= hb->ship_n) {
            return UW2_HB_OUT_STILL;
        }
        hb->selected_slot = hb->ship_slot[index];
        hb_open_res(hb, env);
        return UW2_HB_OUT_STILL;
    }
    if (hb->phase == PH_MOOR_STORE_LIST) {
        unsigned crew;
        uint8_t *ss;

        if (index < 0) {
            hb_moor_menu(hb, env);
            return hb->active ? UW2_HB_OUT_STILL : UW2_HB_OUT_DONE;
        }
        if ((unsigned)index >= hb->ship_n) {
            return UW2_HB_OUT_STILL;
        }
        hb->selected_slot = hb->list_ids[index];
        ss = hb_active_ship(env, hb->selected_slot);
        crew = (ss != NULL) ? hb_u16(ss) : 0u;
        if (crew > 0u) {
            hb_arg_n(&a[0], (long)crew);
            hb_show(hb, env, UW2_HB_MSG_MOOR_MEN, UW2_HB_KIND_YN, a, 1u);
        } else {
            hb_show(hb, env, 201u, UW2_HB_KIND_YN, NULL, 0u);
        }
        hb->phase = PH_MOOR_STORE_CONFIRM;
        return UW2_HB_OUT_STILL;
    }
    if (hb->phase == PH_MOOR_COMM_LIST) {
        if (index < 0) {
            hb_moor_menu(hb, env);
            return hb->active ? UW2_HB_OUT_STILL : UW2_HB_OUT_DONE;
        }
        if ((unsigned)index >= hb->ship_n) {
            return UW2_HB_OUT_STILL;
        }
        hb->mo_selected_record = hb->list_ids[index];
        hb_show(hb, env, 201u, UW2_HB_KIND_YN, NULL, 0u);
        hb->phase = PH_MOOR_COMM_CONFIRM;
        return UW2_HB_OUT_STILL;
    }
    if (hb->phase == PH_MOOR_EXCH_OUT) {
        if (index < 0) {
            hb_moor_menu(hb, env);
            return hb->active ? UW2_HB_OUT_STILL : UW2_HB_OUT_DONE;
        }
        if ((unsigned)index >= hb->ship_n) {
            return UW2_HB_OUT_STILL;
        }
        hb->selected_slot = hb->list_ids[index];
        hb_gather_docked(hb, env);
        if (hb->mo_docked_n == 0u) {
            hb_show(hb, env, UW2_HB_MSG_MOOR_NODOCK, UW2_HB_KIND_MSG,
                    NULL, 0u);
            hb->phase = PH_MOOR_MSG;
            return UW2_HB_OUT_STILL;
        }
        hb_show(hb, env, UW2_HB_MSG_MOOR_COMM, UW2_HB_KIND_LIST, NULL, 0u);
        hb->list_type = 7u;
        hb->list_count = hb->ship_n;
        hb->list_cursor = 0u;
        hb->list_scroll = 0u;
        hb->input_max = 0u;
        hb->phase = PH_MOOR_EXCH_IN;
        return UW2_HB_OUT_STILL;
    }
    if (hb->phase == PH_MOOR_EXCH_IN) {
        uint8_t *out_ship;
        uint8_t *in_ship;
        unsigned out_crew;
        unsigned in_max = 0u;
        unsigned excess = 0u;

        if (index < 0) {
            hb_moor_menu(hb, env);
            return hb->active ? UW2_HB_OUT_STILL : UW2_HB_OUT_DONE;
        }
        if ((unsigned)index >= hb->ship_n) {
            return UW2_HB_OUT_STILL;
        }
        hb->mo_selected_record = hb->list_ids[index];
        out_ship = hb_active_ship(env, hb->selected_slot);
        out_crew = (out_ship != NULL) ? hb_u16(out_ship) : 0u;
        in_ship = hb_reserve_ship(env,
                                  hb->mo_selected_record - UW2_HB_MAX_SHIPS);
        if (in_ship != NULL) {
            const uint8_t *inst = env->slot + UW2_HB_OFS_INST +
                                  (size_t)in_ship[UW2_HB_SHIP_INST] *
                                      UW2_HB_INST_SIZE;

            in_max = hb_u16(inst + UW2_HB_INST_MAXCREW);
        }
        if (out_crew > in_max) {
            excess = out_crew - in_max;
        }
        if (excess > 0u) {
            hb_arg_n(&a[0], (long)excess);
            hb_show(hb, env, UW2_HB_MSG_MOOR_MEN, UW2_HB_KIND_YN, a, 1u);
        } else {
            hb_show(hb, env, 201u, UW2_HB_KIND_YN, NULL, 0u);
        }
        hb->phase = PH_MOOR_EXCH_CONFIRM;
        return UW2_HB_OUT_STILL;
    }
    return UW2_HB_OUT_DONE;
}

unsigned uw2_hb_choose(uw2_hb_state *hb, const uw2_hb_env *env, int index)
{
    if (hb == NULL || env == NULL || !hb->active ||
        hb->kind != UW2_HB_KIND_CHOICE) {
        return UW2_HB_OUT_DONE;
    }
    if (hb->phase == PH_MODE) {
        if (index < 0) {
            hb_finish(hb);
            return UW2_HB_OUT_DONE;
        }
        if (index == 0 || index == 1) {
            hb->mode = (unsigned)index;
            hb_open_ships(hb, env);
        }
        return UW2_HB_OUT_STILL;
    }
    if (hb->phase == PH_RES) {
        if (index < 0) {
            hb_open_mode(hb, env);
            return UW2_HB_OUT_STILL;
        }
        if (index >= 0 && index < 4) {
            hb_open_res_choice(hb, env, (unsigned)index);
        }
        return UW2_HB_OUT_STILL;
    }
    if (hb->phase == PH_MOOR_MENU) {
        if (index < 0) {
            hb_finish(hb);
            return UW2_HB_OUT_DONE;
        }
        if (index == 0) {
            hb_moor_store(hb, env);
        } else if (index == 1) {
            hb_moor_commission(hb, env);
        } else if (index == 2) {
            hb_moor_exchange(hb, env);
        }
        return hb->active ? UW2_HB_OUT_STILL : UW2_HB_OUT_DONE;
    }
    return UW2_HB_OUT_DONE;
}

unsigned uw2_hb_cancel(uw2_hb_state *hb, const uw2_hb_env *env)
{
    if (hb == NULL || env == NULL || !hb->active) {
        return UW2_HB_OUT_DONE;
    }
    if (hb->command == UW2_HB_CMD_MOOR) {
        if (hb->phase == PH_MOOR_MENU) {
            hb_finish(hb);
            return UW2_HB_OUT_DONE;
        }
        if (hb->phase == PH_MOOR_MSG) {
            return uw2_hb_advance(hb, env);
        }
        if (hb->phase == PH_MOOR_STORE_LIST ||
            hb->phase == PH_MOOR_COMM_LIST ||
            hb->phase == PH_MOOR_EXCH_OUT ||
            hb->phase == PH_MOOR_EXCH_IN) {
            hb_moor_menu(hb, env);
            return hb->active ? UW2_HB_OUT_STILL : UW2_HB_OUT_DONE;
        }
        if (hb->kind == UW2_HB_KIND_YN) {
            return uw2_hb_answer(hb, env, 0);
        }
        hb_finish(hb);
        return UW2_HB_OUT_DONE;
    }
    if (hb->kind == UW2_HB_KIND_CHOICE && hb->phase == PH_MODE) {
        hb_finish(hb);
        return UW2_HB_OUT_DONE;
    }
    if (hb->kind == UW2_HB_KIND_CHOICE && hb->phase == PH_RES) {
        hb_open_mode(hb, env);
        return UW2_HB_OUT_STILL;
    }
    if (hb->kind == UW2_HB_KIND_LIST || hb->kind == UW2_HB_KIND_NUM) {
        hb_open_mode(hb, env);
        return UW2_HB_OUT_STILL;
    }
    if (hb->kind == UW2_HB_KIND_MSG) {
        return uw2_hb_advance(hb, env);
    }
    hb_finish(hb);
    return UW2_HB_OUT_DONE;
}

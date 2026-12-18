/* uw2_market.c - port market (Buy / Sell / Rate). [D] doc-first, session 25.
 *
 * Rule source: Johanli_161226/.../game-details/buildings.md, section
 * «Market command dialogue»; oracle: dialog-system/scripts/ordinary-dialogue.ts
 * (marketGoods, marketBuyCommand, marketSellCommand, marketRateCommand).
 * Spot-checked against our MAIN.EXE (addresses are image addresses, without 0x5600):
 *   0x24894 goods category, 0x248E3 buy price by list slot,
 *   0x248B7 Tax Free Permit, 0x2480F pre-check (26/27/28),
 *   0x247B8 «place + empty slot», 0x24B52 haggling (F/T/C, 851/852),
 *   0x24971 ship selection + quantity, 0x24D36 Buy list,
 *   0x24AC3/0x253E6 rate adjustments. No SDL, slot and data only.
 */
#include "uw2_market.h"

#include <stdio.h>
#include <string.h>

#include "uw2_font.h" /* UW2_DS_OFFSET */

/* ------------------------------------------------------------- phases ---- */
enum {
    PH_NONE = 0,
    /* Buy */
    PH_GOODS = 1,
    PH_B22,
    PH_BASSESS,
    PH_BYN,
    PH_BOFFER,
    PH_B11,
    PH_B12,
    PH_B851,
    PH_B852,
    PH_B10,
    PH_BSHIP,
    PH_BQTY,
    PH_BEND,
    PH_BEMPTY,
    /* Sell */
    PH_SSHIP = 20,
    PH_SCARGO,
    PH_SQTY,
    PH_S21,
    /* Rate */
    PH_RCAT = 30,
    PH_RVIEW
};

/* ------------------------------------------------------------- numbers --- */

static unsigned mk_u16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static uint32_t mk_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void mk_u32_store(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static uint32_t mk_gold(const uw2_mk_env *e)
{
    return mk_u32(e->slot + UW2_MK_OFS_GOLD);
}

static void mk_gold_store(const uw2_mk_env *e, uint32_t g)
{
    mk_u32_store(e->slot + UW2_MK_OFS_GOLD, g);
}

static unsigned mk_min(unsigned a, unsigned b)
{
    return (a < b) ? a : b;
}

/* ------------------------------------------------------------- environment */

static int mk_env_ok(const uw2_mk_env *e)
{
    if (e == NULL || e->slot == NULL || e->image == NULL ||
        e->data1_015 == NULL) {
        return 0;
    }
    if (e->port >= 100u || e->hero >= 120u) {
        return 0;
    }
    if (e->data1_015_size < (size_t)UW2_MK_DEFS_OFS +
                                 (size_t)UW2_MK_MARKETS * UW2_MK_DEF_SIZE) {
        return 0;
    }
    return 1;
}

static const uint8_t *mk_meta(const uw2_mk_env *e)
{
    return e->slot + UW2_MK_OFS_META + (size_t)e->port * UW2_MK_META_SIZE;
}

static const uint8_t *mk_def(const uw2_mk_env *e)
{
    unsigned id;

    if (!mk_env_ok(e)) {
        return NULL;
    }
    id = (unsigned)mk_meta(e)[UW2_MK_META_MARKETID];
    if (id >= UW2_MK_MARKETS) {
        return NULL;
    }
    return e->data1_015 + UW2_MK_DEFS_OFS + (size_t)id * UW2_MK_DEF_SIZE;
}

static const char *mk_ds_str(const uw2_mk_env *e, unsigned ds)
{
    if (e == NULL || e->image == NULL ||
        (size_t)UW2_DS_OFFSET + (size_t)ds + 1u > e->image_size) {
        return NULL;
    }
    return (const char *)(e->image + UW2_DS_OFFSET + ds);
}

/* String from the pointer-word table (goods/categories). */
static const char *mk_table_name(const uw2_mk_env *e, unsigned table,
                                 unsigned index)
{
    unsigned ptr;
    const uint8_t *p;

    if (e == NULL || e->image == NULL || index >= 64u) {
        return NULL;
    }
    p = e->image + UW2_DS_OFFSET + table + 2u * index;
    if ((size_t)UW2_DS_OFFSET + (size_t)table + 2u * index + 2u >
        e->image_size) {
        return NULL;
    }
    ptr = mk_u16(p);
    return mk_ds_str(e, ptr);
}

const char *uw2_mk_goods_name(const uint8_t *image, size_t image_size,
                              unsigned id)
{
    uw2_mk_env e;

    memset(&e, 0, sizeof e);
    e.image = image;
    e.image_size = image_size;
    return mk_table_name(&e, UW2_MK_DS_GOODS, id);
}

const char *uw2_mk_category_name(const uint8_t *image, size_t image_size,
                                 unsigned category)
{
    uw2_mk_env e;

    memset(&e, 0, sizeof e);
    e.image = image;
    e.image_size = image_size;
    return mk_table_name(&e, UW2_MK_DS_CATEGORY, category);
}

unsigned uw2_mk_category(unsigned goods_id)
{
    static const unsigned limits[UW2_MK_CATEGORIES] = {
        6u, 10u, 17u, 21u, 26u, 31u, 33u, 36u, 40u, 46u
    };
    unsigned i;

    for (i = 0u; i < UW2_MK_CATEGORIES; i++) {
        if (goods_id < limits[i]) {
            return i;
        }
    }
    return UW2_MK_CATEGORIES - 1u;
}

/* Tax Free Permit (P)..(H) in the 20 inventory slots; nation 6 — skipped. */
static int mk_tax_free(const uw2_mk_env *e)
{
    unsigned nat = e->port_nation & 7u;
    unsigned want;
    unsigned i;

    if (nat >= 6u) {
        return 0;
    }
    want = 0x23u + nat;
    for (i = 0u; i < UW2_MK_ITEMS; i++) {
        if ((unsigned)e->slot[UW2_MK_OFS_ITEMS + i] == want) {
            return 1;
        }
    }
    return 0;
}

unsigned uw2_mk_buy_price(const uw2_mk_env *e, unsigned def_slot)
{
    const uint8_t *meta;
    const uint8_t *def;
    unsigned id;
    unsigned base;
    unsigned cat;
    unsigned rate;
    uint32_t ordinary;

    if (!mk_env_ok(e)) {
        return 0u;
    }
    meta = mk_meta(e);
    def = mk_def(e);
    if (def == NULL) {
        return 0u;
    }
    if (def_slot < UW2_MK_LISTED &&
        def[UW2_MK_DEF_GOODS + def_slot] != 0xFFu) {
        id = (unsigned)def[UW2_MK_DEF_GOODS + def_slot];
        base = mk_u16(def + UW2_MK_DEF_BUY + 2u * def_slot);
    } else {
        id = (unsigned)meta[UW2_MK_META_SPECID];
        base = mk_u16(meta + UW2_MK_META_SPECBASE);
    }
    cat = uw2_mk_category(id);
    rate = (unsigned)meta[UW2_MK_META_RATES + cat];
    ordinary = ((uint32_t)(rate + 50u) * (uint32_t)base) / 100u;
    return (ordinary * (mk_tax_free(e) ? 10u : 12u)) / 10u;
}

unsigned uw2_mk_sell_price(const uw2_mk_env *e, unsigned goods_id)
{
    const uint8_t *meta;
    const uint8_t *def;
    unsigned cat;
    unsigned rate;
    unsigned base;
    uint32_t ordinary;

    if (!mk_env_ok(e) || goods_id >= UW2_MK_GOODS) {
        return 0u;
    }
    meta = mk_meta(e);
    def = mk_def(e);
    if (def == NULL) {
        return 0u;
    }
    cat = uw2_mk_category(goods_id);
    rate = (unsigned)meta[UW2_MK_META_RATES + cat];
    if ((unsigned)meta[UW2_MK_META_SPECID] == goods_id) {
        base = mk_u16(meta + UW2_MK_META_SPECBASE);
    } else {
        base = mk_u16(def + UW2_MK_DEF_BASE + 2u * goods_id);
    }
    ordinary = ((uint32_t)(rate + 50u) * (uint32_t)base) / 100u;
    if ((unsigned)meta[UW2_MK_META_SPECID] == goods_id) {
        ordinary /= 2u;
    }
    return (unsigned)ordinary;
}

/* ------------------------------------------------------------- texts -- */

typedef struct {
    const char *s;
    long v;
} mk_arg;

static const char *mk_skip_speaker(const char *s)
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

/* Substitution of %s, %d, %u, %ld, %lu, %%. Color ESC codes are preserved. */
static void mk_fmt(const char *tpl, const mk_arg *args, unsigned nargs,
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
    p = mk_skip_speaker(tpl);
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
            long v = (a < nargs) ? args[a].v : 0;
            int is_long = (p[1] == 'l');
            int is_u = (p[1] == 'u') || (is_long && p[2] == 'u');

            a++;
            if (is_u) {
                (void)snprintf(nb, sizeof nb, "%lu", (unsigned long)v);
            } else {
                (void)snprintf(nb, sizeof nb, "%ld", v);
            }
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

static const char *mk_template(const uw2_mk_env *e, unsigned num)
{
    if (e == NULL) {
        return NULL;
    }
    if (num >= 1000u) {
        return (e->msg2 != NULL) ? uw2_text_at(e->msg2, num - 1000u, 0) : NULL;
    }
    return (e->msg != NULL) ? uw2_text_at(e->msg, num, 0) : NULL;
}

static void mk_arg_s(mk_arg *a, const char *s)
{
    a->s = s;
    a->v = 0;
}

static void mk_arg_n(mk_arg *a, long v)
{
    a->s = NULL;
    a->v = v;
}

/* Show message num with step kind. */
static void mk_show(uw2_mk_state *mk, const uw2_mk_env *e, unsigned num,
                    int kind, const mk_arg *args, unsigned nargs)
{
    mk->msg = num;
    mk->kind = kind;
    mk_fmt(mk_template(e, num), args, nargs, mk->text, sizeof mk->text);
}

static void mk_finish(uw2_mk_state *mk)
{
    mk->active = 0;
    mk->kind = UW2_MK_KIND_NONE;
    mk->phase = PH_NONE;
}

/* ------------------------------------------------------------- ships -- */

static const uint8_t *mk_instance(const uw2_mk_env *e, unsigned inst)
{
    size_t off;

    if (inst >= 0xFFu) {
        return NULL;
    }
    off = (size_t)UW2_MK_OFS_SHIPINST +
          (size_t)inst * UW2_MK_SHIPINST_SIZE;
    if (off + UW2_MK_SHIPINST_SIZE > 0x7CC8u) {
        return NULL;
    }
    return e->slot + off;
}

static void mk_inst_name(const uint8_t *inst, char *out, size_t cap)
{
    size_t n = 0u;

    if (out == NULL || cap == 0u) {
        return;
    }
    while (inst != NULL && n + 1u < cap && n < 9u && inst[n] != 0u) {
        out[n] = (char)inst[n];
        n++;
    }
    out[n] = '\0';
}

static const uint8_t *mk_prov(const uw2_mk_env *e, unsigned ship)
{
    return e->slot + UW2_MK_OFS_PROV + (size_t)ship * UW2_MK_PROV_SIZE;
}

/* Collect the hero's active fleet (like the oracle's harborShips). */
static unsigned mk_gather_ships(const uw2_mk_env *e, uw2_mk_ship *out,
                                unsigned max)
{
    unsigned fleet_id;
    const uint8_t *fl;
    unsigned n = 0u;
    unsigned i;

    if (!mk_env_ok(e)) {
        return 0u;
    }
    fleet_id = (unsigned)e->slot[UW2_MK_OFS_SAILOR +
                                 (size_t)e->hero * UW2_MK_SAILOR_SIZE + 0x24u];
    if (fleet_id >= 70u) {
        return 0u;
    }
    fl = e->slot + UW2_MK_OFS_FLEETS + (size_t)fleet_id * UW2_MK_FLEET_SIZE;
    for (i = 0u; i < UW2_MK_FLEET_SLOTS && n < max; i++) {
        const uint8_t *ss = fl + UW2_MK_FLEET_SHIPS + (size_t)i * UW2_MK_SHIP_SLOT;
        const uint8_t *inst;
        const uint8_t *prov;
        unsigned used;
        unsigned cap;
        int empty = 0;
        unsigned k;

        if (ss[0] == 0xFFu || (ss[UW2_MK_SHIP_STATUS] & UW2_MK_SHIP_ON_MASK) !=
                                  UW2_MK_SHIP_ON) {
            continue;
        }
        inst = mk_instance(e, (unsigned)ss[UW2_MK_SHIP_INST]);
        if (inst == NULL) {
            continue;
        }
        cap = mk_u16(inst + UW2_MK_SHIPINST_CAP);
        prov = mk_prov(e, i);
        used = mk_u16(prov) / 10u + mk_u16(prov + 2u) / 10u +
               mk_u16(prov + 4u) + mk_u16(prov + 6u);
        for (k = 0u; k < UW2_MK_PROV_CARGO_N; k++) {
            unsigned gid = (unsigned)prov[UW2_MK_PROV_GOODS + k];

            if (gid == 0xFFu) {
                empty = 1;
            } else {
                used += mk_u16(prov + UW2_MK_PROV_QTY + 2u * k);
            }
        }
        out[n].slot = i;
        out[n].capacity = cap;
        out[n].used = used;
        out[n].free_space = (cap > used) ? (cap - used) : 0u;
        out[n].has_empty = empty;
        n++;
    }
    return n;
}

/* ------------------------------------------------------------- Buy list */

/* Specialty state: 0 — none/unavailable (3), 1 — on sale (5),
 * 2 — sold out (4). */
static int mk_spec_state(const uw2_mk_env *e)
{
    const uint8_t *meta;
    unsigned id;
    unsigned cat;

    if (!mk_env_ok(e)) {
        return 0;
    }
    meta = mk_meta(e);
    id = (unsigned)meta[UW2_MK_META_SPECID];
    if (id >= UW2_MK_GOODS) {
        return 0;
    }
    if ((unsigned)meta[UW2_MK_META_SPECMIN] * 10u >
        (unsigned)mk_u16(meta + UW2_MK_META_ECON)) {
        return 0;
    }
    cat = uw2_mk_category(id);
    return ((unsigned)meta[UW2_MK_META_RATES + cat] < 90u) ? 1 : 2;
}

static void mk_good_fill(const uw2_mk_env *e, uw2_mk_good *g, unsigned id,
                         unsigned slot, int spec)
{
    const uint8_t *def = mk_def(e);
    const uint8_t *meta = mk_meta(e);
    unsigned cat = uw2_mk_category(id);

    g->id = id;
    g->slot = slot;
    g->category = cat;
    g->rate = (unsigned)meta[UW2_MK_META_RATES + cat];
    g->specialty = spec;
    g->price = uw2_mk_buy_price(e, slot);
    if (spec) {
        g->requirement = (unsigned)meta[UW2_MK_META_SPECMIN] * 10u;
    } else if (def != NULL) {
        g->requirement =
            (unsigned)def[UW2_MK_DEF_MIN + slot] * 10u;
    } else {
        g->requirement = 0u;
    }
}

/* Collect the Buy list (0x24D36): slots 0..8 up to the first 0xFF, those with
 * sufficient Economy, then the specialty at the index where the scan stopped
 * (and without a duplicate check). */
static void mk_build_goods(uw2_mk_state *mk, const uw2_mk_env *e)
{
    const uint8_t *def = mk_def(e);
    const uint8_t *meta = mk_meta(e);
    unsigned econ;
    unsigned i;
    int spec;

    mk->goods_n = 0u;
    if (def == NULL) {
        return;
    }
    econ = (unsigned)mk_u16(meta + UW2_MK_META_ECON);
    for (i = 0u; i < UW2_MK_LISTED; i++) {
        unsigned id = (unsigned)def[UW2_MK_DEF_GOODS + i];

        if (id == 0xFFu) {
            break;
        }
        if ((unsigned)def[UW2_MK_DEF_MIN + i] * 10u > econ) {
            continue;
        }
        if (mk->goods_n < UW2_MK_MAX_GOODS) {
            mk_good_fill(e, &mk->goods[mk->goods_n], id, i, 0);
            mk->goods_n++;
        }
    }
    spec = mk_spec_state(e);
    if (spec == 1) {
        unsigned id = (unsigned)meta[UW2_MK_META_SPECID];

        if (id < UW2_MK_GOODS && mk->goods_n < UW2_MK_MAX_GOODS) {
            mk_good_fill(e, &mk->goods[mk->goods_n], id, i, 1);
            mk->goods_n++;
        }
    }
}

/* Specialty string (3/4/5) + text. Returns the message number. */
static unsigned mk_specialty_line(uw2_mk_state *mk, const uw2_mk_env *e)
{
    const uint8_t *meta = mk_meta(e);
    unsigned id = (unsigned)meta[UW2_MK_META_SPECID];
    const char *name = uw2_mk_goods_name(e->image, e->image_size, id);
    int spec = mk_spec_state(e);
    mk_arg a[2];

    if (name == NULL) {
        name = "";
    }
    if (spec == 0) {
        mk->msg = UW2_MK_MSG_ASK;
        mk->text[0] = '\0';
        mk_fmt(mk_template(e, UW2_MK_MSG_ASK), NULL, 0u, mk->text,
               sizeof mk->text);
        return UW2_MK_MSG_ASK;
    }
    if (spec == 1) {
        /* 40 Glass Beads, 44 Arms -> "are" (bytes DS:0xB478). */
        const char *verb = "is";
        unsigned k;

        for (k = 0u; k < 2u; k++) {
            if (e->image != NULL &&
                (size_t)UW2_DS_OFFSET + UW2_MK_NATION_PLURAL + k <
                    e->image_size &&
                (unsigned)e->image[UW2_DS_OFFSET + UW2_MK_NATION_PLURAL + k] ==
                    id) {
                verb = mk_ds_str(e, UW2_MK_DS_PLURAL_ARE);
                break;
            }
        }
        if (verb == NULL) {
            verb = "is";
        }
        mk_arg_s(&a[0], name);
        mk_arg_s(&a[1], verb);
        mk_show(mk, e, UW2_MK_MSG_SPECIAL, mk->kind, a, 2u);
        return UW2_MK_MSG_SPECIAL;
    }
    mk_arg_s(&a[0], name);
    mk_show(mk, e, UW2_MK_MSG_SOLD_OUT, mk->kind, a, 1u);
    return UW2_MK_MSG_SOLD_OUT;
}

static void mk_open_list(uw2_mk_state *mk, unsigned type)
{
    mk->kind = UW2_MK_KIND_LIST;
    mk->list_type = type;
    mk->list_cursor = 0u;
    mk->list_scroll = 0u;
    mk->input_max = 0u;
}

/* Show the Buy goods list (row 3/4/5 in the window). */
static unsigned mk_buy_show_list(uw2_mk_state *mk, const uw2_mk_env *e)
{
    unsigned i;

    mk_build_goods(mk, e);
    mk_open_list(mk, 1u); /* "Goods" */
    mk->list_count = mk->goods_n;
    for (i = 0u; i < mk->goods_n; i++) {
        const char *nm = uw2_mk_goods_name(e->image, e->image_size,
                                           mk->goods[i].id);

        (void)snprintf(mk->list_labels[i], sizeof mk->list_labels[i],
                       "%-14s %5u", (nm != NULL) ? nm : "?",
                       mk->goods[i].price);
        mk->list_ids[i] = i;
    }
    mk->phase = PH_GOODS;
    (void)mk_specialty_line(mk, e);
    if (mk->goods_n == 0u) {
        /* Nothing to choose from: show the seller's line and wait for a key. */
        mk->kind = UW2_MK_KIND_MSG;
        mk->phase = PH_BEMPTY;
    }
    return UW2_MK_OUT_STILL;
}

/* Pre-check 0x2480F: 0 — silent end, 1 — message 26/27/28 (wait for a key, then end),
 * 2 — continue. */
static int mk_buy_precheck(uw2_mk_state *mk, const uw2_mk_env *e)
{
    unsigned i;
    unsigned mask = 0u;
    uint32_t gold;

    mk->ship_n = mk_gather_ships(e, mk->ships, UW2_MK_MAX_SHIPS);
    if (mk->ship_n == 0u) {
        return 0;
    }
    for (i = 0u; i < mk->ship_n; i++) {
        if (mk->ships[i].free_space > 0u) {
            mask |= 1u;
        }
        if (mk->ships[i].has_empty) {
            mask |= 2u;
        }
    }
    if (mask != 3u) {
        mk_show(mk, e, (mask == 1u) ? UW2_MK_MSG_NO_KINDS
                                    : UW2_MK_MSG_NO_SPACE,
                UW2_MK_KIND_MSG, NULL, 0u);
        mk->phase = PH_BEND;
        return 1;
    }
    gold = mk_gold(e);
    if (gold == 0u) {
        mk_show(mk, e, UW2_MK_MSG_NO_GOLD2, UW2_MK_KIND_MSG, NULL, 0u);
        mk->phase = PH_BEND;
        return 1;
    }
    return 2;
}

static unsigned mk_buy_round(uw2_mk_state *mk, const uw2_mk_env *e)
{
    int rc = mk_buy_precheck(mk, e);

    if (rc == 0) {
        mk_finish(mk);
        return UW2_MK_OUT_DONE;
    }
    if (rc == 1) {
        return UW2_MK_OUT_STILL;
    }
    return mk_buy_show_list(mk, e);
}

/* ------------------------------------------------------------- Buy: steps */

static void mk_buy_shop_list(uw2_mk_state *mk, const uw2_mk_env *e)
{
    unsigned i;
    char nm[16];

    mk->ship_n = mk_gather_ships(e, mk->ships, UW2_MK_MAX_SHIPS);
    mk_open_list(mk, 4u); /* "Remaining Space" */
    mk->list_count = mk->ship_n;
    mk->msg = 0u;
    mk->text[0] = '\0';
    for (i = 0u; i < mk->ship_n; i++) {
        const uint8_t *inst;
        unsigned fleet_id = (unsigned)e->slot[UW2_MK_OFS_SAILOR +
                                              (size_t)e->hero *
                                                  UW2_MK_SAILOR_SIZE + 0x24u];
        const uint8_t *fl = e->slot + UW2_MK_OFS_FLEETS +
                            (size_t)fleet_id * UW2_MK_FLEET_SIZE;
        const uint8_t *ss = fl + UW2_MK_FLEET_SHIPS +
                            (size_t)mk->ships[i].slot * UW2_MK_SHIP_SLOT;

        inst = mk_instance(e, (unsigned)ss[UW2_MK_SHIP_INST]);
        mk_inst_name(inst, nm, sizeof nm);
        (void)snprintf(mk->list_labels[i], sizeof mk->list_labels[i],
                       "%-17s %5u", nm, mk->ships[i].free_space);
        mk->list_ids[i] = i;
    }
    mk->phase = PH_BSHIP;
}

/* Start haggling: N — the hero's rank when the port's and hero's nations match. */
static void mk_negotiate_start(uw2_mk_state *mk, const uw2_mk_env *e)
{
    unsigned rank = 0u;
    unsigned p = mk->ask_price;
    unsigned f;
    unsigned t;
    unsigned c;
    mk_arg a;

    if ((e->port_nation & 7u) ==
        ((unsigned)e->slot[UW2_MK_OFS_SAILOR +
                          (size_t)e->hero * UW2_MK_SAILOR_SIZE +
                          UW2_MK_SAILOR_NATION] &
         0x0Fu)) {
        rank = (unsigned)e->slot[UW2_MK_OFS_FAME +
                                (size_t)e->hero * UW2_MK_FAME_SIZE +
                                UW2_MK_FAME_RANK];
    }
    if (rank > 19u) {
        rank = 19u;
    }
    f = (p * (19u - rank)) / 20u;
    t = p - ((p - f) / 2u);
    c = p - ((t - f) / 2u);
    mk->neg_F = f;
    mk->neg_T = t;
    mk->neg_C = c;
    mk->neg_sailor = e->hero;
    mk->neg_book = 0;
    mk_arg_n(&a, (long)p);
    mk_show(mk, e, UW2_MK_MSG_OFFER, UW2_MK_KIND_NUM, &a, 1u);
    mk->input_max = p;
    mk->phase = PH_BOFFER;
}

/* Haggling: after 12 — skill check (0x24C54). 1 — the seller concedes. */
static int mk_negotiate_yield(uw2_mk_state *mk, const uw2_mk_env *e)
{
    const uint8_t *sa;
    unsigned roster_i;

    if (mk->neg_sailor >= 120u) {
        return 0;
    }
    sa = e->slot + UW2_MK_OFS_SAILOR +
         (size_t)mk->neg_sailor * UW2_MK_SAILOR_SIZE;
    if ((sa[UW2_MK_SAILOR_SKILL] & UW2_MK_SKILL_NEG) != 0u) {
        return 1;
    }
    /* No Negotiation: look for an accountant in the roster `slot+0x1D85`
     * (0x5A42(4)); he becomes the negotiator until the end. */
    for (roster_i = 0u; roster_i < UW2_MK_ROSTER_N; roster_i++) {
        unsigned id = (unsigned)e->slot[UW2_MK_OFS_ROSTER + roster_i];

        if (id == UW2_MK_ROSTER_END) {
            continue; /* 0x5A42 skips 0xFF and looks further */
        }
        if (id >= 120u) {
            continue;
        }
        if ((unsigned)e->slot[UW2_MK_OFS_SAILOR +
                             (size_t)id * UW2_MK_SAILOR_SIZE +
                             UW2_MK_SAILOR_DUTY] == UW2_MK_DUTY_BOOK) {
            mk->neg_sailor = id;
            mk->neg_book = 1;
            if ((e->slot[UW2_MK_OFS_SAILOR +
                         (size_t)id * UW2_MK_SAILOR_SIZE +
                         UW2_MK_SAILOR_SKILL] &
                 UW2_MK_SKILL_ACC) != 0u) {
                return 1;
            }
            break;
        }
    }
    return 0;
}

/* Update rates after a deal: selected toward the category, market toward all.
 * increase != 0 — purchase (V mod 65536), otherwise sale (selected — 32 bits,
 * market — V mod 65536). [D] buildings.md, rate formula. */
static void mk_rates_apply(uw2_mk_state *mk, const uw2_mk_env *e,
                           unsigned category, uint32_t value, int increase)
{
    uint8_t *meta = e->slot + UW2_MK_OFS_META +
                    (size_t)e->port * UW2_MK_META_SIZE;
    unsigned econ = (unsigned)mk_u16(meta + UW2_MK_META_ECON);
    uint32_t vmod = value & 0xFFFFu;
    unsigned sel;
    unsigned all;
    unsigned i;

    (void)mk;
    if (increase) {
        sel = mk_min(10u, (unsigned)(vmod / (econ + 500u)));
        all = mk_min(3u, (unsigned)(vmod / 1000u));
    } else {
        sel = mk_min(10u, (unsigned)(value / (econ + 500u)));
        all = mk_min(3u, (unsigned)(vmod / 1000u));
    }
    if (increase) {
        unsigned r = (unsigned)meta[UW2_MK_META_RATES + category] + sel;

        meta[UW2_MK_META_RATES + category] =
            (uint8_t)((r > 100u) ? 100u : r);
        for (i = 0u; i < UW2_MK_CATEGORIES; i++) {
            r = (unsigned)meta[UW2_MK_META_RATES + i] + all;
            meta[UW2_MK_META_RATES + i] =
                (uint8_t)((r > 100u) ? 100u : r);
        }
    } else {
        unsigned r = (unsigned)meta[UW2_MK_META_RATES + category];
        unsigned d = mk_min(r, sel);

        meta[UW2_MK_META_RATES + category] = (uint8_t)(r - d);
        for (i = 0u; i < UW2_MK_CATEGORIES; i++) {
            r = (unsigned)meta[UW2_MK_META_RATES + i];
            d = mk_min(r, all);
            meta[UW2_MK_META_RATES + i] = (uint8_t)(r - d);
        }
    }
}

/* Finish the purchase: gold, cargo, rates. Returns 1 when recorded. */
static int mk_buy_commit(uw2_mk_state *mk, const uw2_mk_env *e,
                         uint32_t qty, unsigned price)
{
    const uw2_mk_good *g = &mk->goods[mk->sel_good];
    const uw2_mk_ship *s = &mk->ships[mk->sel_ship];
    const uint8_t *prov = mk_prov(e, s->slot);
    unsigned k;
    unsigned slot = 0u;
    uint32_t total;
    int found = 0;

    for (k = 0u; k < UW2_MK_PROV_CARGO_N; k++) {
        unsigned id = (unsigned)prov[UW2_MK_PROV_GOODS + k];

        if (id == 0xFFu || id == g->id) {
            slot = k;
            found = 1;
            break;
        }
    }
    if (!found) {
        return 0; /* 0x2A056..: neither an empty slot nor the same goods — no purchase */
    }
    total = (uint32_t)qty * (uint32_t)price;
    if (total > mk_gold(e)) {
        return 0;
    }
    mk_gold_store(e, mk_gold(e) - total);
    {
        uint8_t *p = e->slot + UW2_MK_OFS_PROV +
                     (size_t)s->slot * UW2_MK_PROV_SIZE;

        p[UW2_MK_PROV_GOODS + slot] = (uint8_t)g->id;
        {
            unsigned old = mk_u16(p + UW2_MK_PROV_QTY + 2u * slot);
            unsigned nv = old + (unsigned)qty;

            p[UW2_MK_PROV_QTY + 2u * slot] = (uint8_t)(nv & 0xFFu);
            p[UW2_MK_PROV_QTY + 2u * slot + 1u] = (uint8_t)((nv >> 8) & 0xFFu);
        }
    }
    mk_rates_apply(mk, e, g->category, total, 1);
    return 1;
}

static unsigned mk_buy_qty_done(uw2_mk_state *mk, const uw2_mk_env *e,
                                uint32_t qty)
{
    if (qty == 0u) {
        return mk_buy_show_list(mk, e);
    }
    (void)mk_buy_commit(mk, e, qty, mk->price);
    /* after a deal — pre-check 0x2480F again */
    {
        int rc = mk_buy_precheck(mk, e);

        if (rc == 0) {
            mk_finish(mk);
            return UW2_MK_OUT_DONE;
        }
        if (rc == 1) {
            return UW2_MK_OUT_STILL;
        }
        return mk_buy_show_list(mk, e);
    }
}

/* ------------------------------------------------------------- Sell ---- */

static int mk_ship_has_goods(const uw2_mk_env *e, unsigned ship_slot)
{
    const uint8_t *prov = mk_prov(e, ship_slot);
    unsigned k;

    for (k = 0u; k < UW2_MK_PROV_CARGO_N; k++) {
        unsigned id = (unsigned)prov[UW2_MK_PROV_GOODS + k];

        if (id < UW2_MK_GOODS) {
            return 1;
        }
    }
    return 0;
}

static unsigned mk_gather_sell_ships(const uw2_mk_env *e, uw2_mk_ship *out,
                                     unsigned max)
{
    uw2_mk_ship all[UW2_MK_MAX_SHIPS];
    unsigned n = mk_gather_ships(e, all, UW2_MK_MAX_SHIPS);
    unsigned m = 0u;
    unsigned i;

    for (i = 0u; i < n && m < max; i++) {
        if (mk_ship_has_goods(e, all[i].slot)) {
            out[m++] = all[i];
        }
    }
    return m;
}

static void mk_ship_label(const uw2_mk_env *e, unsigned ship_slot, char *out,
                          size_t cap)
{
    unsigned fleet_id = (unsigned)e->slot[UW2_MK_OFS_SAILOR +
                                          (size_t)e->hero *
                                              UW2_MK_SAILOR_SIZE + 0x24u];
    const uint8_t *fl = e->slot + UW2_MK_OFS_FLEETS +
                        (size_t)fleet_id * UW2_MK_FLEET_SIZE;
    const uint8_t *ss = fl + UW2_MK_FLEET_SHIPS +
                        (size_t)ship_slot * UW2_MK_SHIP_SLOT;
    const uint8_t *inst = mk_instance(e, (unsigned)ss[UW2_MK_SHIP_INST]);
    char nm[16];

    mk_inst_name(inst, nm, sizeof nm);
    (void)snprintf(out, cap, "%s", nm);
}

static void mk_sell_open_ships(uw2_mk_state *mk, const uw2_mk_env *e)
{
    unsigned i;

    mk->ship_n = mk_gather_sell_ships(e, mk->ships, UW2_MK_MAX_SHIPS);
    mk_open_list(mk, 2u); /* "Ship" */
    mk->list_count = mk->ship_n;
    mk->msg = 0u;
    mk->text[0] = '\0';
    for (i = 0u; i < mk->ship_n; i++) {
        mk_ship_label(e, mk->ships[i].slot, mk->list_labels[i],
                      sizeof mk->list_labels[i]);
        mk->list_ids[i] = i;
    }
    mk->phase = PH_SSHIP;
}

/* Cargo table of the selected ship (`0x2A7EC`): rows 408. */
static void mk_sell_open_cargo(uw2_mk_state *mk, const uw2_mk_env *e)
{
    const uw2_mk_ship *s = &mk->ships[mk->sell_ship];
    const uint8_t *prov = mk_prov(e, s->slot);
    unsigned i;

    mk->cargo_n = 0u;
    for (i = 0u; i < UW2_MK_PROV_CARGO_N; i++) {
        unsigned id = (unsigned)prov[UW2_MK_PROV_GOODS + i];
        const char *nm;

        if (id >= UW2_MK_GOODS) {
            continue;
        }
        nm = uw2_mk_goods_name(e->image, e->image_size, id);
        mk->cargo_slot[mk->cargo_n] = i;
        mk->cargo_qty[mk->cargo_n] = mk_u16(prov + UW2_MK_PROV_QTY + 2u * i);
        mk->cargo_price[mk->cargo_n] = uw2_mk_sell_price(e, id);
        (void)snprintf(mk->list_labels[mk->cargo_n],
                       sizeof mk->list_labels[mk->cargo_n],
                       "%.9s %4u %5u", (nm != NULL) ? nm : "?",
                       mk->cargo_qty[mk->cargo_n],
                       mk->cargo_price[mk->cargo_n]);
        mk->list_ids[mk->cargo_n] = mk->cargo_n;
        mk->cargo_n++;
    }
    mk_open_list(mk, 1u); /* "Goods" */
    mk->list_count = mk->cargo_n;
    mk->phase = PH_SCARGO;
    mk_show(mk, e, UW2_MK_MSG_SELL_HEAD, UW2_MK_KIND_LIST, NULL, 0u);
    mk->list_type = 1u;
    mk->list_count = mk->cargo_n;
    mk->list_cursor = 0u;
    mk->list_scroll = 0u;
}

/* Sell qty lots of the selected cargo; returns 1 — done. */
static void mk_sell_commit(uw2_mk_state *mk, const uw2_mk_env *e,
                           uint32_t qty)
{
    const uw2_mk_ship *s = &mk->ships[mk->sell_ship];
    uint8_t *prov = e->slot + UW2_MK_OFS_PROV +
                    (size_t)s->slot * UW2_MK_PROV_SIZE;
    unsigned ci = mk->sel_cargo;
    unsigned cslot = mk->cargo_slot[ci];
    unsigned id = (unsigned)prov[UW2_MK_PROV_GOODS + cslot];
    uint32_t proceeds = qty * (uint32_t)mk->cargo_price[ci];
    unsigned oldq = mk_u16(prov + UW2_MK_PROV_QTY + 2u * cslot);
    unsigned rem = oldq - (unsigned)qty;

    mk_gold_store(e, mk_gold(e) + proceeds);
    prov[UW2_MK_PROV_QTY + 2u * cslot] = (uint8_t)(rem & 0xFFu);
    prov[UW2_MK_PROV_QTY + 2u * cslot + 1u] = (uint8_t)((rem >> 8) & 0xFFu);
    if (rem == 0u) {
        prov[UW2_MK_PROV_GOODS + cslot] = 0xFFu;
    }
    mk_rates_apply(mk, e, uw2_mk_category(id), proceeds, 0);
}

/* ------------------------------------------------------------- Rate ---- */

static unsigned mk_rate_total(unsigned category)
{
    unsigned id;
    unsigned n = 0u;

    for (id = 0u; id < UW2_MK_GOODS; id++) {
        if (uw2_mk_category(id) == category) {
            n++;
        }
    }
    return n;
}

/* Rows of the Market Rate table on page 0/1. */
static void mk_rate_build(uw2_mk_state *mk, const uw2_mk_env *e,
                          unsigned category, unsigned page)
{
    const uint8_t *def = mk_def(e);
    const uint8_t *meta = mk_meta(e);
    const char *tpl = mk_template(e, UW2_MK_MSG_RATE_HEAD);
    unsigned total = mk_rate_total(category);
    unsigned skip = (page != 0u) ? 5u : 0u;
    unsigned maxrows = (page != 0u) ? (total - 5u) : ((total >= 6u) ? 5u : total);
    unsigned rows = 0u;
    unsigned id;

    mk_fmt(tpl, NULL, 0u, mk->view_header, sizeof mk->view_header);
    mk->view_rows_n = 0u;
    for (id = 0u; id < UW2_MK_GOODS && rows < maxrows && rows < UW2_MK_MAX_ROWS;
         id++) {
        const char *nm;
        char ask[16];
        unsigned k;
        int found = 0;

        if (uw2_mk_category(id) != category) {
            continue;
        }
        if (skip > 0u) {
            skip--;
            continue;
        }
        nm = uw2_mk_goods_name(e->image, e->image_size, id);
        if (nm == NULL) {
            nm = "?";
        }
        /* «Sells at» — the first definition slot with this goods, without an Economy check
         * (0x2ACD7); otherwise the specialty; otherwise "---- ". */
        for (k = 0u; k < UW2_MK_LISTED; k++) {
            if (def != NULL && def[UW2_MK_DEF_GOODS + k] == id) {
                (void)snprintf(ask, sizeof ask, "%5u",
                               uw2_mk_buy_price(e, k));
                found = 1;
                break;
            }
        }
        if (!found) {
            if ((unsigned)meta[UW2_MK_META_SPECID] == id) {
                (void)snprintf(ask, sizeof ask, "%5u", uw2_mk_buy_price(e, 9u));
            } else {
                (void)snprintf(ask, sizeof ask, "%s",
                               (page != 0u) ? " ----" : "---- ");
            }
        }
        (void)snprintf(mk->view_rows[rows], sizeof mk->view_rows[rows],
                       "%-14s%s %5u", nm, ask, uw2_mk_sell_price(e, id));
        rows++;
    }
    mk->view_rows_n = rows;
}

/* ------------------------------------------------------------- start -- */

void uw2_mk_reset(uw2_mk_state *mk)
{
    if (mk != NULL) {
        memset(mk, 0, sizeof *mk);
    }
}

unsigned uw2_mk_begin(uw2_mk_state *mk, const uw2_mk_env *env,
                      unsigned command)
{
    if (mk == NULL) {
        return UW2_MK_OUT_DONE;
    }
    uw2_mk_reset(mk);
    if (env == NULL || !mk_env_ok(env) || mk_def(env) == NULL) {
        return UW2_MK_OUT_DONE;
    }
    mk->active = 1;
    mk->command = command;

    if (command == UW2_MK_CMD_BUY) {
        return mk_buy_round(mk, env);
    }
    if (command == UW2_MK_CMD_SELL) {
        mk->ship_n = mk_gather_sell_ships(env, mk->ships, UW2_MK_MAX_SHIPS);
        if (mk->ship_n == 0u) {
            mk_show(mk, env, UW2_MK_MSG_NO_GOODS, UW2_MK_KIND_MSG, NULL, 0u);
            mk->phase = PH_S21;
            return UW2_MK_OUT_STILL;
        }
        mk_sell_open_ships(mk, env);
        return UW2_MK_OUT_STILL;
    }
    if (command == UW2_MK_CMD_RATE) {
        unsigned i;

        mk_open_list(mk, 8u); /* "Type of Goods" */
        mk->list_count = UW2_MK_CATEGORIES;
        mk->phase = PH_RCAT;
        for (i = 0u; i < UW2_MK_CATEGORIES; i++) {
            const char *nm = uw2_mk_category_name(env->image, env->image_size, i);

            (void)snprintf(mk->list_labels[i], sizeof mk->list_labels[i],
                           "%s", (nm != NULL) ? nm : "?");
            mk->list_ids[i] = i;
        }
        return UW2_MK_OUT_STILL;
    }
    mk_finish(mk);
    return UW2_MK_OUT_DONE;
}

/* ------------------------------------------------------------- advance - */

unsigned uw2_mk_advance(uw2_mk_state *mk, const uw2_mk_env *env)
{
    mk_arg a;

    if (mk == NULL || env == NULL || !mk->active) {
        return UW2_MK_OUT_DONE;
    }
    switch (mk->phase) {
    case PH_B22:
        return mk_buy_show_list(mk, env);
    case PH_BASSESS: {
        const uw2_mk_good *g = &mk->goods[mk->sel_good];
        const char *nm = uw2_mk_goods_name(env->image, env->image_size, g->id);

        mk_arg_s(&a, (nm != NULL) ? nm : "");
        mk->goods[mk->sel_good].price = g->price;
        {
            mk_arg args[2];

            args[0] = a;
            mk_arg_n(&args[1], (long)mk->ask_price);
            mk_show(mk, env, UW2_MK_MSG_PRICE_YN, UW2_MK_KIND_YN, args, 2u);
        }
        mk->phase = PH_BYN;
        return UW2_MK_OUT_STILL;
    }
    case PH_B11:
        mk_arg_n(&a, (long)mk->ask_price);
        mk_show(mk, env, UW2_MK_MSG_OFFER, UW2_MK_KIND_NUM, &a, 1u);
        mk->input_max = mk->ask_price;
        mk->phase = PH_BOFFER;
        return UW2_MK_OUT_STILL;
    case PH_B12:
        if (mk_negotiate_yield(mk, env)) {
            mk_arg_n(&a, (long)mk->neg_F);
            mk_show(mk, env, UW2_MK_MSG_NEG_SKILL, UW2_MK_KIND_MSG, &a, 1u);
            mk->phase = PH_B851;
        } else {
            mk_arg_n(&a, (long)mk->ask_price);
            mk_show(mk, env, UW2_MK_MSG_OFFER, UW2_MK_KIND_NUM, &a, 1u);
            mk->input_max = mk->ask_price;
            mk->phase = PH_BOFFER;
        }
        return UW2_MK_OUT_STILL;
    case PH_B851:
        mk_arg_n(&a, (long)mk->neg_F);
        mk_show(mk, env, UW2_MK_MSG_NEG_YIELD, UW2_MK_KIND_MSG, &a, 1u);
        mk->phase = PH_B852;
        return UW2_MK_OUT_STILL;
    case PH_B852:
        mk->price = mk->neg_F;
        mk_buy_shop_list(mk, env);
        return UW2_MK_OUT_STILL;
    case PH_B10:
        mk_buy_shop_list(mk, env);
        return UW2_MK_OUT_STILL;
    case PH_BEND:
    case PH_BEMPTY:
        mk_finish(mk);
        return UW2_MK_OUT_DONE;
    case PH_S21:
        mk->ship_n = mk_gather_sell_ships(env, mk->ships, UW2_MK_MAX_SHIPS);
        if (mk->ship_n == 0u) {
            mk_finish(mk);
            return UW2_MK_OUT_DONE;
        }
        mk_sell_open_ships(mk, env);
        return UW2_MK_OUT_STILL;
    case PH_RVIEW:
        mk_rate_build(mk, env, mk->rate_cat, 1u);
        mk_open_list(mk, 8u);
        mk->list_count = UW2_MK_CATEGORIES;
        mk->phase = PH_RCAT;
        mk->msg = UW2_MK_MSG_RATE_LINE;
        return UW2_MK_OUT_STILL;
    default:
        break;
    }
    /* MSG without continuation — end of the action. */
    mk_finish(mk);
    return UW2_MK_OUT_DONE;
}

/* ------------------------------------------------------------- input --- */

unsigned uw2_mk_input(uw2_mk_state *mk, const uw2_mk_env *env, uint32_t value)
{
    mk_arg a;

    if (mk == NULL || env == NULL || !mk->active ||
        mk->kind != UW2_MK_KIND_NUM) {
        return UW2_MK_OUT_DONE;
    }
    if (value > mk->input_max) {
        return UW2_MK_OUT_STILL; /* input retry (0x5742) */
    }
    switch (mk->phase) {
    case PH_BOFFER:
        if (value == 0u) {
            return mk_buy_show_list(mk, env);
        }
        if (value >= mk->neg_T) {
            mk->price = value;
            mk_show(mk, env, UW2_MK_MSG_ACCEPT, UW2_MK_KIND_MSG, NULL, 0u);
            mk->phase = PH_B10;
            return UW2_MK_OUT_STILL;
        }
        if (mk->neg_T - mk->neg_F <= 1u) {
            mk_show(mk, env, UW2_MK_MSG_LOW, UW2_MK_KIND_MSG, NULL, 0u);
            mk->phase = PH_B11;
            return UW2_MK_OUT_STILL;
        }
        mk_arg_n(&a, (long)mk->neg_C);
        mk_show(mk, env, UW2_MK_MSG_COUNTER, UW2_MK_KIND_MSG, &a, 1u);
        mk->phase = PH_B12;
        return UW2_MK_OUT_STILL;
    case PH_BQTY:
        return mk_buy_qty_done(mk, env, value);
    case PH_SQTY:
        if (value == 0u) {
            mk_sell_open_cargo(mk, env);
            return UW2_MK_OUT_STILL;
        }
        mk_sell_commit(mk, env, value);
        if (mk_ship_has_goods(env, mk->ships[mk->sell_ship].slot)) {
            mk_sell_open_cargo(mk, env);
            return UW2_MK_OUT_STILL;
        }
        mk_show(mk, env, UW2_MK_MSG_NO_GOODS, UW2_MK_KIND_MSG, NULL, 0u);
        mk->phase = PH_S21;
        return UW2_MK_OUT_STILL;
    default:
        break;
    }
    return UW2_MK_OUT_DONE;
}

/* ------------------------------------------------------------- answer -- */

unsigned uw2_mk_answer(uw2_mk_state *mk, const uw2_mk_env *env, int yes)
{
    if (mk == NULL || env == NULL || !mk->active ||
        mk->kind != UW2_MK_KIND_YN) {
        return UW2_MK_OUT_DONE;
    }
    if (mk->phase != PH_BYN) {
        return UW2_MK_OUT_DONE;
    }
    if (yes) {
        mk->price = mk->ask_price;
        mk_buy_shop_list(mk, env);
        return UW2_MK_OUT_STILL;
    }
    mk_negotiate_start(mk, env);
    return UW2_MK_OUT_STILL;
}

/* ------------------------------------------------------------- choice --- */

unsigned uw2_mk_list_select(uw2_mk_state *mk, const uw2_mk_env *env, int index)
{
    mk_arg a;

    if (mk == NULL || env == NULL || !mk->active ||
        mk->kind != UW2_MK_KIND_LIST) {
        return UW2_MK_OUT_DONE;
    }
    if (index < 0) {
        /* cancel */
        switch (mk->phase) {
        case PH_GOODS:
        case PH_SSHIP:
        case PH_RCAT:
            mk_finish(mk);
            return UW2_MK_OUT_DONE;
        case PH_BSHIP:
            return mk_buy_show_list(mk, env);
        case PH_SCARGO:
            mk_sell_open_ships(mk, env);
            return UW2_MK_OUT_STILL;
        default:
            mk_finish(mk);
            return UW2_MK_OUT_DONE;
        }
    }
    switch (mk->phase) {
    case PH_GOODS: {
        const uw2_mk_good *g;
        uint32_t gold;

        if ((unsigned)index >= mk->goods_n) {
            return UW2_MK_OUT_STILL;
        }
        mk->sel_good = (unsigned)index;
        g = &mk->goods[mk->sel_good];
        mk->ask_price = g->price;
        gold = mk_gold(env);
        if (gold < mk->ask_price / 2u) {
            mk_show(mk, env, UW2_MK_MSG_NO_GOLD, UW2_MK_KIND_MSG, NULL, 0u);
            mk->phase = PH_B22;
            return UW2_MK_OUT_STILL;
        }
        mk_show(mk, env,
                (g->rate <= 40u)
                    ? UW2_MK_MSG_BARGAIN
                    : ((g->rate > 60u) ? UW2_MK_MSG_EXPENSIVE
                                       : UW2_MK_MSG_OK_PRICE),
                UW2_MK_KIND_MSG, NULL, 0u);
        mk->phase = PH_BASSESS;
        return UW2_MK_OUT_STILL;
    }
    case PH_BSHIP: {
        const uw2_mk_ship *s;
        uint32_t gold;
        unsigned eff;
        uint32_t max;

        if ((unsigned)index >= mk->ship_n) {
            return UW2_MK_OUT_STILL;
        }
        s = &mk->ships[index];
        if (s->free_space == 0u || !s->has_empty) {
            /* 0x29F95: not valid — the list opens again, without a message */
            return UW2_MK_OUT_STILL;
        }
        mk->sel_ship = (unsigned)index;
        gold = mk_gold(env);
        eff = (mk->price > 0u) ? mk->price : 1u;
        max = gold / eff;
        if (max > s->free_space) {
            max = s->free_space;
        }
        {
            const uw2_mk_good *g = &mk->goods[mk->sel_good];
            const char *nm = uw2_mk_goods_name(env->image, env->image_size,
                                               g->id);

            mk_arg_s(&a, (nm != NULL) ? nm : "");
        }
        mk_show(mk, env, UW2_MK_MSG_QTY, UW2_MK_KIND_NUM, &a, 1u);
        mk->input_max = max;
        mk->phase = PH_BQTY;
        return UW2_MK_OUT_STILL;
    }
    case PH_SSHIP: {
        if ((unsigned)index >= mk->ship_n) {
            return UW2_MK_OUT_STILL;
        }
        mk->sell_ship = (unsigned)index;
        mk_sell_open_cargo(mk, env);
        return UW2_MK_OUT_STILL;
    }
    case PH_SCARGO: {
        const uw2_mk_ship *s;
        const uint8_t *prov;
        unsigned id;
        const char *nm;

        if ((unsigned)index >= mk->cargo_n) {
            return UW2_MK_OUT_STILL;
        }
        mk->sel_cargo = (unsigned)index;
        s = &mk->ships[mk->sell_ship];
        prov = mk_prov(env, s->slot);
        id = (unsigned)prov[UW2_MK_PROV_GOODS + mk->cargo_slot[mk->sel_cargo]];
        nm = uw2_mk_goods_name(env->image, env->image_size, id);
        /* 408 — printf string with widths ("%-14s   %5d    %5d"); our
         * mk_fmt does not parse widths, so we substitute them ourselves. */
        mk->msg = UW2_MK_MSG_SELL_ROW;
        mk->kind = UW2_MK_KIND_NUM;
        (void)snprintf(mk->text, sizeof mk->text, "%-14s   %5u    %5u",
                       (nm != NULL) ? nm : "?", mk->cargo_qty[mk->sel_cargo],
                       mk->cargo_price[mk->sel_cargo]);
        mk->input_max = mk->cargo_qty[mk->sel_cargo];
        mk->phase = PH_SQTY;
        return UW2_MK_OUT_STILL;
    }
    case PH_RCAT: {
        const char *nm;
        unsigned total;

        if ((unsigned)index >= UW2_MK_CATEGORIES) {
            return UW2_MK_OUT_STILL;
        }
        mk->rate_cat = (unsigned)index;
        mk->rate_page = 0u;
        total = mk_rate_total((unsigned)index);
        mk->view_valid = 1;
        mk_rate_build(mk, env, (unsigned)index, 0u);
        nm = uw2_mk_category_name(env->image, env->image_size, (unsigned)index);
        {
            const uint8_t *meta = mk_meta(env);
            mk_arg args[2];

            mk_arg_s(&args[0], (nm != NULL) ? nm : "");
            mk_arg_n(&args[1], (long)(meta[UW2_MK_META_RATES + (unsigned)index] +
                                      50u));
            mk_show(mk, env, UW2_MK_MSG_RATE_LINE, UW2_MK_KIND_VIEW, args, 2u);
        }
        if (total >= 6u) {
            mk->kind = UW2_MK_KIND_VIEW;
            mk->phase = PH_RVIEW;
        } else {
            mk_open_list(mk, 8u);
            mk->list_count = UW2_MK_CATEGORIES;
            mk->phase = PH_RCAT;
            mk->msg = UW2_MK_MSG_RATE_LINE;
        }
        return UW2_MK_OUT_STILL;
    }
    default:
        break;
    }
    return UW2_MK_OUT_DONE;
}

/* ------------------------------------------------------------- cancel -- */

unsigned uw2_mk_cancel(uw2_mk_state *mk, const uw2_mk_env *env)
{
    if (mk == NULL || env == NULL || !mk->active) {
        return UW2_MK_OUT_DONE;
    }
    switch (mk->kind) {
    case UW2_MK_KIND_NUM:
        if (mk->phase == PH_BOFFER) {
            return mk_buy_show_list(mk, env);
        }
        if (mk->phase == PH_BQTY) {
            return mk_buy_show_list(mk, env);
        }
        if (mk->phase == PH_SQTY) {
            mk_sell_open_cargo(mk, env);
            return UW2_MK_OUT_STILL;
        }
        break;
    case UW2_MK_KIND_YN:
        return uw2_mk_answer(mk, env, 0);
    case UW2_MK_KIND_LIST:
        return uw2_mk_list_select(mk, env, -1);
    case UW2_MK_KIND_MSG:
    case UW2_MK_KIND_VIEW:
        return uw2_mk_advance(mk, env);
    default:
        break;
    }
    mk_finish(mk);
    return UW2_MK_OUT_DONE;
}

/* uw2_shipyard.c - Shipyard: Repair (doc-first [D], session 25).
 * Source of rules/messages — buildings.md «Shipyard command dialogue» and
 * ordinary-dialogue.ts shipyardRepairCommand.
 */
#include "uw2_shipyard.h"

#include <stdio.h>
#include <string.h>

enum {
    PH_LIST = 1,
    PH_MSG204,
    PH_YN205,
    PH_MSG206,
    PH_MSG207,
    PH_MSG1047,
    PH_SELL_LIST,
    PH_SELL_CONFIRM,
    PH_SELL_FLAG209,
    PH_SELL_REPLACE,
    PH_SELL_CARGO,
    PH_SELL_CREW,
    PH_SELL_OFFER,
    PH_SELL_MSG208,
    PH_SELL_MSG214,
    PH_REM_MENU,
    PH_REM_MSG,
    PH_REM_SHIP_FIG,
    PH_REM_FIG_LIST,
    PH_REM_FIG_CONFIRM,
    PH_REM_SHIP_GUNS,
    PH_REM_GUN_LIST,
    PH_REM_GUN_QTY,
    PH_REM_GUN_CONFIRM,
    PH_REM_SHIP_LOAD,
    PH_REM_SHIP_RENAME,
    PH_REM_LOAD_COST,
    PH_REM_LOAD_BUNKS,
    PH_REM_LOAD_GUNS,
    PH_REM_LOAD_CONFIRM,
    PH_REM_RENAME
};

#define SY_REM_NEXT_SHIPS 0u
#define SY_REM_NEXT_FIG   1u
#define SY_REM_NEXT_GUN   2u
#define SY_REM_NEXT_BUNKS 3u

static uint32_t sy_gold(const uint8_t *slot)
{
    return (uint32_t)slot[UW2_SY_OFS_GOLD] |
           ((uint32_t)slot[UW2_SY_OFS_GOLD + 1u] << 8) |
           ((uint32_t)slot[UW2_SY_OFS_GOLD + 2u] << 16) |
           ((uint32_t)slot[UW2_SY_OFS_GOLD + 3u] << 24);
}

static void sy_gold_store(uint8_t *slot, uint32_t g)
{
    slot[UW2_SY_OFS_GOLD] = (uint8_t)(g & 0xFFu);
    slot[UW2_SY_OFS_GOLD + 1u] = (uint8_t)((g >> 8) & 0xFFu);
    slot[UW2_SY_OFS_GOLD + 2u] = (uint8_t)((g >> 16) & 0xFFu);
    slot[UW2_SY_OFS_GOLD + 3u] = (uint8_t)((g >> 24) & 0xFFu);
}

static const char *sy_skip_speaker(const char *s)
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

/* Minimal substitution: %u/%d/%lu/%ld/%% (Repair has no string arguments;
 * enough to extend for future commands). */
static void sy_fmt(const char *tpl, unsigned value, char *out, size_t cap)
{
    size_t o = 0u;
    const char *p;

    if (out == NULL || cap == 0u) {
        return;
    }
    out[0] = '\0';
    if (tpl == NULL) {
        return;
    }
    p = sy_skip_speaker(tpl);
    while (*p != '\0' && o + 1u < cap) {
        if (p[0] == '%' && p[1] == '%') {
            out[o++] = '%';
            p += 2;
            continue;
        }
        if (p[0] == '%' &&
            (p[1] == 'u' || p[1] == 'd' ||
             (p[1] == 'l' && (p[2] == 'u' || p[2] == 'd')))) {
            char nb[32];
            const int is_long = (p[1] == 'l');
            const int is_unsigned = (p[1] == 'u') || (is_long && p[2] == 'u');

            (void)snprintf(nb, sizeof nb, is_unsigned ? "%lu" : "%ld",
                           (unsigned long)value);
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

static const char *sy_template(const uw2_sy_env *e, unsigned num)
{
    if (e == NULL) {
        return NULL;
    }
    if (num >= 1000u) {
        return (e->msg2 != NULL) ? uw2_text_at(e->msg2, num - 1000u, 0) : NULL;
    }
    return (e->msg != NULL) ? uw2_text_at(e->msg, num, 0) : NULL;
}

static void sy_show(uw2_sy_state *sy, const uw2_sy_env *e, unsigned num,
                    int kind, int use_value, unsigned value)
{
    (void)use_value;
    sy->msg = num;
    sy->kind = kind;
    sy_fmt(sy_template(e, num), value, sy->text, sizeof sy->text);
}

typedef struct {
    const char *s;
    long v;
} sy_arg;

static void sy_arg_s(sy_arg *a, const char *s)
{
    a->s = s;
    a->v = 0;
}

static void sy_arg_n(sy_arg *a, long v)
{
    a->s = NULL;
    a->v = v;
}

/* Format with multiple arguments: %s, %d/%u, %ld/%lu, %%. */
static void sy_fmt_args(const char *tpl, const sy_arg *args, unsigned nargs,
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
    p = sy_skip_speaker(tpl);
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

static void sy_show_args(uw2_sy_state *sy, const uw2_sy_env *e, unsigned num,
                         int kind, const sy_arg *args, unsigned nargs)
{
    sy->msg = num;
    sy->kind = kind;
    sy_fmt_args(sy_template(e, num), args, nargs, sy->text, sizeof sy->text);
}

static const char *const sy_fig_names[10] = {
    "Sea Horse", "Commodore", "Unicorn", "Lion", "Giant Eagle",
    "Hero", "Neptune", "Dragon", "Angel", "Goddess"
};
static const char *const sy_gun_names[7] = {
    "Cannon", "Demicannon", "Canon Pedrero", "Culverin",
    "Demiculverin", "Saker", "Carronade"
};
static const unsigned sy_gun_prices[7] = { 360u, 80u, 40u, 250u, 40u, 5u,
                                           600u };

static void sy_finish(uw2_sy_state *sy)
{
    sy->active = 0;
    sy->kind = UW2_SY_KIND_NONE;
    sy->phase = 0u;
}

static const uint8_t *sy_fleet(const uw2_sy_env *e)
{
    unsigned fleet_id;

    if (e == NULL || e->slot == NULL || e->hero >= 120u) {
        return NULL;
    }
    fleet_id = (unsigned)e->slot[UW2_SY_OFS_SAILOR +
                                (size_t)e->hero * UW2_SY_SAILOR_SIZE +
                                UW2_SY_SAILOR_FLEET];
    if (fleet_id >= UW2_SY_FLEET_LAST) {
        return NULL;
    }
    return e->slot + UW2_SY_OFS_FLEETS +
           (size_t)fleet_id * UW2_SY_FLEET_SIZE;
}

/* Collect active ships and «N: name» labels; exclude — the slot to skip
 * (flagship replacement list). Return the count. */
static unsigned sy_gather_except(uw2_sy_state *sy, const uw2_sy_env *e,
                                 unsigned exclude)
{
    const uint8_t *fl = sy_fleet(e);
    unsigned n = 0u;
    unsigned i;

    memset(sy->list_labels, 0, sizeof sy->list_labels);
    sy->ship_n = 0u;
    if (fl == NULL || e == NULL || e->slot == NULL) {
        return 0u;
    }
    for (i = 0u; i < UW2_SY_MAX_SHIPS; i++) {
        const uint8_t *ss = fl + UW2_SY_FLEET_SHIPS +
                            (size_t)i * UW2_SY_SHIP_SLOT;
        const uint8_t *inst;
        char name[20];
        size_t len = 0u;

        if (ss[0] == 0xFFu ||
            (ss[UW2_SY_SHIP_FLAGS] & UW2_SY_SHIP_ON_MASK) !=
                UW2_SY_SHIP_ON) {
            continue;
        }
        if (i == exclude) {
            continue;
        }
        inst = e->slot + UW2_SY_OFS_INST +
               (size_t)ss[UW2_SY_SHIP_INST] * UW2_SY_INST_SIZE;
        while (len + 1u < sizeof name && len < 16u && inst[len] != 0u) {
            name[len] = (char)inst[len];
            len++;
        }
        name[len] = '\0';
        sy->ship_slot[n] = i;
        (void)snprintf(sy->list_labels[n], sizeof sy->list_labels[n],
                       "%u: %s", n + 1u, name);
        sy->list_ids[n] = i;
        n++;
    }
    sy->ship_n = n;
    return n;
}

static unsigned sy_gather(uw2_sy_state *sy, const uw2_sy_env *e)
{
    return sy_gather_except(sy, e, 0xFFFFFFFFu);
}

static void sy_open_list(uw2_sy_state *sy, const uw2_sy_env *e)
{
    if (sy_gather(sy, e) == 0u) {
        sy_finish(sy);
        return;
    }
    sy->kind = UW2_SY_KIND_LIST;
    sy->list_type = 7u;
    sy->list_count = sy->ship_n;
    sy->list_cursor = 0u;
    sy->list_scroll = 0u;
    sy->msg = 0u;
    sy->text[0] = '\0';
    sy->input_max = 0u;
    sy->phase = PH_LIST;
}

/* --- Sell: calculation, slot release, flagship change ------------------ */

static unsigned sy_u16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static void sy_wr16(uint8_t *p, unsigned v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static uint8_t *sy_supply(const uw2_sy_state *sy, const uw2_sy_env *e)
{
    return e->slot + UW2_SY_OFS_SUPPLY +
           (size_t)sy->selected_slot * UW2_SY_SUPPLY_SIZE;
}

static unsigned sy_used(const uint8_t *sup)
{
    unsigned used = sy_u16(sup + UW2_SY_SUP_WATER) / 10u +
                    sy_u16(sup + UW2_SY_SUP_FOOD) / 10u +
                    sy_u16(sup + UW2_SY_SUP_LUMBER) +
                    sy_u16(sup + UW2_SY_SUP_SHOT);
    unsigned c;

    for (c = 0u; c < UW2_SY_GOODS_N; c++) {
        if (sup[UW2_SY_SUP_HAVE + c] != 0xFFu) {
            used += sy_u16(sup + UW2_SY_SUP_GOODS + 2u * c);
        }
    }
    return used;
}

static unsigned sy_shipyard_index(const uw2_sy_env *e)
{
    unsigned sum = 0u;
    unsigned i;

    if (e->port >= 100u) {
        return 100u;                 /* outside a regular port [G] */
    }
    for (i = 0u; i < UW2_SY_META_RATES; i++) {
        sum += e->slot[UW2_SY_OFS_META +
                       (size_t)e->port * UW2_SY_META_SIZE +
                       UW2_SY_META_RATE0 + i];
    }
    return 50u + sum / 10u;
}

/* Full valuation of a new ship (ships.md), and half of it is the Sell price.
 * Addresses 0x32073–0x32087 / 0x2BE96–0x2BEAA confirm the division by 2. */
static unsigned sy_sale_quote(const uw2_sy_state *sy, const uw2_sy_env *e)
{
    const uint8_t *fl = sy_fleet(e);
    const uint8_t *ss;
    const uint8_t *inst;
    const uint8_t *model;
    unsigned type, base_tens, material, adjusted, full;

    if (fl == NULL) {
        return 0u;
    }
    ss = fl + UW2_SY_FLEET_SHIPS +
         (size_t)sy->selected_slot * UW2_SY_SHIP_SLOT;
    inst = e->slot + UW2_SY_OFS_INST +
           (size_t)ss[UW2_SY_SHIP_INST] * UW2_SY_INST_SIZE;
    type = inst[UW2_SY_INST_TYPE];
    if (type >= 25u) {
        return 0u;
    }
    model = e->slot + UW2_SY_OFS_MODEL + (size_t)type * UW2_SY_MODEL_SIZE;
    base_tens = sy_u16(model + UW2_SY_MODEL_BASE);
    material = inst[UW2_SY_INST_MATERIAL] & 7u;
    adjusted = (4u * base_tens) / 5u + (material * base_tens) / 10u;
    full = 10u * ((adjusted * sy_shipyard_index(e)) / 100u);
    return full / 2u;
}

static void sy_gold_add(uint8_t *slot, unsigned amount)
{
    uint64_t sum = (uint64_t)sy_gold(slot) + (uint64_t)amount;

    if (sum > (uint64_t)UW2_SY_GOLD_MAX) {
        sum = UW2_SY_GOLD_MAX;
    }
    sy_gold_store(slot, (uint32_t)sum);
}

static int sy_is_flagship(const uw2_sy_state *sy, const uw2_sy_env *e)
{
    return sy_supply(sy, e)[0x1Bu] == (uint8_t)e->hero;
}

/* 0x2BE60: captain swap on flagship replacement, duty=6 to the old captain,
 * gold capped at 600 000 000, ship release (0x5B3F). */
static void sy_sell_apply(uw2_sy_state *sy, const uw2_sy_env *e)
{
    uint8_t *sup_sold = sy_supply(sy, e);
    unsigned demote;

    if (sy->sell_replacement != 0xFFu) {
        uint8_t *sup_repl = e->slot + UW2_SY_OFS_SUPPLY +
                            (size_t)sy->sell_replacement *
                                UW2_SY_SUPPLY_SIZE;

        sup_sold[0x1Bu] = sup_repl[0x1Bu];
        sup_repl[0x1Bu] = (uint8_t)e->hero;
    }
    demote = sup_sold[0x1Bu];
    if (demote < UW2_SY_SAILORS && demote != e->hero) {
        e->slot[UW2_SY_OFS_SAILOR +
                (size_t)demote * UW2_SY_SAILOR_SIZE +
                UW2_SY_SAILOR_DUTY] = UW2_SY_DUTY_NAV;
    }
    sy_gold_add(e->slot, sy->price);

    {
        const uint8_t *fl = sy_fleet(e);
        uint8_t *ss;
        unsigned inst_id;

        if (fl == NULL) {
            sy_finish(sy);
            return;
        }
        ss = (uint8_t *)fl + UW2_SY_FLEET_SHIPS +
             (size_t)sy->selected_slot * UW2_SY_SHIP_SLOT;
        inst_id = ss[UW2_SY_SHIP_INST];
        if (inst_id < UW2_SY_INSTANCES) {
            uint8_t *inst = e->slot + UW2_SY_OFS_INST +
                            (size_t)inst_id * UW2_SY_INST_SIZE;

            inst[UW2_SY_INST_TYPE] = 0xFFu;
            inst[0x12u] = 0u;
            inst[0x13u] = 0u;
            sy_wr16(inst + 0x14u, 0u);
            sy_wr16(inst + 0x16u, 0u);
        }
        ss[0] = 0u;
        ss[1] = 0u;
        ss[2] = 0xFFu;
        ss[3] = 0xFFu;
        ss[4] = 0xFFu;
        ss[5] = 0xFFu;
        ss[6] = 0xFFu;
        ss[8] = 0u;
        sy_wr16(sup_sold + UW2_SY_SUP_WATER, 0u);
        sy_wr16(sup_sold + UW2_SY_SUP_FOOD, 0u);
        sy_wr16(sup_sold + UW2_SY_SUP_LUMBER, 0u);
        sy_wr16(sup_sold + UW2_SY_SUP_SHOT, 0u);
    }
}

static void sy_sell_start(uw2_sy_state *sy, const uw2_sy_env *e);
static void sy_sell_open_replace(uw2_sy_state *sy, const uw2_sy_env *e);
static void sy_sell_check_cargo(uw2_sy_state *sy, const uw2_sy_env *e);
static void sy_sell_check_crew(uw2_sy_state *sy, const uw2_sy_env *e);
static void sy_sell_offer(uw2_sy_state *sy, const uw2_sy_env *e);

static void sy_sell_start(uw2_sy_state *sy, const uw2_sy_env *e)
{
    sy->sell_replacement = 0xFFu;
    if (sy_gather(sy, e) == 0u) {
        sy_finish(sy);
        return;
    }
    if (sy->ship_n == 1u) {
        sy_show(sy, e, UW2_SY_MSG_SELL_ONLY, UW2_SY_KIND_MSG, 0, 0u);
        sy->input_max = 0u;
        sy->phase = PH_SELL_MSG208;
        return;
    }
    sy_show(sy, e, UW2_SY_MSG_SELL_ASK, UW2_SY_KIND_LIST, 0, 0u);
    sy->list_type = 7u;
    sy->list_count = sy->ship_n;
    sy->list_cursor = 0u;
    sy->list_scroll = 0u;
    sy->input_max = 0u;
    sy->phase = PH_SELL_LIST;
}

static void sy_sell_open_replace(uw2_sy_state *sy, const uw2_sy_env *e)
{
    if (sy_gather_except(sy, e, sy->selected_slot) == 0u) {
        sy_show(sy, e, UW2_SY_MSG_SELL_ONLY, UW2_SY_KIND_MSG, 0, 0u);
        sy->input_max = 0u;
        sy->phase = PH_SELL_MSG208;
        return;
    }
    sy_show(sy, e, UW2_SY_MSG_SELL_REPL, UW2_SY_KIND_LIST, 0, 0u);
    sy->list_type = 7u;
    sy->list_count = sy->ship_n;
    sy->list_cursor = 0u;
    sy->list_scroll = 0u;
    sy->input_max = 0u;
    sy->phase = PH_SELL_REPLACE;
}

static void sy_sell_check_cargo(uw2_sy_state *sy, const uw2_sy_env *e)
{
    if (sy_used(sy_supply(sy, e)) > 0u) {
        sy_show(sy, e, UW2_SY_MSG_SELL_CARGO, UW2_SY_KIND_YN, 0, 0u);
        sy->phase = PH_SELL_CARGO;
    } else {
        sy_sell_check_crew(sy, e);
    }
}

static void sy_sell_check_crew(uw2_sy_state *sy, const uw2_sy_env *e)
{
    const uint8_t *fl = sy_fleet(e);
    const uint8_t *ss;

    if (fl == NULL) {
        sy_finish(sy);
        return;
    }
    ss = fl + UW2_SY_FLEET_SHIPS +
         (size_t)sy->selected_slot * UW2_SY_SHIP_SLOT;
    if (sy_u16(ss) > 0u) {
        sy_show(sy, e, UW2_SY_MSG_SELL_CREW, UW2_SY_KIND_YN, 0, 0u);
        sy->phase = PH_SELL_CREW;
    } else {
        sy_sell_offer(sy, e);
    }
}

static void sy_sell_offer(uw2_sy_state *sy, const uw2_sy_env *e)
{
    sy->price = sy_sale_quote(sy, e);
    sy_show(sy, e, UW2_SY_MSG_SELL_OFFER, UW2_SY_KIND_YN, 1, sy->price);
    sy->phase = PH_SELL_OFFER;
}

/* --- Remodel: Figurehead / Guns / Load Capacity ----------------------- */

static unsigned sy_random(uint32_t *rng, unsigned bound)
{
    uint32_t seed, value;

    if (rng == NULL || bound == 0u) {
        return 0u;
    }
    seed = *rng * 0x41C64E6Du + 0x3039u;
    *rng = seed;
    value = (seed >> 16) & 0x7FFFu;
    return value % bound;
}

static uint8_t *sy_ship_slot_ptr(const uw2_sy_env *e, unsigned slot)
{
    const uint8_t *fl = sy_fleet(e);

    if (fl == NULL) {
        return NULL;
    }
    return (uint8_t *)fl + UW2_SY_FLEET_SHIPS +
           (size_t)slot * UW2_SY_SHIP_SLOT;
}

static uint8_t *sy_ship_inst_ptr(const uw2_sy_env *e, unsigned slot)
{
    uint8_t *ss = sy_ship_slot_ptr(e, slot);

    if (ss == NULL) {
        return NULL;
    }
    return e->slot + UW2_SY_OFS_INST +
           (size_t)ss[UW2_SY_SHIP_INST] * UW2_SY_INST_SIZE;
}

static const uint8_t *sy_ship_model_ptr(const uw2_sy_env *e, unsigned slot)
{
    uint8_t *inst = sy_ship_inst_ptr(e, slot);
    unsigned type;

    if (inst == NULL) {
        return NULL;
    }
    type = inst[UW2_SY_INST_TYPE];
    if (type >= 25u) {
        return NULL;
    }
    return e->slot + UW2_SY_OFS_MODEL + (size_t)type * UW2_SY_MODEL_SIZE;
}

static unsigned sy_port_u16(const uw2_sy_env *e, unsigned off)
{
    if (e->port >= 100u) {
        return 0u;
    }
    return sy_u16(e->slot + UW2_SY_OFS_META +
                  (size_t)e->port * UW2_SY_META_SIZE + off);
}

static unsigned sy_port_economy(const uw2_sy_env *e)
{
    return sy_port_u16(e, 0u);
}

static unsigned sy_port_industry(const uw2_sy_env *e)
{
    return sy_port_u16(e, 4u);
}

static unsigned sy_hero_luck(const uw2_sy_env *e)
{
    if (e->hero >= UW2_SY_SAILORS) {
        return 0u;
    }
    return e->slot[UW2_SY_OFS_SAILOR +
                   (size_t)e->hero * UW2_SY_SAILOR_SIZE +
                   UW2_SY_SAILOR_LUCK];
}

static void sy_remodel_menu(uw2_sy_state *sy)
{
    sy->msg = 0u;
    sy->kind = UW2_SY_KIND_CHOICE;
    sy->text[0] = '\0';
    (void)snprintf(sy->list_labels[0], sizeof sy->list_labels[0], "%s",
                   "Figurehead");
    (void)snprintf(sy->list_labels[1], sizeof sy->list_labels[1], "%s",
                   "Guns");
    (void)snprintf(sy->list_labels[2], sizeof sy->list_labels[2], "%s",
                   "Load Capacity");
    (void)snprintf(sy->list_labels[3], sizeof sy->list_labels[3], "%s",
                   "Rename");
    sy->choice_items = 4u;
    sy->choice_epoch++;
    sy->input_max = 0u;
    sy->phase = PH_REM_MENU;
}

static void sy_remodel_open_ships(uw2_sy_state *sy, const uw2_sy_env *e)
{
    unsigned msg;

    if (sy_gather(sy, e) == 0u) {
        sy_remodel_menu(sy);
        return;
    }
    msg = (sy->step == 0u) ? UW2_SY_MSG_FIG_SHIP
                           : ((sy->step == 1u) ? UW2_SY_MSG_GUN_SHIP
                                               : UW2_SY_MSG_LOAD_SHIP);
    sy_show(sy, e, msg, UW2_SY_KIND_LIST, 0, 0u);
    sy->list_type = 7u;
    sy->list_count = sy->ship_n;
    sy->list_cursor = 0u;
    sy->list_scroll = 0u;
    sy->input_max = 0u;
    sy->phase = (sy->step == 0u) ? PH_REM_SHIP_FIG
                                 : ((sy->step == 1u) ? PH_REM_SHIP_GUNS
                                 : ((sy->step == 2u) ? PH_REM_SHIP_LOAD
                                                     : PH_REM_SHIP_RENAME));
}

static void sy_remodel_open_fig(uw2_sy_state *sy, const uw2_sy_env *e)
{
    unsigned normal = sy_port_economy(e) / 100u + 1u;
    unsigned count = 0u;
    unsigned i;

    if (normal > 8u) {
        normal = 8u;
    }
    for (i = 0u; i < normal && count < UW2_SY_MAX_LABELS; i++) {
        (void)snprintf(sy->list_labels[count],
                       sizeof sy->list_labels[count], "%u: %s", i + 1u,
                       sy_fig_names[i]);
        count++;
    }
    if (sy->rare_angel && count < UW2_SY_MAX_LABELS) {
        (void)snprintf(sy->list_labels[count],
                       sizeof sy->list_labels[count], "%u: %s", count + 1u,
                       sy_fig_names[8]);
        count++;
    }
    if (sy->rare_goddess && count < UW2_SY_MAX_LABELS) {
        (void)snprintf(sy->list_labels[count],
                       sizeof sy->list_labels[count], "%u: %s", count + 1u,
                       sy_fig_names[9]);
        count++;
    }
    sy_show(sy, e, UW2_SY_MSG_TYPE, UW2_SY_KIND_CHOICE, 0, 0u);
    sy->choice_items = count;
    sy->choice_epoch++;
    sy->input_max = 0u;
    sy->phase = PH_REM_FIG_LIST;
}

static void sy_remodel_open_guns(uw2_sy_state *sy, const uw2_sy_env *e)
{
    unsigned total = sy_port_economy(e) + sy_port_industry(e);
    unsigned normal = total / 200u + 1u;
    unsigned count = 0u;
    unsigned i;

    if (normal > 6u) {
        normal = 6u;
    }
    for (i = 0u; i < normal && count < UW2_SY_MAX_LABELS; i++) {
        (void)snprintf(sy->list_labels[count],
                       sizeof sy->list_labels[count], "%u: %s", i + 1u,
                       sy_gun_names[i]);
        count++;
    }
    if (sy->rare_carronade && count < UW2_SY_MAX_LABELS) {
        (void)snprintf(sy->list_labels[count],
                       sizeof sy->list_labels[count], "%u: %s", count + 1u,
                       sy_gun_names[6]);
        count++;
    }
    sy_show(sy, e, UW2_SY_MSG_TYPE, UW2_SY_KIND_CHOICE, 0, 0u);
    sy->choice_items = count;
    sy->choice_epoch++;
    sy->input_max = 0u;
    sy->phase = PH_REM_GUN_LIST;
}

static void sy_remodel_open_bunks(uw2_sy_state *sy, const uw2_sy_env *e)
{
    const uint8_t *model = sy_ship_model_ptr(e, sy->selected_slot);

    if (model == NULL) {
        sy_remodel_menu(sy);
        return;
    }
    sy_show(sy, e, UW2_SY_MSG_BUNKS, UW2_SY_KIND_NUM, 0, 0u);
    sy->input_max = (uint32_t)model[UW2_SY_MODEL_MAXCREW] * 10u;
    sy->phase = PH_REM_LOAD_BUNKS;
}

static void sy_remodel_open_guns_input(uw2_sy_state *sy,
                                       const uw2_sy_env *e)
{
    const uint8_t *model = sy_ship_model_ptr(e, sy->selected_slot);

    if (model == NULL) {
        sy_remodel_menu(sy);
        return;
    }
    sy_show(sy, e, UW2_SY_MSG_GUNSPACE, UW2_SY_KIND_NUM, 0, 0u);
    sy->input_max = model[UW2_SY_MODEL_MAXGUNS];
    sy->phase = PH_REM_LOAD_GUNS;
}

static void sy_remodel_start_rename(uw2_sy_state *sy,
                                    const uw2_sy_env *e)
{
    uint8_t *inst = sy_ship_inst_ptr(e, sy->selected_slot);
    unsigned n = 0u;

    sy->text_input[0] = '\0';
    sy->text_len = 0u;
    sy->text_max = UW2_SY_NAME_MAX;
    if (inst != NULL) {
        while (n < UW2_SY_NAME_MAX && inst[n] != '\0') {
            n++;
        }
        memcpy(sy->text_input, inst, n);
        sy->text_input[n] = '\0';
        sy->text_len = n;
    }
    sy_show(sy, e, UW2_SY_MSG_RENAME, UW2_SY_KIND_TEXT, 0, 0u);
    sy->phase = PH_REM_RENAME;
}

static void sy_remodel_msg(uw2_sy_state *sy, const uw2_sy_env *e,
                           unsigned msg, unsigned next)
{
    sy_show(sy, e, msg, UW2_SY_KIND_MSG, 0, 0u);
    sy->remodel_msg_next = next;
    sy->input_max = 0u;
    sy->phase = PH_REM_MSG;
}

static void sy_remodel_roll_fig(uw2_sy_state *sy, const uw2_sy_env *e)
{
    unsigned eco = sy_port_economy(e);
    unsigned ind = sy_port_industry(e);
    unsigned luck = sy_hero_luck(e);

    sy->rare_angel = 0u;
    sy->rare_goddess = 0u;
    if (eco > 800u && ind > 800u && luck > 80u) {
        if (sy_random(e->rng, 20u) == 0u) {
            sy->rare_angel = 1u;
            if (luck > 90u && sy_random(e->rng, luck) >= 90u) {
                sy->rare_goddess = 1u;
            }
        }
    }
}

static void sy_remodel_roll_guns(uw2_sy_state *sy, const uw2_sy_env *e)
{
    unsigned eco = sy_port_economy(e);
    unsigned ind = sy_port_industry(e);
    unsigned luck = sy_hero_luck(e);

    sy->rare_carronade = 0u;
    if (eco > 900u && ind > 900u && luck > 90u &&
        sy_random(e->rng, 20u) == 0u) {
        sy->rare_carronade = 1u;
    }
}

static void sy_repair_select(uw2_sy_state *sy, const uw2_sy_env *e,
                             int index)
{
    const uint8_t *fl = sy_fleet(e);
    const uint8_t *ss;
    const uint8_t *inst;
    const uint8_t *model;
    unsigned type;
    long units;

    if (fl == NULL || index < 0 || (unsigned)index >= sy->ship_n) {
        return;
    }
    sy->selected_slot = sy->ship_slot[index];
    ss = fl + UW2_SY_FLEET_SHIPS +
         (size_t)sy->selected_slot * UW2_SY_SHIP_SLOT;
    inst = e->slot + UW2_SY_OFS_INST +
           (size_t)ss[UW2_SY_SHIP_INST] * UW2_SY_INST_SIZE;
    type = inst[UW2_SY_INST_TYPE];
    if (type >= 25u) {
        sy_show(sy, e, UW2_SY_MSG_NO_WORK, UW2_SY_KIND_MSG, 0, 0u);
        sy->phase = PH_MSG204;
        return;
    }
    model = e->slot + UW2_SY_OFS_MODEL + (size_t)type * UW2_SY_MODEL_SIZE;
    units = (long)ss[UW2_SY_SHIP_MAX] - (long)ss[UW2_SY_SHIP_CUR] -
            (long)ss[UW2_SY_SHIP_TACK] - (long)ss[UW2_SY_SHIP_POWER] +
            (long)model[UW2_SY_MODEL_TACK] + (long)model[UW2_SY_MODEL_POWER];
    if (units <= 0) {
        sy_show(sy, e, UW2_SY_MSG_NO_WORK, UW2_SY_KIND_MSG, 0, 0u);
        sy->phase = PH_MSG204;
        return;
    }
    sy->price = (unsigned)(units * 20L);
    sy_show(sy, e, UW2_SY_MSG_COST, UW2_SY_KIND_YN, 1, sy->price);
    sy->phase = PH_YN205;
}

void uw2_sy_reset(uw2_sy_state *sy)
{
    if (sy != NULL) {
        memset(sy, 0, sizeof *sy);
    }
}

unsigned uw2_sy_begin(uw2_sy_state *sy, const uw2_sy_env *env,
                      unsigned command)
{
    if (sy == NULL || env == NULL || env->slot == NULL) {
        return UW2_SY_OUT_DONE;
    }
    uw2_sy_reset(sy);
    if (command == UW2_SY_CMD_SELL) {
        sy->active = 1;
        sy->command = command;
        sy_sell_start(sy, env);
        return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
    }
    if (command == UW2_SY_CMD_REMODEL) {
        sy->active = 1;
        sy->command = command;
        sy->step = 0u;
        sy->rare_angel = 0u;
        sy->rare_goddess = 0u;
        sy->rare_carronade = 0u;
        sy_remodel_menu(sy);
        return UW2_SY_OUT_STILL;
    }
    if (command != UW2_SY_CMD_REPAIR) {
        return UW2_SY_OUT_DONE;
    }
    sy->active = 1;
    sy->command = command;
    sy_open_list(sy, env);
    return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
}

unsigned uw2_sy_advance(uw2_sy_state *sy, const uw2_sy_env *env)
{
    if (sy == NULL || env == NULL || !sy->active) {
        return UW2_SY_OUT_DONE;
    }
    switch (sy->phase) {
    case PH_SELL_MSG208:
        sy_finish(sy);
        return UW2_SY_OUT_DONE;
    case PH_SELL_MSG214:
        sy_sell_start(sy, env);
        return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
    case PH_REM_MSG:
        switch (sy->remodel_msg_next) {
        case SY_REM_NEXT_SHIPS:
            sy_remodel_open_ships(sy, env);
            break;
        case SY_REM_NEXT_FIG:
            sy_remodel_open_fig(sy, env);
            break;
        case SY_REM_NEXT_GUN:
            sy_remodel_open_guns(sy, env);
            break;
        case SY_REM_NEXT_BUNKS:
            sy_remodel_open_bunks(sy, env);
            break;
        default:
            sy_remodel_menu(sy);
            break;
        }
        return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
    case PH_MSG204:
    case PH_MSG206:
    case PH_MSG207:
    case PH_MSG1047:
        sy_open_list(sy, env);
        return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
    default:
        break;
    }
    sy_finish(sy);
    return UW2_SY_OUT_DONE;
}

unsigned uw2_sy_text_input(uw2_sy_state *sy, const uw2_sy_env *env, int ch)
{
    if (sy == NULL || env == NULL || !sy->active ||
        sy->kind != UW2_SY_KIND_TEXT ||
        sy->command != UW2_SY_CMD_REMODEL ||
        sy->phase != PH_REM_RENAME) {
        return UW2_SY_OUT_DONE;
    }
    if (ch < 0x20 || ch > 0x7E) {
        return UW2_SY_OUT_STILL;
    }
    if (sy->text_len < sy->text_max &&
        sy->text_len + 1u < sizeof sy->text_input) {
        sy->text_input[sy->text_len] = (char)ch;
        sy->text_len++;
        sy->text_input[sy->text_len] = '\0';
    }
    return UW2_SY_OUT_STILL;
}

unsigned uw2_sy_text_backspace(uw2_sy_state *sy, const uw2_sy_env *env)
{
    if (sy == NULL || env == NULL || !sy->active ||
        sy->kind != UW2_SY_KIND_TEXT ||
        sy->command != UW2_SY_CMD_REMODEL ||
        sy->phase != PH_REM_RENAME) {
        return UW2_SY_OUT_DONE;
    }
    if (sy->text_len > 0u) {
        sy->text_len--;
        sy->text_input[sy->text_len] = '\0';
    }
    return UW2_SY_OUT_STILL;
}

unsigned uw2_sy_text_commit(uw2_sy_state *sy, const uw2_sy_env *env)
{
    uint8_t *inst;
    unsigned i;

    if (sy == NULL || env == NULL || !sy->active ||
        sy->kind != UW2_SY_KIND_TEXT ||
        sy->command != UW2_SY_CMD_REMODEL ||
        sy->phase != PH_REM_RENAME) {
        return UW2_SY_OUT_DONE;
    }
    if (sy->text_len == 0u) {
        return UW2_SY_OUT_STILL;
    }
    inst = sy_ship_inst_ptr(env, sy->selected_slot);
    if (inst == NULL) {
        sy_remodel_open_ships(sy, env);
        return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
    }
    for (i = 0u; i <= UW2_SY_NAME_MAX; i++) {
        inst[i] = (i < sy->text_len) ? (uint8_t)sy->text_input[i] : 0u;
    }
    sy_remodel_open_ships(sy, env);
    return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
}

unsigned uw2_sy_text_cancel(uw2_sy_state *sy, const uw2_sy_env *env)
{
    if (sy == NULL || env == NULL || !sy->active ||
        sy->kind != UW2_SY_KIND_TEXT ||
        sy->command != UW2_SY_CMD_REMODEL ||
        sy->phase != PH_REM_RENAME) {
        return UW2_SY_OUT_DONE;
    }
    sy_remodel_open_ships(sy, env);
    return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
}

unsigned uw2_sy_input(uw2_sy_state *sy, const uw2_sy_env *env, uint32_t value)
{
    if (sy == NULL || env == NULL || !sy->active ||
        sy->kind != UW2_SY_KIND_NUM) {
        return UW2_SY_OUT_DONE;
    }
    if (sy->command != UW2_SY_CMD_REMODEL) {
        return UW2_SY_OUT_DONE;
    }
    if (sy->phase == PH_REM_GUN_QTY) {
        sy_arg a[4];
        const char *name;
        unsigned qty;
        unsigned cost;

        if (value > sy->input_max) {
            return UW2_SY_OUT_STILL;
        }
        if (value == 0u) {
            sy_remodel_open_guns(sy, env);
            return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
        }
        qty = (unsigned)value;
        name = sy_gun_names[sy->remodel_choice - 1u];
        cost = qty * sy_gun_prices[sy->remodel_choice - 1u];
        sy->remodel_qty = qty;
        sy->price = cost;
        sy_arg_n(&a[0], (long)qty);
        sy_arg_s(&a[1], name);
        sy_arg_s(&a[2], (qty == 1u) ? "" : "s");
        sy_arg_n(&a[3], (long)cost);
        sy_show_args(sy, env, UW2_SY_MSG_GUN_OFFER, UW2_SY_KIND_YN,
                     a, 4u);
        sy->phase = PH_REM_GUN_CONFIRM;
        return UW2_SY_OUT_STILL;
    }
    if (sy->phase == PH_REM_LOAD_BUNKS) {
        const uint8_t *model = sy_ship_model_ptr(env, sy->selected_slot);

        if (model == NULL) {
            sy_remodel_menu(sy);
            return UW2_SY_OUT_DONE;
        }
        if (value > sy->input_max ||
            value < (uint32_t)model[UW2_SY_MODEL_MINCREW]) {
            return UW2_SY_OUT_STILL;
        }
        sy->remodel_bunks = (unsigned)value;
        sy_remodel_open_guns_input(sy, env);
        return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
    }
    if (sy->phase == PH_REM_LOAD_GUNS) {
        if (value > sy->input_max) {
            return UW2_SY_OUT_STILL;
        }
        sy->remodel_gunspaces = (unsigned)value;
        sy_show(sy, env, UW2_SY_MSG_OK, UW2_SY_KIND_YN, 0, 0u);
        sy->phase = PH_REM_LOAD_CONFIRM;
        return UW2_SY_OUT_STILL;
    }
    return UW2_SY_OUT_DONE;
}

unsigned uw2_sy_answer(uw2_sy_state *sy, const uw2_sy_env *env, int yes)
{
    const uint8_t *fl;
    uint8_t *ss;
    const uint8_t *inst;
    const uint8_t *model;
    unsigned type;

    if (sy == NULL || env == NULL || env->slot == NULL || !sy->active ||
        sy->kind != UW2_SY_KIND_YN) {
        return UW2_SY_OUT_DONE;
    }
    if (sy->phase != PH_YN205) {
        if (sy->command == UW2_SY_CMD_SELL) {
            switch (sy->phase) {
        case PH_SELL_CONFIRM:
            if (!yes) {
                sy_sell_start(sy, env);
                return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
            }
            if (sy_is_flagship(sy, env)) {
                sy_show(sy, env, UW2_SY_MSG_SELL_FLAG, UW2_SY_KIND_YN,
                        0, 0u);
                sy->phase = PH_SELL_FLAG209;
            } else {
                sy_sell_check_cargo(sy, env);
            }
            return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
        case PH_SELL_FLAG209:
            if (!yes) {
                sy_sell_start(sy, env);
                return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
            }
            sy_sell_open_replace(sy, env);
            return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
        case PH_SELL_CARGO:
            if (!yes) {
                sy_sell_start(sy, env);
            } else {
                sy_sell_check_crew(sy, env);
            }
            return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
        case PH_SELL_CREW:
            if (!yes) {
                sy_sell_start(sy, env);
            } else {
                sy_sell_offer(sy, env);
            }
            return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
        case PH_SELL_OFFER:
            if (!yes) {
                sy_show(sy, env, UW2_SY_MSG_SELL_BYE, UW2_SY_KIND_MSG,
                        0, 0u);
                sy->phase = PH_SELL_MSG214;
                return UW2_SY_OUT_STILL;
            }
            sy_sell_apply(sy, env);
            sy_sell_start(sy, env);
            return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
            default:
                return UW2_SY_OUT_DONE;
            }
        }
        if (sy->command == UW2_SY_CMD_REMODEL) {
            switch (sy->phase) {
            case PH_REM_FIG_CONFIRM:
                if (!yes) {
                    sy_remodel_open_fig(sy, env);
                } else if (sy_gold(env->slot) < sy->price) {
                    sy_remodel_msg(sy, env, UW2_SY_MSG_POOR,
                                   SY_REM_NEXT_FIG);
                } else {
                    sy_gold_store(env->slot,
                                  sy_gold(env->slot) - sy->price);
                    sy_supply(sy, env)[UW2_SY_SUP_FIGUREHEAD] =
                        (uint8_t)sy->remodel_choice;
                    sy_remodel_open_ships(sy, env);
                }
                return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
            case PH_REM_GUN_CONFIRM: {
                uint8_t *rem_ss =
                    sy_ship_slot_ptr(env, sy->selected_slot);

                if (!yes) {
                    sy_remodel_open_guns(sy, env);
                } else if (sy_gold(env->slot) < sy->price) {
                    sy_remodel_msg(sy, env, UW2_SY_MSG_POOR,
                                   SY_REM_NEXT_GUN);
                } else if (rem_ss != NULL) {
                    const unsigned same =
                        (rem_ss[UW2_SY_SHIP_FLAGS] &
                         UW2_SY_SHIP_GUNTYPE_MASK) ==
                        (uint8_t)sy->remodel_choice;
                    unsigned guns = same
                        ? (unsigned)rem_ss[UW2_SY_SHIP_GUNS] +
                              sy->remodel_qty
                        : sy->remodel_qty;

                    if (guns > 255u) {
                        guns = 255u;
                    }
                    rem_ss[UW2_SY_SHIP_GUNS] = (uint8_t)guns;
                    rem_ss[UW2_SY_SHIP_FLAGS] =
                        (uint8_t)((rem_ss[UW2_SY_SHIP_FLAGS] &
                                   ~UW2_SY_SHIP_GUNTYPE_MASK) |
                                  (uint8_t)sy->remodel_choice);
                    sy_gold_store(env->slot,
                                  sy_gold(env->slot) - sy->price);
                    sy_remodel_open_ships(sy, env);
                }
                return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
            }
            case PH_REM_LOAD_COST:
                if (!yes) {
                    sy_remodel_open_ships(sy, env);
                } else if (sy_gold(env->slot) < sy->price) {
                    sy_remodel_msg(sy, env, UW2_SY_MSG_POOR,
                                   SY_REM_NEXT_SHIPS);
                } else {
                    sy_remodel_open_bunks(sy, env);
                }
                return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
            case PH_REM_LOAD_CONFIRM: {
                const uint8_t *rem_model =
                    sy_ship_model_ptr(env, sy->selected_slot);
                uint8_t *rem_inst =
                    sy_ship_inst_ptr(env, sy->selected_slot);
                uint8_t *rem_ss =
                    sy_ship_slot_ptr(env, sy->selected_slot);

                if (!yes) {
                    sy_remodel_open_bunks(sy, env);
                } else if (rem_model != NULL && rem_inst != NULL &&
                           rem_ss != NULL) {
                    unsigned capacity =
                        sy_u16(rem_model + UW2_SY_MODEL_CAPACITY);
                    unsigned cargo = (capacity >
                                      sy->remodel_bunks +
                                          sy->remodel_gunspaces)
                        ? (capacity - sy->remodel_bunks -
                           sy->remodel_gunspaces)
                        : 0u;
                    unsigned used = sy_used(sy_supply(sy, env));

                    if (used > cargo) {
                        sy_remodel_msg(sy, env, UW2_SY_MSG_CARGO,
                                       SY_REM_NEXT_BUNKS);
                    } else {
                        unsigned crew = sy_u16(rem_ss);
                        unsigned guns = rem_ss[UW2_SY_SHIP_GUNS];

                        if (crew > sy->remodel_bunks) {
                            crew = sy->remodel_bunks;
                        }
                        if (guns > sy->remodel_gunspaces) {
                            guns = sy->remodel_gunspaces;
                        }
                        sy_wr16(rem_ss, crew);
                        rem_ss[UW2_SY_SHIP_GUNS] = (uint8_t)guns;
                        sy_wr16(rem_inst + UW2_SY_INST_BUNKS,
                                sy->remodel_bunks);
                        sy_wr16(rem_inst + UW2_SY_INST_CAP, cargo);
                        sy_gold_store(env->slot,
                                      sy_gold(env->slot) - sy->price);
                        sy_remodel_open_ships(sy, env);
                    }
                }
                return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
            }
            default:
                return UW2_SY_OUT_DONE;
            }
        }
        return UW2_SY_OUT_DONE;
    }
    if (!yes) {
        sy_show(sy, env, UW2_SY_MSG_REFUSE, UW2_SY_KIND_MSG, 0, 0u);
        sy->phase = PH_MSG206;
        return UW2_SY_OUT_STILL;
    }
    if (sy_gold(env->slot) < sy->price) {
        sy_show(sy, env, UW2_SY_MSG_POOR, UW2_SY_KIND_MSG, 0, 0u);
        sy->phase = PH_MSG207;
        return UW2_SY_OUT_STILL;
    }
    sy_gold_store(env->slot, sy_gold(env->slot) - sy->price);
    fl = sy_fleet(env);
    if (fl == NULL) {
        sy_finish(sy);
        return UW2_SY_OUT_DONE;
    }
    ss = (uint8_t *)fl + UW2_SY_FLEET_SHIPS +
         (size_t)sy->selected_slot * UW2_SY_SHIP_SLOT;
    inst = env->slot + UW2_SY_OFS_INST +
           (size_t)ss[UW2_SY_SHIP_INST] * UW2_SY_INST_SIZE;
    type = inst[UW2_SY_INST_TYPE];
    if (type >= 25u) {
        sy_finish(sy);
        return UW2_SY_OUT_DONE;
    }
    model = env->slot + UW2_SY_OFS_MODEL + (size_t)type * UW2_SY_MODEL_SIZE;
    ss[UW2_SY_SHIP_CUR] = ss[UW2_SY_SHIP_MAX];
    ss[UW2_SY_SHIP_TACK] = model[UW2_SY_MODEL_TACK];
    ss[UW2_SY_SHIP_POWER] = model[UW2_SY_MODEL_POWER];
    sy_show(sy, env, UW2_SY_MSG_DONE, UW2_SY_KIND_MSG, 0, 0u);
    sy->phase = PH_MSG1047;
    return UW2_SY_OUT_STILL;
}

unsigned uw2_sy_list_select(uw2_sy_state *sy, const uw2_sy_env *env,
                            int index)
{
    if (sy == NULL || env == NULL || !sy->active ||
        sy->kind != UW2_SY_KIND_LIST) {
        return UW2_SY_OUT_DONE;
    }
    if (sy->phase == PH_LIST) {
        if (index < 0) {
            sy_finish(sy);
            return UW2_SY_OUT_DONE;
        }
        if ((unsigned)index >= sy->ship_n) {
            return UW2_SY_OUT_STILL;
        }
        sy_repair_select(sy, env, index);
        return UW2_SY_OUT_STILL;
    }
    if (sy->command == UW2_SY_CMD_REMODEL) {
        if (sy->phase == PH_REM_SHIP_FIG ||
            sy->phase == PH_REM_SHIP_GUNS ||
            sy->phase == PH_REM_SHIP_LOAD ||
            sy->phase == PH_REM_SHIP_RENAME) {
            if (index < 0) {
                sy_remodel_menu(sy);
                return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
            }
            if ((unsigned)index >= sy->ship_n) {
                return UW2_SY_OUT_STILL;
            }
            sy->selected_slot = sy->list_ids[index];
            if (sy->phase == PH_REM_SHIP_FIG) {
                sy_remodel_open_fig(sy, env);
            } else if (sy->phase == PH_REM_SHIP_GUNS) {
                sy_remodel_open_guns(sy, env);
            } else if (sy->phase == PH_REM_SHIP_RENAME) {
                sy_remodel_start_rename(sy, env);
            } else {
                const uint8_t *model =
                    sy_ship_model_ptr(env, sy->selected_slot);

                if (model == NULL) {
                    sy_remodel_menu(sy);
                } else {
                    sy->price = sy_u16(model + UW2_SY_MODEL_BASE);
                    sy_show(sy, env, UW2_SY_MSG_LOAD_COST, UW2_SY_KIND_YN,
                            1, sy->price);
                    sy->phase = PH_REM_LOAD_COST;
                }
            }
            return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
        }
        return UW2_SY_OUT_DONE;
    }
    if (sy->command != UW2_SY_CMD_SELL) {
        return UW2_SY_OUT_DONE;
    }
    if (sy->phase == PH_SELL_LIST) {
        if (index < 0) {
            sy_finish(sy);
            return UW2_SY_OUT_DONE;
        }
        if ((unsigned)index >= sy->ship_n) {
            return UW2_SY_OUT_STILL;
        }
        sy->selected_slot = sy->list_ids[index];
        sy_show(sy, env, UW2_SY_MSG_SELL_OK, UW2_SY_KIND_YN, 0, 0u);
        sy->phase = PH_SELL_CONFIRM;
        return UW2_SY_OUT_STILL;
    }
    if (sy->phase == PH_SELL_REPLACE) {
        if (index < 0) {
            sy_sell_start(sy, env);
            return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
        }
        if ((unsigned)index >= sy->ship_n) {
            return UW2_SY_OUT_STILL;
        }
        sy->sell_replacement = sy->list_ids[index];
        sy_sell_check_cargo(sy, env);
        return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
    }
    return UW2_SY_OUT_DONE;
}

unsigned uw2_sy_choose(uw2_sy_state *sy, const uw2_sy_env *env, int index)
{
    if (sy == NULL || env == NULL || !sy->active ||
        sy->kind != UW2_SY_KIND_CHOICE) {
        return UW2_SY_OUT_DONE;
    }
    if (sy->command != UW2_SY_CMD_REMODEL) {
        return UW2_SY_OUT_DONE;
    }
    if (sy->phase == PH_REM_MENU) {
        if (index < 0) {
            sy_finish(sy);
            return UW2_SY_OUT_DONE;
        }
        if (index == 0) {
            sy->step = 0u;
            sy_remodel_roll_fig(sy, env);
            if (sy->rare_angel) {
                sy_remodel_msg(sy, env, UW2_SY_MSG_RARE,
                               SY_REM_NEXT_SHIPS);
            } else {
                sy_remodel_open_ships(sy, env);
            }
        } else if (index == 1) {
            sy->step = 1u;
            sy_remodel_roll_guns(sy, env);
            if (sy->rare_carronade) {
                sy_remodel_msg(sy, env, UW2_SY_MSG_RARE,
                               SY_REM_NEXT_SHIPS);
            } else {
                sy_remodel_open_ships(sy, env);
            }
        } else if (index == 2) {
            sy->step = 2u;
            sy_remodel_open_ships(sy, env);
        } else if (index == 3) {
            sy->step = 3u;
            sy_remodel_open_ships(sy, env);
        }
        return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
    }
    if (sy->phase == PH_REM_FIG_LIST) {
        sy_arg a[2];
        unsigned pos;
        unsigned cost;
        const char *name;

        if (index < 0) {
            sy_remodel_open_ships(sy, env);
            return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
        }
        if ((unsigned)index >= sy->choice_items) {
            return UW2_SY_OUT_STILL;
        }
        pos = (unsigned)index + 1u;
        name = sy_fig_names[pos - 1u];
        cost = 500u * pos * pos;
        sy->remodel_choice = pos;
        sy->price = cost;
        sy_arg_s(&a[0], name);
        sy_arg_n(&a[1], (long)cost);
        sy_show_args(sy, env, UW2_SY_MSG_FIG_OFFER, UW2_SY_KIND_YN,
                     a, 2u);
        sy->phase = PH_REM_FIG_CONFIRM;
        return UW2_SY_OUT_STILL;
    }
    if (sy->phase == PH_REM_GUN_LIST) {
        const uint8_t *model;
        const uint8_t *inst;
        uint8_t *ss;
        unsigned pos;
        unsigned capacity, bunks, cargo, gunspaces, guns, remaining;
        int same;

        if (index < 0) {
            sy_remodel_open_ships(sy, env);
            return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
        }
        if ((unsigned)index >= sy->choice_items) {
            return UW2_SY_OUT_STILL;
        }
        model = sy_ship_model_ptr(env, sy->selected_slot);
        inst = sy_ship_inst_ptr(env, sy->selected_slot);
        ss = sy_ship_slot_ptr(env, sy->selected_slot);
        if (model == NULL || inst == NULL || ss == NULL) {
            sy_remodel_open_guns(sy, env);
            return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
        }
        pos = (unsigned)index + 1u;
        capacity = sy_u16(model + UW2_SY_MODEL_CAPACITY);
        bunks = sy_u16(inst + UW2_SY_INST_BUNKS);
        cargo = sy_u16(inst + UW2_SY_INST_CAP);
        gunspaces = (capacity > bunks + cargo) ? (capacity - bunks - cargo)
                                               : 0u;
        if (gunspaces == 0u) {
            sy_remodel_msg(sy, env, UW2_SY_MSG_GUN_NONE, SY_REM_NEXT_GUN);
            return UW2_SY_OUT_STILL;
        }
        guns = ss[UW2_SY_SHIP_GUNS];
        same = ((ss[UW2_SY_SHIP_FLAGS] & UW2_SY_SHIP_GUNTYPE_MASK) ==
                (uint8_t)pos);
        remaining = same ? (gunspaces > guns ? gunspaces - guns : 0u)
                         : gunspaces;
        if (remaining == 0u) {
            sy_remodel_msg(sy, env, UW2_SY_MSG_GUN_FULL, SY_REM_NEXT_GUN);
            return UW2_SY_OUT_STILL;
        }
        sy->remodel_choice = pos;
        sy->remodel_remaining = remaining;
        if (same) {
            char plural[32];
            sy_arg a[2];

            (void)snprintf(plural, sizeof plural, "%s%s",
                           sy_gun_names[pos - 1u],
                           (remaining == 1u) ? "" : "s");
            sy_arg_n(&a[0], (long)remaining);
            sy_arg_s(&a[1], plural);
            sy_show_args(sy, env, UW2_SY_MSG_GUN_MORE, UW2_SY_KIND_NUM,
                         a, 2u);
        } else {
            sy_show(sy, env, UW2_SY_MSG_GUN_QTY, UW2_SY_KIND_NUM, 0, 0u);
        }
        sy->input_max = remaining;
        sy->phase = PH_REM_GUN_QTY;
        return UW2_SY_OUT_STILL;
    }
    return UW2_SY_OUT_DONE;
}

unsigned uw2_sy_cancel(uw2_sy_state *sy, const uw2_sy_env *env)
{
    if (sy == NULL || env == NULL || !sy->active) {
        return UW2_SY_OUT_DONE;
    }
    if (sy->command == UW2_SY_CMD_REMODEL) {
        if (sy->phase == PH_REM_MENU) {
            sy_finish(sy);
            return UW2_SY_OUT_DONE;
        }
        if (sy->phase == PH_REM_MSG) {
            return uw2_sy_advance(sy, env);
        }
        if (sy->phase == PH_REM_SHIP_FIG ||
            sy->phase == PH_REM_SHIP_GUNS ||
            sy->phase == PH_REM_SHIP_LOAD ||
            sy->phase == PH_REM_SHIP_RENAME) {
            sy_remodel_menu(sy);
            return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
        }
        if (sy->phase == PH_REM_RENAME) {
            sy_remodel_open_ships(sy, env);
            return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
        }
        if (sy->phase == PH_REM_FIG_LIST) {
            sy_remodel_open_ships(sy, env);
            return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
        }
        if (sy->phase == PH_REM_GUN_LIST ||
            sy->phase == PH_REM_GUN_QTY) {
            sy_remodel_open_guns(sy, env);
            return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
        }
        if (sy->phase == PH_REM_LOAD_BUNKS ||
            sy->phase == PH_REM_LOAD_GUNS) {
            sy_remodel_open_ships(sy, env);
            return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
        }
        if (sy->kind == UW2_SY_KIND_YN) {
            return uw2_sy_answer(sy, env, 0);
        }
        sy_finish(sy);
        return UW2_SY_OUT_DONE;
    }
    if (sy->command == UW2_SY_CMD_SELL) {
        if (sy->phase == PH_SELL_LIST) {
            sy_finish(sy);
            return UW2_SY_OUT_DONE;
        }
        if (sy->phase == PH_SELL_REPLACE) {
            sy_sell_start(sy, env);
            return sy->active ? UW2_SY_OUT_STILL : UW2_SY_OUT_DONE;
        }
    }
    if (sy->kind == UW2_SY_KIND_YN) {
        return uw2_sy_answer(sy, env, 0);
    }
    if (sy->kind == UW2_SY_KIND_MSG) {
        return uw2_sy_advance(sy, env);
    }
    sy_finish(sy);
    return UW2_SY_OUT_DONE;
}

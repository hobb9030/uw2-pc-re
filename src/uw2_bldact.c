/* uw2_bldact.c - actions of building menu items: church, bank, entry check.
 *
 * Numbers and step order — from the code (`vmdump.py`, see notes/findings/port-screen.md
 * §42). Module without SDL: only the save slot, texts, and PRNG.
 */
#include "uw2_bldact.h"
#include "uw2_time.h"

#include <stdio.h>
#include <string.h>

/* ---------------------------------------------------------------- slot --- */

static uint16_t rd16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static void wr16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)(v >> 8);
}

uint32_t uw2_ba_gold(const uint8_t *slot)
{
    uint32_t g;

    if (slot == NULL) {
        return 0u;
    }
    g = (uint32_t)slot[UW2_BA_OFS_GOLD] |
        ((uint32_t)slot[UW2_BA_OFS_GOLD + 1u] << 8) |
        ((uint32_t)slot[UW2_BA_OFS_GOLD + 2u] << 16) |
        ((uint32_t)slot[UW2_BA_OFS_GOLD + 3u] << 24);
    return g;
}

void uw2_ba_gold_store(uint8_t *slot, uint32_t gold)
{
    if (slot == NULL) {
        return;
    }
    slot[UW2_BA_OFS_GOLD] = (uint8_t)(gold & 0xFFu);
    slot[UW2_BA_OFS_GOLD + 1u] = (uint8_t)((gold >> 8) & 0xFFu);
    slot[UW2_BA_OFS_GOLD + 2u] = (uint8_t)((gold >> 16) & 0xFFu);
    slot[UW2_BA_OFS_GOLD + 3u] = (uint8_t)((gold >> 24) & 0xFFu);
}

int32_t uw2_ba_account(const uint8_t *slot)
{
    int32_t word;

    if (slot == NULL) {
        return 0;
    }
    word = (int32_t)(int16_t)rd16(slot + UW2_BA_OFS_ACCT_W);
    return word * 100 + (int32_t)slot[UW2_BA_OFS_ACCT_R];
}

void uw2_ba_account_store(uint8_t *slot, int32_t balance)
{
    int32_t q;
    int32_t rem;

    if (slot == NULL) {
        return;
    }
    /* `0x36F2` — division toward zero; a negative balance in Borrow/Repay still
     * gets −1 (floor), remainder = B − 100·word (0..100). */
    q = balance / 100;
    if (balance < 0) {
        q -= 1;
    }
    rem = balance - q * 100;
    wr16(slot + UW2_BA_OFS_ACCT_W, (uint16_t)(int16_t)q);
    slot[UW2_BA_OFS_ACCT_R] = (uint8_t)(rem & 0xFF);
}

unsigned uw2_ba_rank(const uint8_t *slot, unsigned hero)
{
    if (slot == NULL) {
        return 0u;
    }
    return (unsigned)slot[UW2_BA_OFS_FAME + (size_t)hero * UW2_BA_FAME_SIZE +
                         UW2_BA_FAME_RANK];
}

unsigned uw2_ba_fame_nation(const uint8_t *slot, unsigned hero, unsigned nation)
{
    if (slot == NULL) {
        return 0u;
    }
    return (unsigned)slot[UW2_BA_OFS_FAME + (size_t)hero * UW2_BA_FAME_SIZE +
                         UW2_BA_FAME_NATION + nation];
}

unsigned uw2_ba_luck(const uint8_t *slot, unsigned hero)
{
    if (slot == NULL) {
        return 0u;
    }
    return (unsigned)slot[UW2_BA_OFS_SAILOR + (size_t)hero * UW2_BA_SAILOR_SIZE +
                         UW2_BA_SAILOR_LUCK];
}

void uw2_ba_luck_store(uint8_t *slot, unsigned hero, unsigned luck)
{
    if (slot == NULL) {
        return;
    }
    slot[UW2_BA_OFS_SAILOR + (size_t)hero * UW2_BA_SAILOR_SIZE +
         UW2_BA_SAILOR_LUCK] = (uint8_t)luck;
}

void uw2_ba_name(const uint8_t *slot, unsigned hero, int surname, char *out,
                 size_t cap)
{
    size_t k = 0;
    const uint8_t *p;

    if (out == NULL || cap == 0u) {
        return;
    }
    out[0] = '\0';
    if (slot == NULL) {
        return;
    }
    p = slot + UW2_BA_OFS_SAILOR + (size_t)hero * UW2_BA_SAILOR_SIZE +
        (surname ? UW2_BA_SAILOR_LAST : 0u);
    while (k + 1u < cap && k < 9u && p[k] != 0u) {
        out[k] = (char)p[k];
        k++;
    }
    out[k] = '\0';
}

const char *uw2_ba_nation_name(const uint8_t *image, size_t image_size,
                               unsigned nation)
{
    size_t base;
    unsigned ptr;

    if (image == NULL || nation >= UW2_BA_NATION_N) {
        return NULL;
    }
    base = (size_t)UW2_BA_DS_OFFSET + (size_t)UW2_BA_DS_NATIONS +
           (size_t)nation * 2u;
    if (base + 2u > image_size) {
        return NULL;
    }
    ptr = (unsigned)image[base] | ((unsigned)image[base + 1u] << 8);
    if ((size_t)UW2_BA_DS_OFFSET + (size_t)ptr + 1u >= image_size) {
        return NULL;
    }
    return (const char *)(image + UW2_BA_DS_OFFSET + (size_t)ptr);
}

const char *uw2_ba_ds_cstr(const uint8_t *image, size_t image_size,
                           unsigned ds)
{
    if (image == NULL || (size_t)UW2_BA_DS_OFFSET + (size_t)ds + 1u >=
                             image_size) {
        return NULL;
    }
    return (const char *)(image + UW2_BA_DS_OFFSET + (size_t)ds);
}

const char *uw2_ba_order_name(const uint8_t *image, size_t image_size,
                              unsigned nation)
{
    size_t base;
    unsigned ptr;

    if (image == NULL || nation > 6u) {
        return NULL;
    }
    base = (size_t)UW2_BA_DS_OFFSET + (size_t)UW2_BA_DS_ORDERS +
           (size_t)nation * 2u;
    if (base + 2u > image_size) {
        return NULL;
    }
    ptr = (unsigned)image[base] | ((unsigned)image[base + 1u] << 8);
    if ((size_t)UW2_BA_DS_OFFSET + (size_t)ptr + 1u >= image_size) {
        return NULL;
    }
    return (const char *)(image + UW2_BA_DS_OFFSET + (size_t)ptr);
}

unsigned uw2_ba_lodge_support(const uint8_t *slot, unsigned port,
                              unsigned nation)
{
    if (slot == NULL || port >= 100u || nation >= 6u) {
        return 0u;
    }
    return (unsigned)slot[UW2_BA_OFS_PORTMETA + (size_t)port * UW2_BA_PORTMETA_SIZE +
                         UW2_BA_PORTMETA_SUPPORT + nation];
}

int uw2_ba_love_waitress(const uint8_t *image, size_t image_size, unsigned port,
                         char *name, size_t cap, unsigned *favor)
{
    const size_t base = (size_t)UW2_BA_DS_OFFSET + 0x29CAu;
    unsigned i;

    if (name != NULL && cap > 0u) {
        name[0] = '\0';
    }
    if (favor != NULL) {
        *favor = 0u;
    }
    if (image == NULL || base + 30u * 0x10u > image_size) {
        return 0;
    }
    for (i = 0u; i < 30u; i++) {
        const uint8_t *rec = image + base + (size_t)i * 0x10u;

        if ((unsigned)rec[0x0Bu] != (port & 0xFFu)) {
            continue;
        }
        if ((rec[0x0Fu] & 0x08u) == 0u) {
            continue;
        }
        if ((rec[0x0Fu] & 0x40u) != 0u) {
            continue;                      /* Carlotta — skip */
        }
        if (name != NULL && cap > 0u) {
            size_t k = 0u;

            while (k + 1u < cap && k < 11u && rec[k] != 0u) {
                name[k] = (char)rec[k];
                k++;
            }
            name[k] = '\0';
        }
        if (favor != NULL) {
            *favor = (unsigned)rec[0x0Cu];
        }
        return 1;
    }
    return 0;
}

int uw2_ba_capital_nation(const uint8_t *slot, unsigned port)
{
    unsigned n;

    if (slot == NULL) {
        return -1;
    }
    for (n = 0u; n < 6u; n++) {
        const uint8_t *rec = slot + 0x04D6u + (size_t)n * 0x20u;

        if ((unsigned)rec[0x0Au] == (port & 0xFFu)) {
            return (int)n;
        }
    }
    return -1;
}

const char *uw2_ba_port_name(const uint8_t *slot, unsigned port)
{
    if (slot == NULL) {
        return NULL;
    }
    return (const char *)(slot + 0x4F40u + (size_t)port * 20u + 4u);
}

unsigned uw2_ba_country_byte(const uint8_t *slot, unsigned nation,
                             unsigned off)
{
    if (slot == NULL || nation >= 6u) {
        return 0u;
    }
    return (unsigned)slot[UW2_BA_OFS_COUNTRY +
                         (size_t)nation * UW2_BA_COUNTRY_SIZE + off];
}

unsigned uw2_ba_country_word(const uint8_t *slot, unsigned nation,
                             unsigned off)
{
    if (slot == NULL || nation >= 6u) {
        return 0u;
    }
    return (unsigned)rd16(slot + UW2_BA_OFS_COUNTRY +
                          (size_t)nation * UW2_BA_COUNTRY_SIZE + off);
}

/* Market/Shipyard Invest: port support (0x254A5 for Market with division by
 * word Economy +0, 0x2D09F for Shipyard with division by word Industry +4).
 * The hero's nation gets min(100 − own support, sum/E); a pirate gets nothing
 * for itself; then gain is subtracted equally from the other non-zero supports. */
static void ba_invest_support(uint8_t *slot, unsigned hero, unsigned port,
                              uint32_t amount, unsigned econ_off)
{
    const size_t meta = (size_t)UW2_BA_OFS_PORTMETA +
                        (size_t)port * UW2_BA_PORTMETA_SIZE;
    uint8_t *sup;
    unsigned nation;
    unsigned e;
    unsigned gain = 0u;
    unsigned others = 0u;
    unsigned per = 0u;
    unsigned rem = 0u;
    unsigned i;

    if (slot == NULL || port >= 100u) {
        return;
    }
    sup = slot + meta + UW2_BA_PORTMETA_SUPPORT;
    nation = (unsigned)(slot[UW2_BA_OFS_SAILOR +
                             (size_t)hero * UW2_BA_SAILOR_SIZE + 0x29u] & 0x0Fu);
    e = (unsigned)rd16(slot + meta + econ_off);
    if (e == 0u) {
        return;                              /* in the game it would be div 0 */
    }
    if (nation != 6u) {
        const unsigned cur = (unsigned)sup[nation];
        const unsigned q = (unsigned)((amount / e) & 0xFFFFu);
        const unsigned room = (cur < 100u) ? (100u - cur) : 0u;

        gain = (q < room) ? q : room;
        sup[nation] = (uint8_t)(cur + gain);
    } else {
        const unsigned q = (unsigned)((amount / e) & 0xFFFFu);

        gain = (q < 100u) ? q : 100u;
    }
    for (i = 0u; i < 6u; i++) {
        if (i != nation && sup[i] != 0u) {
            others++;
        }
    }
    if (others != 0u) {
        per = gain / others;
        rem = gain % others;
    }
    for (i = 0u; i < 6u; i++) {
        if (i == nation || sup[i] == 0u) {
            continue;
        }
        if (per <= (unsigned)sup[i]) {
            sup[i] = (uint8_t)(sup[i] - per);
        } else {
            rem += per - (unsigned)sup[i];
            sup[i] = 0u;
        }
    }
    while (rem != 0u) {
        int progressed = 0;

        for (i = 0u; i < 6u && rem != 0u; i++) {
            if (i != nation && sup[i] != 0u) {
                sup[i]--;
                rem--;
                progressed = 1;
            }
        }
        if (!progressed) {
            break;
        }
    }
}

/* 0x2D1C3: cache of the port owner — the nation with support ≥ 75 (the last
 * in order), record [port+0x13] = (byte & 0xF8) | nation; an owner change
 * hits fame (reputation with the old one −min(5, current), coming to one's own nation:
 * trade fame += min(50000 − trade, Economy + Industry), reputation +5 ≤ 200). */
static void ba_invest_controller(uint8_t *slot, unsigned hero, unsigned port)
{
    uint8_t *portrec;
    const uint8_t *meta;
    uint8_t *fame;
    unsigned old;
    unsigned nw = 6u;
    unsigned hero_nat;
    unsigned i;

    if (slot == NULL || port >= 100u) {
        return;
    }
    portrec = slot + 0x4F40u + (size_t)port * 20u;
    meta = slot + UW2_BA_OFS_PORTMETA + (size_t)port * UW2_BA_PORTMETA_SIZE;
    fame = slot + UW2_BA_OFS_FAME + (size_t)hero * UW2_BA_FAME_SIZE;
    old = (unsigned)(portrec[0x13] & 7u);
    hero_nat = (unsigned)(slot[UW2_BA_OFS_SAILOR +
                                (size_t)hero * UW2_BA_SAILOR_SIZE + 0x29u] &
                          0x0Fu);
    for (i = 0u; i < 6u; i++) {
        if (meta[UW2_BA_PORTMETA_SUPPORT + i] >= 0x4Bu) {
            nw = i;
        }
    }
    portrec[0x13] = (uint8_t)((portrec[0x13] & 0xF8u) | nw);
    if (old != 6u && nw != old && hero_nat == old) {
        const unsigned r = (unsigned)fame[UW2_BA_FAME_NATION + old];
        const unsigned dec = (r < 5u) ? r : 5u;

        fame[UW2_BA_FAME_NATION + old] = (uint8_t)(r - dec);
    }
    if (old != hero_nat && nw == hero_nat) {
        const unsigned trade = (unsigned)rd16(fame);

        if (trade < UW2_BA_INVEST_MAX) {
            const unsigned econ = (unsigned)rd16(meta + 0x00u);
            const unsigned ind = (unsigned)rd16(meta + 0x04u);
            const unsigned room = UW2_BA_INVEST_MAX - trade;
            const unsigned add =
                (econ + ind < room) ? (econ + ind) : room;

            wr16(slot + UW2_BA_OFS_FAME +
                     (size_t)hero * UW2_BA_FAME_SIZE,
                 (uint16_t)(trade + add));
        }
        {
            unsigned r = (unsigned)fame[UW2_BA_FAME_NATION + hero_nat] + 5u;

            if (r > 200u) {
                r = 200u;
            }
            fame[UW2_BA_FAME_NATION + hero_nat] = (uint8_t)r;
        }
    }
}

/* Fame table for the next rank (`DS:0xB94A`, 10 words):
 * 500, 2000, 4500, 8000, 12500, 18000, 24500, 32000, 40000, 63332. */
static unsigned ba_title_need(const uw2_ba_ctx *c, unsigned rank)
{
    size_t at;

    if (c == NULL || c->image == NULL) {
        return 0u;
    }
    if (rank >= UW2_BA_TITLE_RANKS) {
        rank = UW2_BA_TITLE_RANKS - 1u;
    }
    at = (size_t)UW2_BA_DS_OFFSET + (size_t)UW2_BA_DS_TITLE_TABLE +
         (size_t)rank * 2u;
    if (at + 2u > c->image_size) {
        return 0u;
    }
    return (unsigned)c->image[at] | ((unsigned)c->image[at + 1u] << 8);
}

/* How much experience is missing (`0xFC4:0xBBBC`): 30·min(18, level)² − experience
 * (word) — the result is in 16-bit ax, as in the code. */
static long ba_skill_need(const uint8_t *slot, unsigned hero, unsigned level_off,
                          unsigned xp_off)
{
    unsigned level;
    uint16_t need16;
    uint16_t xp;

    level = (unsigned)slot[UW2_BA_OFS_SAILOR +
                           (size_t)hero * UW2_BA_SAILOR_SIZE + level_off];
    if (level > 18u) {
        level = 18u;
    }
    need16 = (uint16_t)(30u * level * level);
    xp = rd16(slot + UW2_BA_OFS_SAILOR + (size_t)hero * UW2_BA_SAILOR_SIZE +
              xp_off);
    return (long)(int16_t)(uint16_t)(need16 - xp);
}

/* ------------------------------------------------------------- PRNG ----- */

uint32_t uw2_ba_random(uint32_t *rng, unsigned bound)
{
    uint32_t seed;
    uint32_t value;

    if (rng == NULL || bound == 0u) {
        return 0u;
    }
    seed = *rng * 0x41C64E6Du + 0x3039u;
    *rng = seed;
    value = (seed >> 16) & 0x7FFFu;
    return value % bound;
}

/* ---------------------------------------------------------- text ------- */

typedef struct {
    const char *s;
    long v;
} ba_arg;

/* Remove the speaker tag `|Name|\n`. */
static const char *ba_skip_speaker(const char *s)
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

/* Substitution of `%s`, `%ld`, `%d`, `%%` (like the game formatter). */
static void ba_format(const char *tpl, const ba_arg *args, unsigned nargs,
                      char *out, size_t cap)
{
    size_t o = 0;
    unsigned a = 0;
    const char *p;

    if (out == NULL || cap == 0u) {
        return;
    }
    out[0] = '\0';
    if (tpl == NULL) {
        return;
    }
    p = ba_skip_speaker(tpl);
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
        if ((p[0] == '%' && p[1] == 'd') ||
            (p[0] == '%' && p[1] == 'l' && p[2] == 'd')) {
            char nb[32];
            long v = (a < nargs) ? args[a].v : 0;

            a++;
            (void)snprintf(nb, sizeof nb, "%ld", v);
            for (const char *q = nb; *q != '\0' && o + 1u < cap; q++) {
                out[o++] = *q;
            }
            p += (p[1] == 'l') ? 3 : 2;
            continue;
        }
        out[o++] = *p++;
    }
    out[o] = '\0';
}

/* Show message `num` (with arguments) using step `kind`. */
static void ba_show(uw2_ba_state *st, const uw2_ba_ctx *c, unsigned num,
                    int kind, const ba_arg *args, unsigned nargs)
{
    const char *tpl = NULL;

    if (c != NULL) {
        if (num >= 1000u) {
            tpl = (c->msg2 != NULL) ? uw2_text_at(c->msg2, num - 1000u, 0)
                                    : NULL;
        } else if (c->msg != NULL) {
            tpl = uw2_text_at(c->msg, num, 0);
        }
    }
    st->msg = num;
    st->kind = kind;
    ba_format(tpl, args, nargs, st->text, sizeof st->text);
}

static void ba_arg_num(ba_arg *a, long v)
{
    a->s = NULL;
    a->v = v;
}

static void ba_arg_str(ba_arg *a, const char *s)
{
    a->s = s;
    a->v = 0;
}

static unsigned ba_church_off(const uw2_ba_ctx *c)
{
    return (c != NULL && c->mosque != 0u) ? UW2_BA_MSG_MOSQUE_OFFSET : 0u;
}

/* --- market (doc-first [D]): proxy between bldact and uw2_market ------------ */

static int ba_mk_env(uw2_mk_env *e, const uw2_ba_ctx *c)
{
    memset(e, 0, sizeof *e);
    if (c == NULL || c->slot == NULL || c->data1_015 == NULL) {
        return 0;
    }
    e->slot = c->slot;
    e->hero = c->hero;
    e->port = c->port;
    e->port_nation = c->port_nation;
    e->image = c->image;
    e->image_size = c->image_size;
    e->data1_015 = c->data1_015;
    e->data1_015_size = c->data1_015_size;
    e->msg = c->msg;
    e->msg2 = c->msg2;
    return 1;
}

/* Transfer the visible fields of the market step into the shared action state. */
static void ba_mk_sync(uw2_ba_state *st)
{
    const uw2_mk_state *m = &st->mk;

    if (!m->active) {
        st->active = 0;
        st->kind = UW2_BA_KIND_NONE;
        st->list_labeled = 0;
        return;
    }
    st->active = 1;
    st->msg = m->msg;
    memcpy(st->text, m->text, sizeof st->text);
    st->input_max = m->input_max;
    st->list_labeled = 0;
    switch (m->kind) {
    case UW2_MK_KIND_MSG:
        st->kind = UW2_BA_KIND_MSG;
        break;
    case UW2_MK_KIND_NUM:
        st->kind = UW2_BA_KIND_NUM;
        break;
    case UW2_MK_KIND_VIEW:
        st->kind = UW2_BA_KIND_VIEW;
        st->view = UW2_BA_VIEW_MARKET;
        break;
    case UW2_MK_KIND_YN:
        st->kind = UW2_BA_KIND_YN;
        break;
    case UW2_MK_KIND_LIST:
        st->kind = UW2_BA_KIND_LIST;
        st->list_type = m->list_type;
        st->list_count = m->list_count;
        st->list_cursor = m->list_cursor;
        st->list_scroll = m->list_scroll;
        st->list_labeled = 1;
        for (unsigned i = 0u; i < m->list_count &&
                               i < UW2_MK_MAX_LABELS &&
                               i < UW2_BA_LIST_LABELS; i++) {
            memcpy(st->list_labels[i], m->list_labels[i],
                   UW2_BA_LIST_LABEL);
        }
        break;
    default:
        st->kind = UW2_BA_KIND_NONE;
        break;
    }
}

/* --- Pub (doc-first [D]): proxy to uw2_pub ------------------------------ */

static int ba_pb_env(uw2_pb_env *e, const uw2_ba_ctx *c, uw2_ba_state *st)
{
    memset(e, 0, sizeof *e);
    if (c == NULL || c->slot == NULL || st == NULL) {
        return 0;
    }
    e->slot = c->slot;
    e->hero = c->hero;
    e->port = c->port;
    e->image = c->image;
    e->image_size = c->image_size;
    e->msg = c->msg;
    e->msg2 = c->msg2;
    e->menubank = c->menubank;
    e->rng = c->rng;
    e->visit = &st->pb_visit;
    return 1;
}

static void ba_pb_sync(uw2_ba_state *st)
{
    const uw2_pb_state *m = &st->pb;
    unsigned i;

    if (!m->active) {
        st->active = 0;
        st->kind = UW2_BA_KIND_NONE;
        st->list_labeled = 0;
        return;
    }
    st->active = 1;
    st->msg = m->msg;
    memcpy(st->text, m->text, sizeof st->text);
    st->input_max = m->input_max;
    st->list_labeled = 0;
    switch (m->kind) {
    case UW2_PB_KIND_MSG:
        st->kind = UW2_BA_KIND_MSG;
        break;
    case UW2_PB_KIND_NUM:
        st->kind = UW2_BA_KIND_NUM;
        break;
    case UW2_PB_KIND_VIEW:
        st->kind = UW2_BA_KIND_VIEW;
        break;
    case UW2_PB_KIND_YN:
        st->kind = UW2_BA_KIND_YN;
        break;
    case UW2_PB_KIND_LIST:
        st->kind = UW2_BA_KIND_LIST;
        st->list_type = m->list_type;
        st->list_count = m->list_count;
        st->list_cursor = m->list_cursor;
        st->list_scroll = m->list_scroll;
        st->list_labeled = 1;
        for (i = 0u; i < m->list_count && i < UW2_PB_MAX_LABELS &&
                     i < UW2_BA_LIST_LABELS; i++) {
            memcpy(st->list_labels[i], m->list_labels[i],
                   UW2_BA_LIST_LABEL);
        }
        break;
    case UW2_PB_KIND_CHOICE:
        st->kind = UW2_BA_KIND_CHOICE;
        st->choice_kind = m->choice_order ? UW2_BA_CHOICE_ORDER
                                          : UW2_BA_CHOICE_MENU;
        st->choice_record = m->choice_record;
        st->choice_items = m->choice_items;
        st->choice_mask = m->choice_mask;
        st->choice_epoch = m->choice_epoch;
        break;
    default:
        st->kind = UW2_BA_KIND_NONE;
        break;
    }
}

/* --- Shipyard (doc-first [D]): proxy to uw2_shipyard --------------------- */

static int ba_sy_env(uw2_sy_env *e, const uw2_ba_ctx *c)
{
    memset(e, 0, sizeof *e);
    if (c == NULL || c->slot == NULL) {
        return 0;
    }
    e->slot = c->slot;
    e->hero = c->hero;
    e->port = c->port;
    e->image = c->image;
    e->image_size = c->image_size;
    e->msg = c->msg;
    e->msg2 = c->msg2;
    e->menubank = c->menubank;
    e->rng = c->rng;
    return 1;
}

static void ba_sy_sync(uw2_ba_state *st)
{
    const uw2_sy_state *m = &st->sy;
    unsigned i;

    if (!m->active) {
        st->active = 0;
        st->kind = UW2_BA_KIND_NONE;
        st->list_labeled = 0;
        return;
    }
    st->active = 1;
    st->msg = m->msg;
    memcpy(st->text, m->text, sizeof st->text);
    st->input_max = m->input_max;
    st->list_labeled = 0;
    switch (m->kind) {
    case UW2_SY_KIND_MSG:
        st->kind = UW2_BA_KIND_MSG;
        break;
    case UW2_SY_KIND_NUM:
        st->kind = UW2_BA_KIND_NUM;
        break;
    case UW2_SY_KIND_VIEW:
        st->kind = UW2_BA_KIND_VIEW;
        break;
    case UW2_SY_KIND_YN:
        st->kind = UW2_BA_KIND_YN;
        break;
    case UW2_SY_KIND_LIST:
        st->kind = UW2_BA_KIND_LIST;
        st->list_type = m->list_type;
        st->list_count = m->list_count;
        st->list_cursor = m->list_cursor;
        st->list_scroll = m->list_scroll;
        st->list_labeled = 1;
        for (i = 0u; i < m->list_count && i < UW2_SY_MAX_LABELS &&
                     i < UW2_BA_LIST_LABELS; i++) {
            memcpy(st->list_labels[i], m->list_labels[i],
                   UW2_BA_LIST_LABEL);
        }
        break;
    case UW2_SY_KIND_CHOICE:
        st->kind = UW2_BA_KIND_CHOICE;
        st->choice_kind = UW2_BA_CHOICE_LABELS;
        st->choice_record = 0u;
        st->choice_items = m->choice_items;
        st->choice_mask = 0u;
        st->choice_epoch = m->choice_epoch;
        for (i = 0u; i < m->choice_items && i < UW2_SY_MAX_LABELS &&
                     i < UW2_BA_LIST_LABELS; i++) {
            memcpy(st->list_labels[i], m->list_labels[i],
                   UW2_BA_LIST_LABEL);
        }
        break;
    case UW2_SY_KIND_TEXT:
        st->kind = UW2_BA_KIND_TEXT;
        memcpy(st->text_input, m->text_input, sizeof st->text_input);
        st->text_max = m->text_max;
        (void)snprintf(st->text, sizeof st->text, "%.*s\n%.*s_",
                       (int)(sizeof st->text - sizeof st->text_input - 2u),
                       m->text,
                       (int)sizeof st->text_input - 1, m->text_input);
        break;
    default:
        st->kind = UW2_BA_KIND_NONE;
        break;
    }
}

/* --- Harbor (doc-first [D]): proxy to uw2_harbor ------------------------ */

static int ba_hb_env(uw2_hb_env *e, const uw2_ba_ctx *c)
{
    memset(e, 0, sizeof *e);
    if (c == NULL || c->slot == NULL) {
        return 0;
    }
    e->slot = c->slot;
    e->hero = c->hero;
    e->port = c->port;
    e->image = c->image;
    e->image_size = c->image_size;
    e->msg = c->msg;
    e->msg2 = c->msg2;
    e->menubank = c->menubank;
    e->rng = c->rng;
    return 1;
}

static void ba_hb_sync(uw2_ba_state *st)
{
    const uw2_hb_state *m = &st->hb;
    unsigned i;

    if (!m->active) {
        st->active = 0;
        st->kind = UW2_BA_KIND_NONE;
        st->list_labeled = 0;
        return;
    }
    st->active = 1;
    st->msg = m->msg;
    memcpy(st->text, m->text, sizeof st->text);
    st->input_max = m->input_max;
    st->list_labeled = 0;
    switch (m->kind) {
    case UW2_HB_KIND_MSG:
        st->kind = UW2_BA_KIND_MSG;
        break;
    case UW2_HB_KIND_NUM:
        st->kind = UW2_BA_KIND_NUM;
        break;
    case UW2_HB_KIND_VIEW:
        st->kind = UW2_BA_KIND_VIEW;
        break;
    case UW2_HB_KIND_YN:
        st->kind = UW2_BA_KIND_YN;
        break;
    case UW2_HB_KIND_LIST:
        st->kind = UW2_BA_KIND_LIST;
        st->list_type = m->list_type;
        st->list_count = m->list_count;
        st->list_cursor = m->list_cursor;
        st->list_scroll = m->list_scroll;
        st->list_labeled = 1;
        for (i = 0u; i < m->list_count && i < UW2_HB_MAX_LABELS &&
                     i < UW2_BA_LIST_LABELS; i++) {
            memcpy(st->list_labels[i], m->list_labels[i],
                   UW2_BA_LIST_LABEL);
        }
        break;
    case UW2_HB_KIND_CHOICE:
        st->kind = UW2_BA_KIND_CHOICE;
        st->choice_kind = UW2_BA_CHOICE_LABELS;
        st->choice_record = 0u;
        st->choice_items = m->choice_items;
        st->choice_mask = 0u;
        st->choice_epoch = m->choice_epoch;
        for (i = 0u; i < m->choice_items && i < UW2_HB_MAX_LABELS &&
                     i < UW2_BA_LIST_LABELS; i++) {
            memcpy(st->list_labels[i], m->list_labels[i],
                   UW2_BA_LIST_LABEL);
        }
        break;
    default:
        st->kind = UW2_BA_KIND_NONE;
        break;
    }
}

/* --- Item Shop (doc-first [D]): proxy to uw2_itemshop ------------------ */

static int ba_is_env(uw2_is_env *e, const uw2_ba_ctx *c)
{
    memset(e, 0, sizeof *e);
    if (c == NULL || c->slot == NULL) {
        return 0;
    }
    e->slot = c->slot;
    e->hero = c->hero;
    e->port = c->port;
    e->tick = c->tick;
    e->msg = c->msg;
    e->msg2 = c->msg2;
    e->rng = c->rng;
    return 1;
}

static void ba_is_sync(uw2_ba_state *st)
{
    const uw2_is_state *m = &st->is;
    unsigned i;

    if (!m->active) {
        st->active = 0;
        st->kind = UW2_BA_KIND_NONE;
        st->list_labeled = 0;
        return;
    }
    st->active = 1;
    st->msg = m->msg;
    memcpy(st->text, m->text, sizeof st->text);
    st->input_max = 0u;
    st->list_labeled = 0;
    switch (m->kind) {
    case UW2_IS_KIND_MSG:
        st->kind = UW2_BA_KIND_MSG;
        break;
    case UW2_IS_KIND_YN:
        st->kind = UW2_BA_KIND_YN;
        break;
    case UW2_IS_KIND_LIST:
        st->kind = UW2_BA_KIND_LIST;
        st->list_type = m->list_type;
        st->list_count = m->list_count;
        st->list_cursor = m->list_cursor;
        st->list_scroll = m->list_scroll;
        st->list_labeled = 1;
        for (i = 0u; i < m->list_count && i < UW2_IS_MAX_LABELS &&
                     i < UW2_BA_LIST_LABELS; i++) {
            memset(st->list_labels[i], 0, UW2_BA_LIST_LABEL);
            memcpy(st->list_labels[i], m->list_labels[i], UW2_IS_LABEL);
            st->list_ids[i] = (uint8_t)m->list_ids[i];
        }
        break;
    default:
        st->kind = UW2_BA_KIND_NONE;
        break;
    }
}

void uw2_ba_reset(uw2_ba_state *st)
{
    if (st == NULL) {
        return;
    }
    memset(st, 0, sizeof *st);
}

/* ------------------------------------------------- entry check ------ */

int uw2_ba_entry_check(const uw2_ba_ctx *c, unsigned *msg)
{
    unsigned b;
    unsigned nat;
    unsigned fame;

    if (msg != NULL) {
        *msg = 0u;
    }
    if (c == NULL || c->slot == NULL || c->rng == NULL) {
        return UW2_BA_ENTRY_NONE;
    }
    b = c->building;
    /* `0x1B48E`..`0x1B4A0`: Harbor 3, Palace 5, NPC 7, Church 10 — skip. */
    if (b == 3u || b == 5u || b == 7u || b == 10u) {
        return UW2_BA_ENTRY_NONE;
    }
    nat = c->port_nation & 7u;
    /* `0x1B4A2`: port nation 6 (pirates) — skip. */
    if (nat == 6u) {
        return UW2_BA_ENTRY_NONE;
    }
    fame = uw2_ba_fame_nation(c->slot, c->hero, nat);
    /* `0x1B4AA`: fame[+6+nation] >= 0x50 — handler immediately. */
    if (fame >= 0x50u) {
        return UW2_BA_ENTRY_NONE;
    }
    if (uw2_ba_random(c->rng, 3u) != 0u) {
        if (msg != NULL) {
            *msg = UW2_BA_MSG_ENTRY_WARN;
        }
        return UW2_BA_ENTRY_WARN;
    }
    {
        const unsigned r = uw2_ba_random(c->rng, 100u);

        /* `0x1B4CE..0x1B4D3`: cx = fame + 0x14; jae (cx >= r) — 838. */
        if (fame + 0x14u >= r) {
            if (msg != NULL) {
                *msg = UW2_BA_MSG_ENTRY_WARN;
            }
            return UW2_BA_ENTRY_WARN;
        }
    }
    if (msg != NULL) {
        *msg = UW2_BA_MSG_ENTRY_BRAWL;
    }
    return UW2_BA_ENTRY_BRAWL;
}

int uw2_ba_entry_begin(uw2_ba_state *st, const uw2_ba_ctx *c, int result)
{
    if (st == NULL || c == NULL) {
        return 0;
    }
    uw2_ba_reset(st);
    if (result == UW2_BA_ENTRY_WARN) {
        ba_arg a;
        const char *n = uw2_ba_nation_name(c->image, c->image_size,
                                           c->port_nation & 7u);

        ba_arg_str(&a, (n != NULL) ? n : "");
        ba_show(st, c, UW2_BA_MSG_ENTRY_WARN, UW2_BA_KIND_MSG, &a, 1u);
        st->mode = UW2_BA_MODE_ENTRY;
        st->step = 1;
        st->active = 1;
        return 1;
    }
    if (result == UW2_BA_ENTRY_BRAWL) {
        ba_show(st, c, UW2_BA_MSG_ENTRY_BRAWL, UW2_BA_KIND_MSG, NULL, 0u);
        st->mode = UW2_BA_MODE_ENTRY;
        st->step = 10;
        st->active = 1;
        return 1;
    }
    return 0;
}

/* ------------------------------------------------------ menu items ---- */

/* Pointer word from the DS table (word = DS offset of the string). */
static const char *ba_table_name(const uint8_t *image, size_t image_size,
                                 unsigned table_ds, unsigned idx,
                                 unsigned count)
{
    size_t base;
    unsigned ptr;

    if (image == NULL || idx >= count) {
        return NULL;
    }
    base = (size_t)UW2_BA_DS_OFFSET + (size_t)table_ds + (size_t)idx * 2u;
    if (base + 2u > image_size) {
        return NULL;
    }
    ptr = (unsigned)image[base] | ((unsigned)image[base + 1u] << 8);
    if ((size_t)UW2_BA_DS_OFFSET + (size_t)ptr + 1u >= image_size) {
        return NULL;
    }
    return (const char *)(image + UW2_BA_DS_OFFSET + (size_t)ptr);
}

/* Gathering sailors for Lodge (`0xFC4:0x3061` + filter `0xFC4:0x314C`): status
 * 0x20, not a hero; the hero's port / the hero's fleet / captain of another fleet (<70,
 * byte +0x29 & 0x10, position = port word +0/+2); Lodge — personality
 * +0x27 & 0x10 == 0. `base_out` — the count before filtering (for messages 67/68). */
static unsigned ba_gossip_collect(const uint8_t *slot, unsigned hero,
                                  unsigned port, uint8_t *lodge,
                                  unsigned *base_out)
{
    unsigned base = 0u;
    unsigned n = 0u;
    unsigned hero_fleet;
    const uint8_t *portrec;

    if (base_out != NULL) {
        *base_out = 0u;
    }
    if (slot == NULL || hero >= 6u || port >= 100u) {
        return 0u;
    }
    hero_fleet = (unsigned)slot[UW2_BA_OFS_SAILOR +
                                (size_t)hero * UW2_BA_SAILOR_SIZE +
                                UW2_BA_SAILOR_FLEET];
    portrec = slot + 0x4F40u + (size_t)port * 20u;
    for (unsigned id = 0u; id < UW2_BA_SAILOR_COUNT; id++) {
        const uint8_t *sa = slot + UW2_BA_OFS_SAILOR +
                            (size_t)id * UW2_BA_SAILOR_SIZE;
        int keep = 0;

        if (id == hero || (sa[UW2_BA_SAILOR_STATUS] & 0x20u) == 0u) {
            continue;
        }
        if ((unsigned)sa[UW2_BA_SAILOR_PORT] == port ||
            (unsigned)sa[UW2_BA_SAILOR_FLEET] == hero_fleet) {
            keep = 1;
        } else if ((unsigned)sa[UW2_BA_SAILOR_FLEET] <
                   UW2_BA_FLEET_LAST_PIRATE) {
            const uint8_t *fr =
                slot + 0x1DE0u +
                (size_t)sa[UW2_BA_SAILOR_FLEET] * 0x85u;

            if ((fr[0x29] & 0x10u) != 0u &&
                rd16(fr) == rd16(portrec) &&
                rd16(fr + 2u) == rd16(portrec + 2u)) {
                keep = 1;
            }
        }
        if (!keep) {
            continue;
        }
        base++;
        if ((sa[UW2_BA_SAILOR_PERS] & 0x10u) == 0u) {
            lodge[n++] = (uint8_t)id;
        }
    }
    if (base_out != NULL) {
        *base_out = base;
    }
    return n;
}

/* Build and show the Gossip list or messages 67/68 (no sailors). */
static int ba_gossip_to_list(uw2_ba_state *st, const uw2_ba_ctx *c)
{
    unsigned base = 0u;
    const unsigned n =
        ba_gossip_collect(c->slot, c->hero, c->port, st->list_ids, &base);

    if (n == 0u) {
        ba_show(st, c, (base != 0u) ? UW2_BA_MSG_GOSSIP_PUB
                                    : UW2_BA_MSG_GOSSIP_NOBODY,
                UW2_BA_KIND_MSG, NULL, 0u);
        st->step = 10;
        return UW2_BA_OUT_STILL;
    }
    st->list_count = n;
    st->list_type = UW2_BA_LIST_TYPE_GOSSIP;
    st->list_action = UW2_BA_LIST_ACTION_GOSSIP;
    st->list_cursor = 0u;
    st->list_scroll = 0u;
    st->kind = UW2_BA_KIND_LIST;
    st->msg = 0u;
    st->text[0] = '\0';
    st->step = 100;
    return UW2_BA_OUT_STILL;
}

/* Meet in Gossip: Pub patron Gossip `0x26C83` (normal branch, without story
 * hooks [0xEE2]): p = min(99, port+random(8)) − min(random(4), p). */
static int ba_gossip_meet(uw2_ba_state *st, const uw2_ba_ctx *c)
{
    unsigned p = (unsigned)c->port + uw2_ba_random(c->rng, 8u);
    unsigned sub;

    if (p > 99u) {
        p = 99u;
    }
    sub = uw2_ba_random(c->rng, 4u);
    if (sub > p) {
        sub = p;
    }
    p -= sub;
    if (p == (unsigned)c->port) {
        const unsigned drink = (unsigned)c->slot[
            UW2_BA_OFS_PORTMETA + (size_t)c->port * UW2_BA_PORTMETA_SIZE +
            0x24u];
        const char *dn = ba_table_name(c->image, c->image_size,
                                       UW2_BA_DS_DRINKS, drink,
                                       UW2_BA_DS_DRINKS_N);
        ba_arg a;

        ba_arg_str(&a, (dn != NULL) ? dn : "");
        ba_show(st, c, UW2_BA_MSG_MEET_DRINK, UW2_BA_KIND_MSG, &a, 1u);
    } else {
        const uint8_t *who = NULL;

        for (unsigned id = 0u; id < UW2_BA_SAILOR_COUNT; id++) {
            const uint8_t *sa = c->slot + UW2_BA_OFS_SAILOR +
                                (size_t)id * UW2_BA_SAILOR_SIZE;

            if ((unsigned)sa[UW2_BA_SAILOR_PORT] == p &&
                (sa[UW2_BA_SAILOR_STATUS] & 0x20u) != 0u) {
                who = sa;
                break;
            }
        }
        {
            const char *pn =
                (p < 100u) ? uw2_ba_port_name(c->slot, p) : NULL;

            if (who != NULL) {
                ba_arg args[2];

                ba_arg_str(&args[0], (const char *)(who + 9));
                ba_arg_str(&args[1], (pn != NULL) ? pn : "");
                ba_show(st, c, UW2_BA_MSG_MEET_SAILOR, UW2_BA_KIND_MSG, args,
                        2u);
            } else {
                ba_arg a;

                ba_arg_str(&a, (pn != NULL) ? pn : "");
                ba_show(st, c, UW2_BA_MSG_MEET_NONE, UW2_BA_KIND_MSG, &a, 1u);
            }
        }
    }
    st->step = 105;
    return UW2_BA_OUT_STILL;
}

/* Palace -> Defect (`0x3051D`): switch the protagonist's affiliation, move
 * the home port, clear the new nation's pending royal aid and update
 * Friendship.  The original message sequence (458, YES/NO, 459/460) is
 * handled by the item state machine. */
static void ba_palace_defect_apply(const uw2_ba_ctx *c)
{
    uint8_t *slot;
    uint8_t *sailor;
    uint8_t *fame;
    uint8_t *country;
    unsigned hero;
    unsigned old_nation;
    unsigned new_nation;
    unsigned fleet_id;

    if (c == NULL || c->slot == NULL || c->hero >= UW2_BA_SAILOR_COUNT) {
        return;
    }
    slot = (uint8_t *)c->slot;
    hero = c->hero;
    new_nation = c->port_nation & 7u;
    if (new_nation >= UW2_BA_NATION_N) {
        return;
    }
    sailor = slot + UW2_BA_OFS_SAILOR +
             (size_t)hero * UW2_BA_SAILOR_SIZE;
    old_nation = sailor[UW2_BA_SAILOR_STATUS] & 0x07u;

    country = slot + UW2_BA_OFS_COUNTRY +
              (size_t)new_nation * UW2_BA_COUNTRY_SIZE;
    if (country[UW2_BA_COUNTRY_TARGET] == 7u) {
        country[UW2_BA_COUNTRY_TARGET] = 6u;
    }
    country[UW2_BA_COUNTRY_AID] = 0u;
    country[UW2_BA_COUNTRY_AID + 1u] = 0u;
    country[UW2_BA_COUNTRY_AID + 2u] = 0u;

    fleet_id = sailor[UW2_BA_SAILOR_FLEET];
    if (fleet_id < UW2_BA_FLEET_COUNT) {
        uint8_t *fleet = slot + UW2_BA_OFS_FLEETS +
                         (size_t)fleet_id * UW2_BA_FLEET_SIZE;

        fleet[UW2_BA_FLEET_HOME] = (uint8_t)c->port;
    }

    fame = slot + UW2_BA_OFS_FAME + (size_t)hero * UW2_BA_FAME_SIZE;
    if (old_nation < 7u) {
        uint8_t *oldf = fame + UW2_BA_FAME_NATION + old_nation;

        if (*oldf >= 30u) {
            *oldf = (uint8_t)(*oldf - 30u);
        }
    }
    {
        uint8_t *newf = fame + UW2_BA_FAME_NATION + new_nation;
        unsigned v = (unsigned)*newf + 10u;

        if (v > 200u) {
            v = 200u;
        }
        if (v < 100u) {
            v = 100u;
        }
        *newf = (uint8_t)v;
    }
    sailor[UW2_BA_SAILOR_STATUS] =
        (uint8_t)((sailor[UW2_BA_SAILOR_STATUS] & 0xF0u) |
                  (new_nation & 0x07u));
}

int uw2_ba_item_begin(uw2_ba_state *st, uw2_ba_ctx *c, unsigned item)
{
    uw2_pb_visit visit;

    if (st == NULL || c == NULL || c->slot == NULL) {
        return 0;
    }
    visit = st->pb_visit;                 /* the Pub visit persists between commands */
    uw2_ba_reset(st);
    st->pb_visit = visit;

    if (c->building == 0u &&
        (item == UW2_MK_CMD_BUY || item == UW2_MK_CMD_SELL ||
         item == UW2_MK_CMD_RATE)) {          /* Market Buy/Sell/Rate [D] */
        uw2_mk_env e;

        if (!ba_mk_env(&e, c)) {
            return 0;
        }
        st->mode = UW2_BA_MODE_ITEM;
        st->item = item;
        st->active = 1;
        if (uw2_mk_begin(&st->mk, &e, item) == UW2_MK_OUT_DONE) {
            st->msg = st->mk.msg;
            memcpy(st->text, st->mk.text, sizeof st->text);
            st->active = 0;
            st->mode = UW2_BA_MODE_NONE;
            st->kind = UW2_BA_KIND_NONE;
            return 1;
        }
        ba_mk_sync(st);
        return 1;
    }

    if (c->building == 1u &&
        (item == UW2_PB_CMD_RECRUIT || item == UW2_PB_CMD_DISMISS ||
         item == UW2_PB_CMD_TREAT || item == UW2_PB_CMD_MEET ||
         item == UW2_PB_CMD_WAITRESS)) {
        uw2_pb_env e;                     /* Pub [D] */

        if (!ba_pb_env(&e, c, st)) {
            return 0;
        }
        st->mode = UW2_BA_MODE_ITEM;
        st->item = item;
        st->active = 1;
        if (uw2_pb_begin(&st->pb, &e, item) == UW2_PB_OUT_DONE) {
            st->msg = st->pb.msg;
            memcpy(st->text, st->pb.text, sizeof st->text);
            st->active = 0;
            st->mode = UW2_BA_MODE_NONE;
            st->kind = UW2_BA_KIND_NONE;
            return 1;
        }
        ba_pb_sync(st);
        return 1;
    }

    if (c->building == 2u &&
        (item == UW2_SY_CMD_REPAIR || item == UW2_SY_CMD_SELL ||
         item == UW2_SY_CMD_REMODEL)) {
        /* Shipyard Repair/Sell/Remodel */
        uw2_sy_env e;

        if (!ba_sy_env(&e, c)) {
            return 0;
        }
        st->mode = UW2_BA_MODE_ITEM;
        st->item = item;
        st->active = 1;
        if (uw2_sy_begin(&st->sy, &e, item) == UW2_SY_OUT_DONE) {
            st->msg = st->sy.msg;
            memcpy(st->text, st->sy.text, sizeof st->text);
            st->active = 0;
            st->mode = UW2_BA_MODE_NONE;
            st->kind = UW2_BA_KIND_NONE;
            return 1;
        }
        ba_sy_sync(st);
        return 1;
    }

    if (c->building == 3u &&
        (item == UW2_HB_CMD_SUPPLY || item == UW2_HB_CMD_MOOR)) {
        /* Harbor Supply/Moor */
        uw2_hb_env e;

        if (!ba_hb_env(&e, c)) {
            return 0;
        }
        st->mode = UW2_BA_MODE_ITEM;
        st->item = item;
        st->active = 1;
        if (uw2_hb_begin(&st->hb, &e, item) == UW2_HB_OUT_DONE) {
            st->msg = st->hb.msg;
            memcpy(st->text, st->hb.text, sizeof st->text);
            st->active = 0;
            st->mode = UW2_BA_MODE_NONE;
            st->kind = UW2_BA_KIND_NONE;
            return 1;
        }
        ba_hb_sync(st);
        return 1;
    }

    if (c->building == 10u) {                    /* Church / Mosque */
        const unsigned off = ba_church_off(c);

        if (item == 0u) {                        /* Pray `0x2D4A8` */
            ba_show(st, c, UW2_BA_MSG_CHURCH_PRAY + off, UW2_BA_KIND_MSG,
                    NULL, 0u);
            if (c->pray_flag) {
                unsigned luck = uw2_ba_luck(c->slot, c->hero) +
                                uw2_ba_random(c->rng, 2u);

                if (luck > UW2_BA_LUCK_MAX) {
                    luck = UW2_BA_LUCK_MAX;
                }
                uw2_ba_luck_store(c->slot, c->hero, luck);
                c->pray_flag = 0;
            }
            st->mode = UW2_BA_MODE_ITEM;
            st->item = item;
            st->step = 1;
            st->active = 1;
            return 1;
        }
        if (item == 1u) {                        /* Donate `0x2D4F0` */
            const uint32_t g = uw2_ba_gold(c->slot);

            st->mode = UW2_BA_MODE_ITEM;
            st->item = item;
            st->active = 1;
            if (g == 0u) {
                ba_show(st, c, UW2_BA_MSG_NO_GOLD, UW2_BA_KIND_MSG, NULL, 0u);
                st->step = 10;
            } else {
                ba_show(st, c, UW2_BA_MSG_CHURCH_PROMPT + off,
                        UW2_BA_KIND_NUM, NULL, 0u);
                st->input_max = g;
                st->step = 20;
            }
            return 1;
        }
        return 0;
    }

    if (c->building == 9u &&
        (item == UW2_IS_CMD_BUY || item == UW2_IS_CMD_SELL)) {
        /* Item Shop Buy/Sell [D] */
        uw2_is_env e;

        if (!ba_is_env(&e, c)) {
            return 0;
        }
        st->mode = UW2_BA_MODE_ITEM;
        st->item = item;
        st->active = 1;
        if (uw2_is_begin(&st->is, &e, item) == UW2_IS_OUT_DONE) {
            st->msg = st->is.msg;
            memcpy(st->text, st->is.text, sizeof st->text);
            st->active = 0;
            st->mode = UW2_BA_MODE_NONE;
            st->kind = UW2_BA_KIND_NONE;
            return 1;
        }
        ba_is_sync(st);
        return 1;
    }

    if (c->building == 5u && item == UW2_BA_PALACE_CMD_DEFECT) {
        /* Palace -> Defect `0x3051D`: 458 -> YES/NO -> 459/460. */
        st->mode = UW2_BA_MODE_ITEM;
        st->item = item;
        st->active = 1;
        ba_show(st, c, UW2_BA_MSG_PALACE_DEFECT_ASK, UW2_BA_KIND_MSG, NULL,
                0u);
        st->step = 1;
        return 1;
    }

    if (c->building == 5u && item == UW2_BA_PALACE_CMD_GOLD) {
        /* Palace → Gold `0x3063A` [D]: aid to the nation in thousands of gold. */
        const unsigned nation = c->port_nation & 7u;
        const unsigned aid = uw2_ba_country_byte(c->slot, nation,
                                                 UW2_BA_COUNTRY_AID);
        const uint32_t gold = uw2_ba_gold(c->slot);

        st->mode = UW2_BA_MODE_ITEM;
        st->item = item;
        st->active = 1;
        st->nation = nation;
        st->pending = aid;
        if (aid == 0u) {
            ba_show(st, c, UW2_BA_MSG_PALACE_GOLD_NONE, UW2_BA_KIND_MSG, NULL,
                    0u);
            st->step = 1;
        } else if ((uint64_t)gold + 1000u * (uint64_t)aid >
                   (uint64_t)UW2_BA_GOLD_CAP) {
            ba_show(st, c, UW2_BA_MSG_GOLD_MAX, UW2_BA_KIND_MSG, NULL, 0u);
            st->step = 1;
        } else {
            ba_arg a;

            ba_arg_num(&a, (long)aid);
            ba_show(st, c, UW2_BA_MSG_PALACE_GOLD_GIVE, UW2_BA_KIND_MSG, &a,
                    1u);
            st->step = 2;
        }
        return 1;
    }

    if (c->building == 4u) {                     /* Lodge `0x29543` */
        if (item == 0u) {                        /* Check In `0x2EA8B` [D] */
            uw2_time_events tev;

            (void)uw2_time_check_in(c->slot, c->hero, c->rng, &tev);
            st->mode = UW2_BA_MODE_ITEM;
            st->item = item;
            st->active = 0;
            st->close_now = 1;
            st->time_changed = 1;
            return 1;
        }
        if (item == 1u) {                        /* Gossip `0x29446` */
            st->mode = UW2_BA_MODE_ITEM;
            st->item = item;
            st->active = 1;
            (void)ba_gossip_to_list(st, c);
            return 1;
        }
        if (item == 2u) {                        /* Port Info `0x2EA96` */
            st->mode = UW2_BA_MODE_ITEM;
            st->item = item;
            st->kind = UW2_BA_KIND_VIEW;
            st->view = UW2_BA_VIEW_PORTINFO;
            st->step = 1;
            st->active = 1;
            if (c->msg != NULL) {
                st->msg = 0u;
            }
            st->text[0] = '\0';
            return 1;
        }
        return 0;
    }

    if (c->building == 11u) {                    /* House of Fortune `0x2DF1B` */
        if (item <= 3u) {                        /* Life / Career / Love / Mates */
            ba_show(st, c, UW2_BA_MSG_FORTUNE_ASK, UW2_BA_KIND_YN, NULL, 0u);
            st->mode = UW2_BA_MODE_ITEM;
            st->item = item;
            st->step = 1;
            st->active = 1;
            return 1;
        }
        return 0;
    }

    if (c->building == 6u) {                     /* Guild `0x2DCE3` */
        if (item == 1u) {                        /* Country Info `0x2DBDE` */
            ba_show(st, c, UW2_BA_MSG_GUILD_ASK, UW2_BA_KIND_CHOICE, NULL,
                    0u);
            st->mode = UW2_BA_MODE_ITEM;
            st->item = item;
            st->step = 1;
            st->active = 1;
            return 1;
        }
        return 0;
    }

    if (c->building == 8u) {                     /* Bank `0x29B46` */
        const int32_t bal = uw2_ba_account(c->slot);
        const uint32_t g = uw2_ba_gold(c->slot);
        ba_arg a;

        st->mode = UW2_BA_MODE_ITEM;
        st->item = item;
        st->active = 1;
        st->acct0 = bal;

        if (item == 0u) {                        /* Deposit `0x295F2` */
            if (g <= UW2_BA_DEP_GOLD_MIN) {
                ba_show(st, c, UW2_BA_MSG_BANK_DEP_GOLD, UW2_BA_KIND_MSG,
                        NULL, 0u);
                st->step = 1;
            } else if (bal >= UW2_BA_BANK_MAX) {
                ba_show(st, c, UW2_BA_MSG_BANK_DEP_MAX, UW2_BA_KIND_MSG,
                        NULL, 0u);
                st->step = 1;
            } else if (bal < 0) {
                ba_show(st, c, UW2_BA_MSG_BANK_DEP_DEBT, UW2_BA_KIND_MSG,
                        NULL, 0u);
                st->step = 1;
            } else {
                uint32_t max = (uint32_t)(UW2_BA_BANK_MAX - bal);

                if (max > g) {
                    max = g;
                }
                st->limit = max;
                if (bal != 0) {
                    ba_arg_num(&a, (long)bal);
                    ba_show(st, c, UW2_BA_MSG_BANK_BALANCE, UW2_BA_KIND_MSG,
                            &a, 1u);
                } else {
                    ba_show(st, c, UW2_BA_MSG_BANK_EMPTY, UW2_BA_KIND_MSG,
                            NULL, 0u);
                }
                st->step = 2;
            }
            return 1;
        }
        if (item == 1u) {                        /* Withdraw `0x29763` */
            if (bal <= 0) {
                ba_show(st, c, UW2_BA_MSG_BANK_EMPTY, UW2_BA_KIND_MSG, NULL, 0u);
                st->step = 1;
            } else if (g > UW2_BA_WD_GOLD_MAX) {
                ba_show(st, c, UW2_BA_MSG_BANK_WD_RICH, UW2_BA_KIND_MSG,
                        NULL, 0u);
                st->step = 1;
            } else {
                ba_arg_num(&a, (long)bal);
                ba_show(st, c, UW2_BA_MSG_BANK_BALANCE, UW2_BA_KIND_MSG,
                        &a, 1u);
                st->step = 2;
            }
            return 1;
        }
        if (item == 2u) {                        /* Borrow `0x2988F` */
            const unsigned rank = uw2_ba_rank(c->slot, c->hero);
            const int16_t thr = (int16_t)(-100L * (long)rank * (long)rank - 10L);
            const int16_t word = (int16_t)rd16(c->slot + UW2_BA_OFS_ACCT_W);
            int32_t credit;

            if (bal > 0) {
                ba_show(st, c, UW2_BA_MSG_BANK_BOR_SAV, UW2_BA_KIND_MSG,
                        NULL, 0u);
                st->step = 1;
                return 1;
            }
            /* `0x298EC`: ax (threshold) < balance word (signed) — otherwise 113. */
            if (!(thr < word)) {
                ba_show(st, c, UW2_BA_MSG_BANK_BOR_CREDIT, UW2_BA_KIND_MSG,
                        NULL, 0u);
                st->step = 1;
                return 1;
            }
            credit = (int32_t)(10000L * (long)rank * (long)rank) + bal +
                     UW2_BA_BANK_CREDIT0;
            st->limit = (uint32_t)credit;
            if (g >= UW2_BA_GOLD_RICH) {
                ba_show(st, c, UW2_BA_MSG_BANK_BOR_RICH, UW2_BA_KIND_MSG,
                        NULL, 0u);
                st->step = 10;
            } else {
                ba_arg_num(&a, (long)credit);
                ba_show(st, c, UW2_BA_MSG_BANK_BOR_LINE, UW2_BA_KIND_MSG,
                        &a, 1u);
                st->step = 11;
            }
            return 1;
        }
        if (item == 3u) {                        /* Repay `0x299F9` */
            if (bal >= 0) {
                ba_show(st, c, UW2_BA_MSG_BANK_REP_NONE, UW2_BA_KIND_MSG,
                        NULL, 0u);
                st->step = 1;
            } else {
                ba_arg_num(&a, (long)(-bal));
                ba_show(st, c, UW2_BA_MSG_BANK_DEBT, UW2_BA_KIND_MSG, &a, 1u);
                st->step = 2;
            }
            return 1;
        }
        st->active = 0;
        st->mode = UW2_BA_MODE_NONE;
        return 0;
    }

    if ((c->building == 0u && item == 2u) ||
        (c->building == 2u && item == 5u)) {     /* Market/Shipyard Invest */
        const unsigned inv_off = (c->building == 0u) ? UW2_BA_META_MARKET_INV
                                                     : UW2_BA_META_SHIP_INV;
        size_t meta;
        int cap;
        uint32_t g;
        unsigned inv;

        if (c->port >= 100u) {
            return 0;
        }
        meta = (size_t)UW2_BA_OFS_PORTMETA +
               (size_t)c->port * UW2_BA_PORTMETA_SIZE;
        st->mode = UW2_BA_MODE_ITEM;
        st->item = item;
        st->active = 1;
        cap = uw2_ba_capital_nation(c->slot, c->port);
        if (cap >= 0) {
            char pn[20];
            const char *src = uw2_ba_port_name(c->slot, c->port);
            const char *cn =
                uw2_ba_order_name(c->image, c->image_size, (unsigned)cap);
            ba_arg args[2];
            size_t k = 0u;

            if (src != NULL) {
                while (k + 1u < sizeof pn && k < 15u && src[k] != '\0') {
                    pn[k] = src[k];
                    k++;
                }
            }
            pn[k] = '\0';
            ba_arg_str(&args[0], pn);
            ba_arg_str(&args[1], (cn != NULL) ? cn : "");
            ba_show(st, c, UW2_BA_MSG_INVEST_CAPITAL, UW2_BA_KIND_MSG, args,
                    2u);
            st->step = 1;
            return 1;
        }
        inv = (unsigned)rd16(c->slot + meta + inv_off);
        if (inv >= UW2_BA_INVEST_MAX) {
            ba_show(st, c, UW2_BA_MSG_INVEST_MAX, UW2_BA_KIND_MSG, NULL, 0u);
            st->step = 1;
            return 1;
        }
        g = uw2_ba_gold(c->slot);
        if (g == 0u) {
            ba_show(st, c, UW2_BA_MSG_NO_GOLD, UW2_BA_KIND_MSG, NULL, 0u);
            st->step = 1;
            return 1;
        }
        {
            const uint32_t room = UW2_BA_INVEST_MAX - inv;
            const uint32_t max = (g < room) ? g : room;

            st->limit = max;
            st->input_max = max;
            ba_show(st, c, UW2_BA_MSG_INVEST_WELCOME, UW2_BA_KIND_NUM, NULL,
                    0u);
            st->step = 20;
            return 1;
        }
    }

    st->active = 0;
    st->mode = UW2_BA_MODE_NONE;
    return 0;
}

int uw2_ba_farewell_begin(uw2_ba_state *st, const uw2_ba_ctx *c)
{
    if (st == NULL || c == NULL) {
        return 0;
    }
    uw2_ba_reset(st);
    if (c->building == 10u) {                    /* `0x2D6B0`: 96 + 712·mosque */
        ba_show(st, c, UW2_BA_MSG_CHURCH_BYE + ba_church_off(c),
                UW2_BA_KIND_MSG, NULL, 0u);
    } else if (c->building == 8u) {              /* `0x29BD1`: 164 */
        ba_show(st, c, UW2_BA_MSG_BANK_BYE, UW2_BA_KIND_MSG, NULL, 0u);
    } else {
        return 0;
    }
    st->mode = UW2_BA_MODE_FAREWELL;
    st->step = 1;
    st->active = 1;
    return 1;
}

/* --------------------------------------------------------- transitions ---- */

static int ba_finish(uw2_ba_state *st)
{
    st->active = 0;
    st->kind = UW2_BA_KIND_NONE;
    st->mode = UW2_BA_MODE_NONE;
    st->list_labeled = 0;
    st->mk.active = 0;
    st->pb.active = 0;
    st->sy.active = 0;
    st->hb.active = 0;
    st->is.active = 0;
    return UW2_BA_OUT_DONE;
}

/* Outcome of the Pub module step. Usually — ba_finish; for Lodge Gossip→Hire
 * (0x2EA1F..0x2EA3D) the exchange ends and it returns to the Lodge list. */
static int ba_pb_result(uw2_ba_state *st, const uw2_ba_ctx *c, unsigned out)
{
    if (out == UW2_PB_OUT_DUEL) {
        st->duel_sailor = st->pb.patron;
        (void)ba_finish(st);
        return UW2_BA_OUT_DUEL;
    }
    if (out != UW2_PB_OUT_DONE) {
        ba_pb_sync(st);
        return UW2_BA_OUT_STILL;
    }
    if (st->pb.command == UW2_PB_CMD_LODGE_HIRE) {
        st->pb.active = 0;
        st->pb.command = 0u;
        st->pb.kind = UW2_PB_KIND_NONE;
        st->list_labeled = 0;
        st->mode = UW2_BA_MODE_ITEM;
        return ba_gossip_to_list(st, c);
    }
    return ba_finish(st);
}

static int ba_close(uw2_ba_state *st)
{
    st->active = 0;
    st->kind = UW2_BA_KIND_NONE;
    st->mode = UW2_BA_MODE_NONE;
    st->list_labeled = 0;
    st->mk.active = 0;
    return UW2_BA_OUT_CLOSE;
}

int uw2_ba_advance(uw2_ba_state *st, const uw2_ba_ctx *c)
{
    ba_arg a;

    if (st == NULL || c == NULL || !st->active) {
        return UW2_BA_OUT_DONE;
    }
    if (st->mode == UW2_BA_MODE_ENTRY) {
        if (st->step == 1) {                     /* 838 — then the greeting */
            st->active = 0;
            st->mode = UW2_BA_MODE_NONE;
            return UW2_BA_OUT_GREETING;
        }
        if (st->step == 10) {                    /* 839 → 840 with surname */
            char last[10];

            uw2_ba_name(c->slot, c->hero, 1, last, sizeof last);
            ba_arg_str(&a, last);
            ba_show(st, c, UW2_BA_MSG_ENTRY_BRAWL2, UW2_BA_KIND_MSG, &a, 1u);
            st->step = 11;
            return UW2_BA_OUT_STILL;
        }
        if (st->step == 11) {                    /* handler is not called */
            st->active = 0;
            st->mode = UW2_BA_MODE_NONE;
            return UW2_BA_OUT_CLOSE;
        }
        return ba_finish(st);
    }
    if (st->mode == UW2_BA_MODE_FAREWELL) {
        st->active = 0;
        st->mode = UW2_BA_MODE_NONE;
        return UW2_BA_OUT_CLOSE;
    }
    if (st->mode != UW2_BA_MODE_ITEM) {
        return ba_finish(st);
    }

    if (st->mk.active) {                         /* market [D] */
        uw2_mk_env e;
        unsigned out;

        if (!ba_mk_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_mk_advance(&st->mk, &e);
        if (out == UW2_MK_OUT_DONE) {
            return ba_finish(st);
        }
        ba_mk_sync(st);
        return UW2_BA_OUT_STILL;
    }
    if (st->pb.active) {                         /* Pub [D] */
        uw2_pb_env e;
        unsigned out;

        if (!ba_pb_env(&e, c, st)) {
            return ba_finish(st);
        }
        out = uw2_pb_advance(&st->pb, &e);
        return ba_pb_result(st, c, out);
    }
    if (st->sy.active) {                         /* Shipyard [D] */
        uw2_sy_env e;
        unsigned out;

        if (!ba_sy_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_sy_advance(&st->sy, &e);
        if (out == UW2_SY_OUT_DONE) {
            return ba_finish(st);
        }
        ba_sy_sync(st);
        return UW2_BA_OUT_STILL;
    }
    if (st->hb.active) {                         /* Harbor [D] */
        uw2_hb_env e;
        unsigned out;

        if (!ba_hb_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_hb_advance(&st->hb, &e);
        if (out == UW2_HB_OUT_DONE) {
            return ba_finish(st);
        }
        ba_hb_sync(st);
        return UW2_BA_OUT_STILL;
    }
    if (st->is.active) {                         /* Item Shop [D] */
        uw2_is_env e;
        unsigned out;

        if (!ba_is_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_is_advance(&st->is, &e);
        if (out == UW2_IS_OUT_DONE) {
            return ba_finish(st);
        }
        ba_is_sync(st);
        return UW2_BA_OUT_STILL;
    }

    if (c->building == 5u && st->item == UW2_BA_PALACE_CMD_DEFECT) {
        if (st->step == 1) {
            st->kind = UW2_BA_KIND_YN;
            st->step = 2;
            return UW2_BA_OUT_STILL;
        }
        if (st->step == 3) {
            return ba_finish(st);
        }
        if (st->step == 4) {
            ba_palace_defect_apply(c);
            return ba_finish(st);
        }
        return ba_finish(st);
    }

    if (c->building == 5u && st->item == UW2_BA_PALACE_CMD_GOLD) {
        if (st->step == 2) {
            const uint32_t award = (uint32_t)st->pending * 1000u;
            const unsigned nation = st->nation & 7u;

            uw2_ba_gold_store(c->slot,
                              uw2_ba_gold(c->slot) + award);
            c->slot[UW2_BA_OFS_COUNTRY +
                    (size_t)nation * UW2_BA_COUNTRY_SIZE +
                    UW2_BA_COUNTRY_AID] = 0u;
            ba_show(st, c, UW2_BA_MSG_PALACE_GOLD_BYE, UW2_BA_KIND_MSG, NULL,
                    0u);
            st->step = 3;
            return UW2_BA_OUT_STILL;
        }
        return ba_finish(st);
    }

    if (c->building == 10u) {
        if (st->item == 0u) {
            return ba_finish(st);
        }
        if (st->item == 1u && st->step == 10) {
            return ba_finish(st);
        }
        if (st->item == 1u && st->step == 21) {
            return ba_finish(st);
        }
        return ba_finish(st);
    }

    if (c->building == 4u) {                     /* Lodge */
        if (st->item == 1u) {                    /* Gossip `0x29446` */
            if (st->step == 10) {
                return ba_finish(st);            /* 67 / 68 */
            }
            if (st->step == 101 || st->step == 102 || st->step == 105) {
                return ba_gossip_to_list(st, c);
            }
            if (st->step == 103) {               /* after 72 — intro + menu */
                const uint8_t *sa =
                    c->slot + UW2_BA_OFS_SAILOR +
                    (size_t)st->list_sailor * UW2_BA_SAILOR_SIZE;
                const unsigned fleet = (unsigned)sa[UW2_BA_SAILOR_FLEET];

                st->choice_kind = UW2_BA_CHOICE_GOSSIP;
                if (fleet == 0xFFu) {
                    ba_show(st, c, UW2_BA_MSG_GOSSIP_VAGABOND,
                            UW2_BA_KIND_CHOICE, NULL, 0u);
                } else {
                    const unsigned nation = fleet / 10u;
                    const unsigned rem = fleet % 10u;
                    const unsigned cls =
                        (rem == 0u) ? 0u : (rem / 5u + 1u);
                    const char *ship =
                        (c->menubank != NULL)
                            ? uw2_text_at(c->menubank, 2u, cls)
                            : NULL;
                    const char *cn =
                        uw2_ba_order_name(c->image, c->image_size, nation);
                    ba_arg args[4];

                    if ((unsigned)sa[UW2_BA_SAILOR_DUTY] == 1u) {
                        ba_arg_str(&args[0], (const char *)(sa + 9));
                        ba_arg_str(&args[1], (cn != NULL) ? cn : "");
                        ba_arg_str(&args[2], (ship != NULL) ? ship : "");
                        ba_show(st, c, UW2_BA_MSG_GOSSIP_COMMODORE,
                                UW2_BA_KIND_CHOICE, args, 3u);
                    } else {
                        const unsigned duty =
                            (unsigned)sa[UW2_BA_SAILOR_DUTY];
                        const unsigned didx = (duty == 0u) ? 2u : duty;
                        const char *dn = ba_table_name(
                            c->image, c->image_size, UW2_BA_DS_DUTIES, didx,
                            7u);
                        char first[10];
                        size_t fl = 0u;

                        while (fl < 9u && sa[fl] != 0u) {
                            first[fl] = (char)sa[fl];
                            fl++;
                        }
                        first[fl] = '\0';
                        ba_arg_str(&args[0], first);
                        ba_arg_str(&args[1], (dn != NULL) ? dn : "");
                        ba_arg_str(&args[2], (ship != NULL) ? ship : "");
                        ba_arg_str(&args[3], (cn != NULL) ? cn : "");
                        ba_show(st, c, UW2_BA_MSG_GOSSIP_OFFICER,
                                UW2_BA_KIND_CHOICE, args, 4u);
                    }
                }
                st->step = 104;
                return UW2_BA_OUT_STILL;
            }
            return ba_finish(st);
        }
        return ba_finish(st);                    /* Port Info — screen */
    }

    if (c->building == 11u) {                    /* House of Fortune */
        if (st->step == 2) {
            return ba_close(st);                 /* 300 → choice 0xFF, exit */
        }
        if (st->item == 0u) {                    /* Life */
            if (st->step == 3) {
                unsigned idx = uw2_ba_luck(c->slot, c->hero) / 25u;

                if (idx > 4u) {
                    idx = 4u;
                }
                ba_show(st, c, UW2_BA_MSG_FORTUNE_LIFE + idx, UW2_BA_KIND_MSG,
                        NULL, 0u);
                st->step = 4;
                return UW2_BA_OUT_STILL;
            }
            if (st->step == 4) {
                return ba_finish(st);
            }
            return ba_finish(st);
        }
        if (st->item == 1u) {                    /* Career */
            if (st->step == 3) {
                ba_arg_num(&a, ba_skill_need(c->slot, c->hero, 0x1Cu, 0x1Eu));
                ba_show(st, c, UW2_BA_MSG_FORTUNE_NAV, UW2_BA_KIND_MSG, &a, 1u);
                st->step = 10;
                return UW2_BA_OUT_STILL;
            }
            if (st->step == 10) {
                ba_arg_num(&a, ba_skill_need(c->slot, c->hero, 0x1Du, 0x20u));
                ba_show(st, c, UW2_BA_MSG_FORTUNE_BAT, UW2_BA_KIND_MSG, &a, 1u);
                st->step = 11;
                return UW2_BA_OUT_STILL;
            }
            if (st->step == 11) {
                const unsigned nat =
                    (unsigned)(c->slot[UW2_BA_OFS_SAILOR +
                                       (size_t)c->hero * UW2_BA_SAILOR_SIZE +
                                       0x29u] & 0x0Fu);

                if (nat == 6u) {
                    return ba_finish(st);        /* pirate — no fame line */
                }
                {
                    const uint8_t *fame = c->slot + UW2_BA_OFS_FAME +
                                          (size_t)c->hero * UW2_BA_FAME_SIZE;
                    unsigned mx = 0u;
                    unsigned need;

                    for (unsigned k = 0u; k < 3u; k++) {
                        const unsigned w = (unsigned)rd16(fame + k * 2u);

                        if (w > mx) {
                            mx = w;
                        }
                    }
                    need = ba_title_need(c, (unsigned)fame[UW2_BA_FAME_RANK]);
                    if (need <= mx) {
                        ba_show(st, c, UW2_BA_MSG_FORTUNE_NOBLE,
                                UW2_BA_KIND_MSG, NULL, 0u);
                    } else {
                        ba_arg_num(&a, (long)(need - mx));
                        ba_show(st, c, UW2_BA_MSG_FORTUNE_FAME,
                                UW2_BA_KIND_MSG, &a, 1u);
                    }
                }
                st->step = 12;
                return UW2_BA_OUT_STILL;
            }
            if (st->step == 12) {
                return ba_finish(st);
            }
            return ba_finish(st);
        }
        if (st->item == 2u) {                    /* Love `0x2DE2D` */
            if (st->step == 3) {
                char name[16];
                unsigned favor = 0u;

                if (!uw2_ba_love_waitress(c->image, c->image_size, c->port,
                                          name, sizeof name, &favor)) {
                    ba_show(st, c, UW2_BA_MSG_FORTUNE_NOLOVE, UW2_BA_KIND_MSG,
                            NULL, 0u);
                } else if (favor >= 0x50u) {
                    ba_arg_str(&a, name);
                    ba_show(st, c, UW2_BA_MSG_FORTUNE_LOVE, UW2_BA_KIND_MSG,
                            &a, 1u);
                } else if (favor >= 0x32u) {
                    ba_show(st, c, UW2_BA_MSG_FORTUNE_LOVE2, UW2_BA_KIND_MSG,
                            NULL, 0u);
                } else {
                    ba_show(st, c, UW2_BA_MSG_FORTUNE_LOVE3, UW2_BA_KIND_MSG,
                            NULL, 0u);
                }
                st->step = 20;
                return UW2_BA_OUT_STILL;
            }
            if (st->step == 20) {
                return ba_finish(st);
            }
            return ba_finish(st);
        }
        if (st->item == 3u) {                    /* Mates `0x2DEA8` */
            if (st->step == 3) {
                ba_show(st, c, UW2_BA_MSG_MATES_ASK, UW2_BA_KIND_MSG, NULL,
                        0u);
                st->step = 30;
                return UW2_BA_OUT_STILL;
            }
            if (st->step == 30) {
                unsigned count = 0u;

                for (unsigned i = 0u; i < UW2_BA_ROSTER_SIZE; i++) {
                    const unsigned id =
                        (unsigned)c->slot[UW2_BA_OFS_ROSTER + i];

                    if (id != UW2_BA_ROSTER_LAST) {
                        st->list_ids[count++] = (uint8_t)id;
                    }
                }
                if (count == 0u) {
                    return ba_finish(st);        /* 0x2FC1 = 0 → exit */
                }
                st->list_count = count;
                st->list_cursor = 0u;
                st->list_scroll = 0u;
                st->list_type = UW2_BA_LIST_TYPE_MATES;
                st->list_action = UW2_BA_LIST_ACTION_MATES;
                st->kind = UW2_BA_KIND_LIST;
                st->msg = 0u;
                st->text[0] = '\0';
                st->step = 31;
                return UW2_BA_OUT_STILL;
            }
            if (st->step == 31) {
                const unsigned id =
                    (st->nation < st->list_count)
                        ? (unsigned)st->list_ids[st->nation]
                        : 0u;
                const uint8_t *sa = c->slot + UW2_BA_OFS_SAILOR +
                                    (size_t)id * UW2_BA_SAILOR_SIZE;
                unsigned idx = (unsigned)sa[0x23] / UW2_BA_MATES_BAND;

                if (idx >= UW2_BA_MATES_BANDS) {
                    idx = UW2_BA_MATES_BANDS - 1u;
                }
                ba_show(st, c, UW2_BA_MSG_MATES_LOYAL + idx,
                        UW2_BA_KIND_MSG, NULL, 0u);
                st->step = 32;
                return UW2_BA_OUT_STILL;
            }
            if (st->step == 32) {
                return ba_finish(st);
            }
            return ba_finish(st);
        }
        return ba_finish(st);
    }

    if (c->building == 6u) {                     /* Guild Country Info */
        if (st->step == 2) {
            return ba_finish(st);                /* 87 / 163 */
        }
        if (st->step == 10) {                    /* screen viewed */
            const unsigned target =
                uw2_ba_country_byte(c->slot, st->nation, 2u);
            const char *sel =
                uw2_ba_order_name(c->image, c->image_size, st->nation);
            ba_arg args[2];

            if (target >= 7u) {
                ba_arg_str(&args[0], (sel != NULL) ? sel : "");
                ba_show(st, c, UW2_BA_MSG_GUILD_WARN, UW2_BA_KIND_MSG, args,
                        1u);
            } else if (target == 6u) {
                ba_arg_str(&args[0], (sel != NULL) ? sel : "");
                ba_show(st, c, UW2_BA_MSG_GUILD_PIRATES, UW2_BA_KIND_MSG,
                        args, 1u);
            } else {
                const char *tgt =
                    uw2_ba_order_name(c->image, c->image_size, target);

                ba_arg_str(&args[0], (sel != NULL) ? sel : "");
                ba_arg_str(&args[1], (tgt != NULL) ? tgt : "");
                ba_show(st, c, UW2_BA_MSG_GUILD_TARGET, UW2_BA_KIND_MSG, args,
                        2u);
            }
            st->step = 11;
            return UW2_BA_OUT_STILL;
        }
        if (st->step == 11) {
            const unsigned p = uw2_ba_country_byte(c->slot, st->nation, 4u);
            const char *src =
                (p < 100u) ? uw2_ba_port_name(c->slot, p) : NULL;
            char pn[20];
            ba_arg pa;
            size_t k = 0u;

            if (src != NULL) {
                while (k + 1u < sizeof pn && k < 15u && src[k] != '\0') {
                    pn[k] = src[k];
                    k++;
                }
            }
            pn[k] = '\0';
            ba_arg_str(&pa, pn);
            ba_show(st, c, UW2_BA_MSG_GUILD_FLEET, UW2_BA_KIND_MSG, &pa, 1u);
            st->step = 12;
            return UW2_BA_OUT_STILL;
        }
        return ba_finish(st);
    }

    if (c->building == 8u) {
        if (st->item == 0u) {                    /* Deposit */
            if (st->step == 1) {
                return ba_finish(st);
            }
            if (st->step == 2) {
                ba_arg_num(&a, (long)st->limit);
                ba_show(st, c, UW2_BA_MSG_BANK_DEP_ASK, UW2_BA_KIND_NUM, &a, 1u);
                st->input_max = st->limit;
                st->step = 3;
                return UW2_BA_OUT_STILL;
            }
            if (st->step == 4) {
                st->newbal = st->acct0 + (int32_t)st->pending;
                ba_arg_num(&a, (long)st->newbal);
                ba_show(st, c, UW2_BA_MSG_BANK_BALANCE, UW2_BA_KIND_MSG, &a, 1u);
                st->step = 5;
                return UW2_BA_OUT_STILL;
            }
            if (st->step == 5) {
                uw2_ba_gold_store(c->slot,
                                  uw2_ba_gold(c->slot) - st->pending);
                uw2_ba_account_store(c->slot, st->newbal);
                return ba_finish(st);
            }
            return ba_finish(st);
        }
        if (st->item == 1u) {                    /* Withdraw */
            if (st->step == 1) {
                return ba_finish(st);
            }
            if (st->step == 2) {
                ba_arg_num(&a, (long)st->acct0);
                ba_show(st, c, UW2_BA_MSG_BANK_WD_ASK, UW2_BA_KIND_NUM, &a, 1u);
                st->input_max = (uint32_t)st->acct0;
                st->step = 3;
                return UW2_BA_OUT_STILL;
            }
            if (st->step == 4) {
                st->newbal = st->acct0 - (int32_t)st->pending;
                ba_arg_num(&a, (long)st->newbal);
                ba_show(st, c, UW2_BA_MSG_BANK_BALANCE, UW2_BA_KIND_MSG, &a, 1u);
                st->step = 5;
                return UW2_BA_OUT_STILL;
            }
            if (st->step == 5) {
                uw2_ba_gold_store(c->slot,
                                  uw2_ba_gold(c->slot) + st->pending);
                uw2_ba_account_store(c->slot, st->newbal);
                return ba_finish(st);
            }
            return ba_finish(st);
        }
        if (st->item == 2u) {                    /* Borrow */
            if (st->step == 1) {
                return ba_finish(st);
            }
            if (st->step == 10) {
                ba_arg_num(&a, (long)st->limit);
                ba_show(st, c, UW2_BA_MSG_BANK_BOR_LINE, UW2_BA_KIND_MSG, &a, 1u);
                st->step = 11;
                return UW2_BA_OUT_STILL;
            }
            if (st->step == 11) {
                ba_arg_num(&a, (long)st->limit);
                ba_show(st, c, UW2_BA_MSG_BANK_BOR_ASK, UW2_BA_KIND_NUM, &a, 1u);
                st->input_max = st->limit;
                st->step = 12;
                return UW2_BA_OUT_STILL;
            }
            if (st->step == 13) {
                ba_show(st, c, UW2_BA_MSG_BANK_BOR_WARN, UW2_BA_KIND_MSG,
                        NULL, 0u);
                st->step = 14;
                return UW2_BA_OUT_STILL;
            }
            if (st->step == 14) {
                st->newbal = st->acct0 - (int32_t)st->pending;
                uw2_ba_account_store(c->slot, st->newbal);
                uw2_ba_gold_store(c->slot,
                                  uw2_ba_gold(c->slot) + st->pending);
                return ba_finish(st);
            }
            return ba_finish(st);
        }
        if (st->item == 3u) {                    /* Repay */
            if (st->step == 1) {
                return ba_finish(st);
            }
            if (st->step == 2) {
                int32_t debt = -st->acct0;
                uint32_t max = (uint32_t)debt;
                const uint32_t g = uw2_ba_gold(c->slot);

                if (max > g) {
                    max = g;
                }
                st->limit = max;
                ba_arg_num(&a, (long)max);
                ba_show(st, c, UW2_BA_MSG_BANK_REP_ASK, UW2_BA_KIND_NUM, &a, 1u);
                st->input_max = max;
                st->step = 3;
                return UW2_BA_OUT_STILL;
            }
            if (st->step == 4) {
                st->newbal = st->acct0 + (int32_t)st->pending;
                if (st->newbal < 0) {
                    ba_arg_num(&a, (long)(-st->newbal));
                    ba_show(st, c, UW2_BA_MSG_BANK_DEBT, UW2_BA_KIND_MSG,
                            &a, 1u);
                    st->step = 5;
                } else {
                    ba_show(st, c, UW2_BA_MSG_BANK_REP_PAID, UW2_BA_KIND_MSG,
                            NULL, 0u);
                    st->step = 6;
                }
                return UW2_BA_OUT_STILL;
            }
            if (st->step == 5) {
                /* remaining debt: 149 (already shown) → 117 */
                ba_show(st, c, UW2_BA_MSG_BANK_BOR_WARN, UW2_BA_KIND_MSG,
                        NULL, 0u);
                st->step = 6;
                return UW2_BA_OUT_STILL;
            }
            if (st->step == 6) {
                uw2_ba_account_store(c->slot, st->newbal);
                uw2_ba_gold_store(c->slot,
                                  uw2_ba_gold(c->slot) - st->pending);
                return ba_finish(st);
            }
            return ba_finish(st);
        }
    }

    if ((c->building == 0u && st->item == 2u) ||
        (c->building == 2u && st->item == 5u)) { /* Market/Shipyard Invest */
        if (st->step == 1 || st->step == 21) {
            return ba_finish(st);
        }
        if (st->step == 22) {
            const unsigned inv_off =
                (c->building == 0u) ? UW2_BA_META_MARKET_INV
                                     : UW2_BA_META_SHIP_INV;
            const unsigned econ_off = (c->building == 0u) ? UW2_BA_META_ECON
                                                          : UW2_BA_META_IND;
            const size_t meta = (size_t)UW2_BA_OFS_PORTMETA +
                                (size_t)c->port * UW2_BA_PORTMETA_SIZE;
            const unsigned inv = (unsigned)rd16(c->slot + meta + inv_off);

            wr16(c->slot + meta + inv_off,
                 (uint16_t)(inv + (unsigned)st->pending));
            uw2_ba_gold_store(c->slot,
                              uw2_ba_gold(c->slot) - st->pending);
            ba_invest_support(c->slot, c->hero, c->port, st->pending,
                              econ_off);
            ba_invest_controller(c->slot, c->hero, c->port);
            return ba_finish(st);
        }
        return ba_finish(st);
    }
    return ba_finish(st);
}

int uw2_ba_input(uw2_ba_state *st, const uw2_ba_ctx *c, uint32_t value)
{
    ba_arg a;
    const unsigned off = (c != NULL) ? ba_church_off(c) : 0u;

    if (st == NULL || c == NULL || !st->active ||
        st->kind != UW2_BA_KIND_NUM) {
        return UW2_BA_OUT_DONE;
    }
    if (st->mk.active) {                         /* market [D] */
        uw2_mk_env e;
        unsigned out;

        if (!ba_mk_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_mk_input(&st->mk, &e, value);
        if (out == UW2_MK_OUT_DONE) {
            return ba_finish(st);
        }
        ba_mk_sync(st);
        return UW2_BA_OUT_STILL;
    }
    if (st->pb.active) {                         /* Pub [D] */
        uw2_pb_env e;
        unsigned out;

        if (!ba_pb_env(&e, c, st)) {
            return ba_finish(st);
        }
        out = uw2_pb_input(&st->pb, &e, value);
        return ba_pb_result(st, c, out);
    }
    if (st->sy.active) {                         /* Shipyard [D] */
        uw2_sy_env e;
        unsigned out;

        if (!ba_sy_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_sy_input(&st->sy, &e, value);
        if (out == UW2_SY_OUT_DONE) {
            return ba_finish(st);
        }
        ba_sy_sync(st);
        return UW2_BA_OUT_STILL;
    }
    if (st->hb.active) {                         /* Harbor [D] */
        uw2_hb_env e;
        unsigned out;

        if (!ba_hb_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_hb_input(&st->hb, &e, value);
        if (out == UW2_HB_OUT_DONE) {
            return ba_finish(st);
        }
        ba_hb_sync(st);
        return UW2_BA_OUT_STILL;
    }
    if (value > st->input_max) {
        return UW2_BA_OUT_STILL;                 /* 0x5742: repeat while outside */
    }
    if (value == 0u &&
        !((c->building == 0u && st->item == 2u) ||
          (c->building == 2u && st->item == 5u))) {
        return ba_finish(st);
    }

    if (c->building == 10u && st->item == 1u && st->step == 20) {
        const uint32_t g = uw2_ba_gold(c->slot);
        const uint32_t q = (value != 0u) ? (g / value) : 0u;
        const int large = (q <= 10u);

        ba_show(st, c,
                (large ? UW2_BA_MSG_CHURCH_LARGE : UW2_BA_MSG_CHURCH_SMALL) +
                    off,
                UW2_BA_KIND_MSG, NULL, 0u);
        if (large) {
            const uint32_t roll = (uw2_ba_random(c->rng, 5u) + 1u) * 100u;

            if (value >= roll) {
                const long luck = (long)uw2_ba_luck(c->slot, c->hero) -
                                  (long)q + 11;

                uw2_ba_luck_store(c->slot, c->hero,
                                  (luck < 0) ? 0u
                                             : ((luck > (long)UW2_BA_LUCK_MAX)
                                                    ? UW2_BA_LUCK_MAX
                                                    : (unsigned)luck));
            }
        }
        uw2_ba_gold_store(c->slot, g - value);
        st->step = 21;
        return UW2_BA_OUT_STILL;
    }

    if (c->building == 8u) {
        if (st->item == 0u && st->step == 3) {   /* Deposit */
            st->pending = value;
            ba_arg_num(&a, (long)value);
            ba_show(st, c, UW2_BA_MSG_BANK_DEP_OK, UW2_BA_KIND_MSG, &a, 1u);
            st->step = 4;
            return UW2_BA_OUT_STILL;
        }
        if (st->item == 1u && st->step == 3) {   /* Withdraw */
            const uint32_t g = uw2_ba_gold(c->slot);

            if ((uint64_t)g + (uint64_t)value > UW2_BA_GOLD_MAX) {
                ba_show(st, c, UW2_BA_MSG_BANK_WD_CARRY, UW2_BA_KIND_MSG,
                        NULL, 0u);
                st->step = 1;
                return UW2_BA_OUT_STILL;
            }
            st->pending = value;
            ba_arg_num(&a, (long)value);
            ba_show(st, c, UW2_BA_MSG_BANK_WD_OK, UW2_BA_KIND_MSG, &a, 1u);
            st->step = 4;
            return UW2_BA_OUT_STILL;
        }
        if (st->item == 2u && st->step == 12) {  /* Borrow */
            st->pending = value;
            ba_arg_num(&a, (long)value);
            ba_show(st, c, UW2_BA_MSG_BANK_BOR_OK, UW2_BA_KIND_MSG, &a, 1u);
            st->step = 13;
            return UW2_BA_OUT_STILL;
        }
        if (st->item == 3u && st->step == 3) {   /* Repay */
            st->pending = value;
            ba_show(st, c, UW2_BA_MSG_BANK_REP_OK, UW2_BA_KIND_MSG, NULL, 0u);
            st->step = 4;
            return UW2_BA_OUT_STILL;
        }
    }

    if ((c->building == 0u && st->item == 2u) ||
        (c->building == 2u && st->item == 5u)) { /* Market/Shipyard Invest */
        if (st->step == 20) {
            if (value == 0u) {
                ba_show(st, c, UW2_BA_MSG_INVEST_BYE, UW2_BA_KIND_MSG, NULL,
                        0u);
                st->step = 21;
                return UW2_BA_OUT_STILL;
            }
            st->pending = value;
            ba_show(st, c,
                    (value < UW2_BA_INVEST_SMALL)
                        ? UW2_BA_MSG_INVEST_SMALL
                        : ((value < UW2_BA_INVEST_MED) ? UW2_BA_MSG_INVEST_MED
                                                       : UW2_BA_MSG_INVEST_BIG),
                    UW2_BA_KIND_MSG, NULL, 0u);
            st->step = 22;
            return UW2_BA_OUT_STILL;
        }
        return ba_finish(st);
    }
    return ba_finish(st);
}

int uw2_ba_cancel(uw2_ba_state *st, const uw2_ba_ctx *c)
{
    if (st == NULL) {
        return UW2_BA_OUT_DONE;
    }
    if (c != NULL && st->mk.active) {            /* market [D] */
        uw2_mk_env e;
        unsigned out;

        if (!ba_mk_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_mk_cancel(&st->mk, &e);
        if (out == UW2_MK_OUT_DONE) {
            return ba_finish(st);
        }
        ba_mk_sync(st);
        return UW2_BA_OUT_STILL;
    }
    if (c != NULL && st->pb.active) {             /* Pub [D] */
        uw2_pb_env e;
        unsigned out;

        if (!ba_pb_env(&e, c, st)) {
            return ba_finish(st);
        }
        out = uw2_pb_cancel(&st->pb, &e);
        return ba_pb_result(st, c, out);
    }
    if (c != NULL && st->sy.active) {             /* Shipyard [D] */
        uw2_sy_env e;
        unsigned out;

        if (!ba_sy_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_sy_cancel(&st->sy, &e);
        if (out == UW2_SY_OUT_DONE) {
            return ba_finish(st);
        }
        ba_sy_sync(st);
        return UW2_BA_OUT_STILL;
    }
    if (c != NULL && st->hb.active) {             /* Harbor [D] */
        uw2_hb_env e;
        unsigned out;

        if (!ba_hb_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_hb_cancel(&st->hb, &e);
        if (out == UW2_HB_OUT_DONE) {
            return ba_finish(st);
        }
        ba_hb_sync(st);
        return UW2_BA_OUT_STILL;
    }
    if (c != NULL && st->is.active) {             /* Item Shop [D] */
        uw2_is_env e;
        unsigned out;

        if (!ba_is_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_is_cancel(&st->is, &e);
        if (out == UW2_IS_OUT_DONE) {
            return ba_finish(st);
        }
        ba_is_sync(st);
        return UW2_BA_OUT_STILL;
    }
    if (c != NULL && st->active && st->kind == UW2_BA_KIND_NUM &&
        st->step == 20 &&
        ((c->building == 0u && st->item == 2u) ||
         (c->building == 2u && st->item == 5u))) {
        /* cancel of Invest input = message 13 "Come back again." */
        ba_show(st, c, UW2_BA_MSG_INVEST_BYE, UW2_BA_KIND_MSG, NULL, 0u);
        st->step = 21;
        return UW2_BA_OUT_STILL;
    }
    return ba_finish(st);
}

/* Shipyard Remodel string input → Rename (kind == TEXT). */
int uw2_ba_text_input(uw2_ba_state *st, const uw2_ba_ctx *c, int ch)
{
    if (st == NULL || c == NULL || !st->active ||
        st->kind != UW2_BA_KIND_TEXT || !st->sy.active) {
        return UW2_BA_OUT_DONE;
    }
    {
        uw2_sy_env e;
        unsigned out;

        if (!ba_sy_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_sy_text_input(&st->sy, &e, ch);
        if (out == UW2_SY_OUT_DONE) {
            return ba_finish(st);
        }
        ba_sy_sync(st);
        return UW2_BA_OUT_STILL;
    }
}

int uw2_ba_text_backspace(uw2_ba_state *st, const uw2_ba_ctx *c)
{
    if (st == NULL || c == NULL || !st->active ||
        st->kind != UW2_BA_KIND_TEXT || !st->sy.active) {
        return UW2_BA_OUT_DONE;
    }
    {
        uw2_sy_env e;
        unsigned out;

        if (!ba_sy_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_sy_text_backspace(&st->sy, &e);
        if (out == UW2_SY_OUT_DONE) {
            return ba_finish(st);
        }
        ba_sy_sync(st);
        return UW2_BA_OUT_STILL;
    }
}

int uw2_ba_text_commit(uw2_ba_state *st, const uw2_ba_ctx *c)
{
    if (st == NULL || c == NULL || !st->active ||
        st->kind != UW2_BA_KIND_TEXT || !st->sy.active) {
        return UW2_BA_OUT_DONE;
    }
    {
        uw2_sy_env e;
        unsigned out;

        if (!ba_sy_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_sy_text_commit(&st->sy, &e);
        if (out == UW2_SY_OUT_DONE) {
            return ba_finish(st);
        }
        ba_sy_sync(st);
        return UW2_BA_OUT_STILL;
    }
}

int uw2_ba_text_cancel(uw2_ba_state *st, const uw2_ba_ctx *c)
{
    if (st == NULL || c == NULL || !st->active ||
        st->kind != UW2_BA_KIND_TEXT || !st->sy.active) {
        return UW2_BA_OUT_DONE;
    }
    {
        uw2_sy_env e;
        unsigned out;

        if (!ba_sy_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_sy_text_cancel(&st->sy, &e);
        if (out == UW2_SY_OUT_DONE) {
            return ba_finish(st);
        }
        ba_sy_sync(st);
        return UW2_BA_OUT_STILL;
    }
}

int uw2_ba_answer(uw2_ba_state *st, const uw2_ba_ctx *c, int yes)
{
    if (st == NULL || c == NULL || !st->active ||
        st->kind != UW2_BA_KIND_YN) {
        return UW2_BA_OUT_DONE;
    }
    if (st->mk.active) {                         /* market [D] */
        uw2_mk_env e;
        unsigned out;

        if (!ba_mk_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_mk_answer(&st->mk, &e, yes);
        if (out == UW2_MK_OUT_DONE) {
            return ba_finish(st);
        }
        ba_mk_sync(st);
        return UW2_BA_OUT_STILL;
    }
    if (st->pb.active) {                         /* Pub [D] */
        uw2_pb_env e;
        unsigned out;

        if (!ba_pb_env(&e, c, st)) {
            return ba_finish(st);
        }
        out = uw2_pb_answer(&st->pb, &e, yes);
        return ba_pb_result(st, c, out);
    }
    if (st->sy.active) {                         /* Shipyard [D] */
        uw2_sy_env e;
        unsigned out;

        if (!ba_sy_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_sy_answer(&st->sy, &e, yes);
        if (out == UW2_SY_OUT_DONE) {
            return ba_finish(st);
        }
        ba_sy_sync(st);
        return UW2_BA_OUT_STILL;
    }
    if (st->hb.active) {                         /* Harbor [D] */
        uw2_hb_env e;
        unsigned out;

        if (!ba_hb_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_hb_answer(&st->hb, &e, yes);
        if (out == UW2_HB_OUT_DONE) {
            return ba_finish(st);
        }
        ba_hb_sync(st);
        return UW2_BA_OUT_STILL;
    }
    if (st->is.active) {                         /* Item Shop [D] */
        uw2_is_env e;
        unsigned out;

        if (!ba_is_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_is_answer(&st->is, &e, yes);
        if (out == UW2_IS_OUT_DONE) {
            return ba_finish(st);
        }
        ba_is_sync(st);
        return UW2_BA_OUT_STILL;
    }
    if (c->building == 5u && st->item == UW2_BA_PALACE_CMD_DEFECT) {
        if (st->step != 2) {
            return ba_finish(st);
        }
        if (!yes) {
            ba_show(st, c, UW2_BA_MSG_PALACE_DEFECT_NO, UW2_BA_KIND_MSG,
                    NULL, 0u);
            st->step = 3;
        } else {
            ba_show(st, c, UW2_BA_MSG_PALACE_DEFECT_YES, UW2_BA_KIND_MSG,
                    NULL, 0u);
            st->step = 4;
        }
        return UW2_BA_OUT_STILL;
    }

    if (c->building == 6u && st->item == 1u) {   /* Guild Country Info: 86 */
        if (st->step != 1) {
            return ba_finish(st);
        }
        if (!yes) {
            ba_show(st, c, UW2_BA_MSG_GUILD_NO, UW2_BA_KIND_MSG, NULL, 0u);
            st->step = 2;
            return UW2_BA_OUT_STILL;
        }
        {
            const uint32_t g = uw2_ba_gold(c->slot);

            if (g < UW2_BA_GUILD_FEE) {
                ba_show(st, c, UW2_BA_MSG_GUILD_POOR, UW2_BA_KIND_MSG, NULL,
                        0u);
                st->step = 2;
                return UW2_BA_OUT_STILL;
            }
            uw2_ba_gold_store(c->slot, g - UW2_BA_GUILD_FEE);
        }
        st->kind = UW2_BA_KIND_VIEW;
        st->view = UW2_BA_VIEW_GUILD_COUNTRY;
        st->msg = 0u;
        st->text[0] = '\0';
        st->step = 10;
        return UW2_BA_OUT_STILL;
    }
    if (c->building != 11u) {
        return UW2_BA_OUT_DONE;
    }
    if (!yes) {
        return ba_finish(st);                    /* decline — back to the menu */
    }
    if (st->step != 1) {
        return ba_finish(st);
    }
    {
        const uint32_t g = uw2_ba_gold(c->slot);

        if (g < UW2_BA_FORTUNE_FEE) {
            ba_show(st, c, UW2_BA_MSG_FORTUNE_POOR, UW2_BA_KIND_MSG, NULL, 0u);
            st->step = 2;
            return UW2_BA_OUT_STILL;
        }
        uw2_ba_gold_store(c->slot, g - UW2_BA_FORTUNE_FEE);
        ba_show(st, c, UW2_BA_MSG_FORTUNE_SEAT, UW2_BA_KIND_MSG, NULL, 0u);
        st->step = 3;
        return UW2_BA_OUT_STILL;
    }
}

int uw2_ba_choose(uw2_ba_state *st, const uw2_ba_ctx *c, int index)
{
    if (st == NULL || c == NULL || !st->active ||
        st->kind != UW2_BA_KIND_CHOICE) {
        return UW2_BA_OUT_DONE;
    }
    if (st->pb.active) {                         /* Pub: Treat/Gossip/Hire */
        uw2_pb_env e;
        unsigned out;

        if (!ba_pb_env(&e, c, st)) {
            return ba_finish(st);
        }
        out = uw2_pb_choose(&st->pb, &e, index);
        return ba_pb_result(st, c, out);
    }
    if (st->sy.active) {                         /* Shipyard [D] */
        uw2_sy_env e;
        unsigned out;

        if (!ba_sy_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_sy_choose(&st->sy, &e, index);
        if (out == UW2_SY_OUT_DONE) {
            return ba_finish(st);
        }
        ba_sy_sync(st);
        return UW2_BA_OUT_STILL;
    }
    if (st->hb.active) {                         /* Harbor [D] */
        uw2_hb_env e;
        unsigned out;

        if (!ba_hb_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_hb_choose(&st->hb, &e, index);
        if (out == UW2_HB_OUT_DONE) {
            return ba_finish(st);
        }
        ba_hb_sync(st);
        return UW2_BA_OUT_STILL;
    }
    if (c->building == 4u && st->item == 1u &&
        st->choice_kind == UW2_BA_CHOICE_GOSSIP) {
        if (index == 0) {
            return ba_gossip_meet(st, c);        /* Meet `0x26C83` */
        }
        if (index == 1 && st->list_sailor < 120u) {
            uw2_pb_env e;                     /* Hire: common hiring [D] */

            if (!ba_pb_env(&e, c, st)) {
                return ba_gossip_to_list(st, c);
            }
            st->mode = UW2_BA_MODE_ITEM;
            st->active = 1;
            if (uw2_pb_begin_hire(&st->pb, &e, st->list_sailor, 0) ==
                UW2_PB_OUT_DONE) {
                return ba_gossip_to_list(st, c);
            }
            ba_pb_sync(st);
            return UW2_BA_OUT_STILL;
        }
        /* Cancel/unknown choice — back to the list. */
        return ba_gossip_to_list(st, c);
    }
    if (c->building != 6u || st->item != 1u) {
        return UW2_BA_OUT_DONE;
    }
    if (index < 0 || index > 5) {
        return ba_finish(st);                    /* Esc/0 — back to the menu */
    }
    st->nation = (unsigned)index;
    ba_show(st, c, UW2_BA_MSG_GUILD_PAY, UW2_BA_KIND_YN, NULL, 0u);
    st->step = 1;
    return UW2_BA_OUT_STILL;
}

int uw2_ba_list_select(uw2_ba_state *st, const uw2_ba_ctx *c, int index)
{
    const uint8_t *sa;
    unsigned id;
    unsigned idx;

    if (st == NULL || c == NULL || !st->active ||
        st->kind != UW2_BA_KIND_LIST) {
        return UW2_BA_OUT_DONE;
    }
    if (st->mk.active) {                         /* market [D] */
        uw2_mk_env e;
        unsigned out;

        if (!ba_mk_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_mk_list_select(&st->mk, &e, index);
        if (out == UW2_MK_OUT_DONE) {
            return ba_finish(st);
        }
        ba_mk_sync(st);
        return UW2_BA_OUT_STILL;
    }
    if (st->pb.active) {                         /* Pub [D] */
        uw2_pb_env e;
        unsigned out;

        if (!ba_pb_env(&e, c, st)) {
            return ba_finish(st);
        }
        out = uw2_pb_list_select(&st->pb, &e, index);
        return ba_pb_result(st, c, out);
    }
    if (st->sy.active) {                         /* Shipyard [D] */
        uw2_sy_env e;
        unsigned out;

        if (!ba_sy_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_sy_list_select(&st->sy, &e, index);
        if (out == UW2_SY_OUT_DONE) {
            return ba_finish(st);
        }
        ba_sy_sync(st);
        return UW2_BA_OUT_STILL;
    }
    if (st->hb.active) {                         /* Harbor [D] */
        uw2_hb_env e;
        unsigned out;

        if (!ba_hb_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_hb_list_select(&st->hb, &e, index);
        if (out == UW2_HB_OUT_DONE) {
            return ba_finish(st);
        }
        ba_hb_sync(st);
        return UW2_BA_OUT_STILL;
    }
    if (st->is.active) {                         /* Item Shop [D] */
        uw2_is_env e;
        unsigned out;

        if (!ba_is_env(&e, c)) {
            return ba_finish(st);
        }
        out = uw2_is_list_select(&st->is, &e, index);
        if (out == UW2_IS_OUT_DONE) {
            return ba_finish(st);
        }
        ba_is_sync(st);
        return UW2_BA_OUT_STILL;
    }
    if (c->building == 4u && st->item == 1u &&
        st->list_action == UW2_BA_LIST_ACTION_GOSSIP) {
        const unsigned hero_fleet = (unsigned)c->slot[
            UW2_BA_OFS_SAILOR + (size_t)c->hero * UW2_BA_SAILOR_SIZE +
            UW2_BA_SAILOR_FLEET];
        unsigned fleet;

        if (index < 0 || (unsigned)index >= st->list_count) {
            return ba_finish(st);                /* Esc — back to the menu */
        }
        st->list_sailor = (unsigned)st->list_ids[index];
        sa = c->slot + UW2_BA_OFS_SAILOR +
             (size_t)st->list_sailor * UW2_BA_SAILOR_SIZE;
        fleet = (unsigned)sa[UW2_BA_SAILOR_FLEET];
        if (fleet == hero_fleet) {
            ba_show(st, c,
                    UW2_BA_MSG_GOSSIP_FLEET + uw2_ba_random(c->rng, 3u),
                    UW2_BA_KIND_MSG, NULL, 0u);
            st->step = 101;
            return UW2_BA_OUT_STILL;
        }
        if (fleet >= 60u && fleet < UW2_BA_FLEET_LAST_PIRATE) {
            ba_show(st, c,
                    UW2_BA_MSG_GOSSIP_PIRATE + uw2_ba_random(c->rng, 2u),
                    UW2_BA_KIND_MSG, NULL, 0u);
            st->step = 102;
            return UW2_BA_OUT_STILL;
        }
        ba_show(st, c, UW2_BA_MSG_GOSSIP_ASK, UW2_BA_KIND_MSG, NULL, 0u);
        st->step = 103;
        return UW2_BA_OUT_STILL;
    }
    if (c->building != 11u || st->item != 3u) {
        return UW2_BA_OUT_DONE;
    }
    if (index < 0 || (unsigned)index >= st->list_count) {
        return ba_finish(st);                    /* Esc — back to the menu */
    }
    st->nation = (unsigned)index;                /* selected list record */
    id = (unsigned)st->list_ids[st->nation];
    sa = c->slot + UW2_BA_OFS_SAILOR + (size_t)id * UW2_BA_SAILOR_SIZE;
    idx = (unsigned)sa[0x1Bu] / UW2_BA_MATES_BAND;
    if (idx >= UW2_BA_MATES_BANDS) {
        idx = UW2_BA_MATES_BANDS - 1u;
    }
    ba_show(st, c, UW2_BA_MSG_MATES_LUCK + idx, UW2_BA_KIND_MSG, NULL, 0u);
    st->step = 31;
    return UW2_BA_OUT_STILL;
}

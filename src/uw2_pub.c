/* uw2_pub.c - Pub: Recruit/Dismiss Crew, Treat, Meet→Treat/Gossip/Hire.
 * [D] doc-first (session 25). Rules/sources are in the uw2_pub.h header.
 */
#include "uw2_pub.h"

#include <stdio.h>
#include <string.h>

#include "uw2_font.h" /* UW2_DS_OFFSET */

enum {
    PH_NONE = 0,
    PH_REC_WARN = 1,
    PH_REC_ASK,
    PH_REC_CALL,
    PH_REC_RESP,
    PH_REC_AMOUNT,
    PH_REC_LIST,
    PH_REC_NUM,
    PH_REC_YN,
    PH_REC_END,
    PH_DIS_LIST = 20,
    PH_DIS_NUM,
    PH_DIS_YN,
    PH_TR_NUM = 30,
    PH_TR_MSG,
    PH_TR_MAX0,
    PH_TR_END,
    PH_MEET_LIST = 40,
    PH_MEET_OWN,
    PH_MEET_PIRATE,
    PH_MEET_INTRO41,
    PH_MEET_INTRO42,
    PH_MEET_INTRO43,
    PH_MEET_MENU,
    PH_PATRON_TREAT_MSG = 50,
    PH_PATRON_TREAT_REFUSE,
    PH_PATRON_TREAT_46,
    PH_PATRON_TREAT_139,
    PH_PATRON_GOSSIP_MSG = 60,
    PH_HIRE_PROMPT = 70,
    PH_HIRE_RESULT,
    PH_HIRE_YN,
    PH_HIRE_DONE,
    PH_WAIT_TIP = 80,
    PH_WAIT_POOR,
    PH_WAIT_MENU,
    PH_WAIT_STORY_LIST,
    PH_WAIT_STORY_NONE,
    PH_WAIT_STORY_313,
    PH_WAIT_STORY_TYPE,
    PH_WAIT_GIFT_LIST,
    PH_WAIT_GIFT_NONE,
    PH_WAIT_GIFT_321,
    PH_WAIT_GIFT_REACT,
    PH_WAIT_GIFT_325,
    PH_WAIT_ASK_MENU,
    PH_WAIT_ASK_JOB,
    PH_WAIT_ASK_PORT,
    PH_WAIT_INV_NATION,
    PH_WAIT_INV_CLASS,
    PH_WAIT_INV_533,
    PH_WAIT_INV_537,
    PH_WAIT_INV_538,
    PH_WAIT_INV_536
};

/* Opt-in extension; 0 keeps the original three patron submenu items. */
static int pb_duel_enabled = 0;

void uw2_pb_set_duel_enabled(int enabled)
{
    pb_duel_enabled = enabled ? 1 : 0;
}

unsigned uw2_pb_patron_item_count(void)
{
    return UW2_PB_PATRON_ITEMS + (pb_duel_enabled ? 1u : 0u);
}

static unsigned pb_u16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static void pb_wr16(uint8_t *p, unsigned v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static uint32_t pb_gold(const uint8_t *slot)
{
    return (uint32_t)slot[UW2_PB_OFS_GOLD] |
           ((uint32_t)slot[UW2_PB_OFS_GOLD + 1u] << 8) |
           ((uint32_t)slot[UW2_PB_OFS_GOLD + 2u] << 16) |
           ((uint32_t)slot[UW2_PB_OFS_GOLD + 3u] << 24);
}

static void pb_gold_store(uint8_t *slot, uint32_t g)
{
    slot[UW2_PB_OFS_GOLD] = (uint8_t)(g & 0xFFu);
    slot[UW2_PB_OFS_GOLD + 1u] = (uint8_t)((g >> 8) & 0xFFu);
    slot[UW2_PB_OFS_GOLD + 2u] = (uint8_t)((g >> 16) & 0xFFu);
    slot[UW2_PB_OFS_GOLD + 3u] = (uint8_t)((g >> 24) & 0xFFu);
}

static unsigned pb_random(uint32_t *rng, unsigned bound)
{
    uint32_t seed;
    unsigned value;

    if (rng == NULL || bound == 0u) {
        return 0u;
    }
    seed = *rng * 0x41C64E6Du + 0x3039u;
    *rng = seed;
    value = (seed >> 16) & 0x7FFFu;
    return value % bound;
}

static unsigned pb_min(unsigned a, unsigned b)
{
    return (a < b) ? a : b;
}

/* --- strings and texts ---------------------------------------------------- */

typedef struct {
    const char *s;
    long v;
} pb_arg;

static const char *pb_skip_speaker(const char *s)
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

/* %s, %d, %u, %ld, %lu, %%. */
static void pb_fmt(const char *tpl, const pb_arg *args, unsigned nargs,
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
    p = pb_skip_speaker(tpl);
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

static const char *pb_template(const uw2_pb_env *e, unsigned num)
{
    if (e == NULL) {
        return NULL;
    }
    if (num >= 1000u) {
        return (e->msg2 != NULL) ? uw2_text_at(e->msg2, num - 1000u, 0) : NULL;
    }
    return (e->msg != NULL) ? uw2_text_at(e->msg, num, 0) : NULL;
}

static void pb_arg_s(pb_arg *a, const char *s)
{
    a->s = s;
    a->v = 0;
}

static void pb_arg_n(pb_arg *a, long v)
{
    a->s = NULL;
    a->v = v;
}

static void pb_show(uw2_pb_state *pb, const uw2_pb_env *e, unsigned num,
                    int kind, const pb_arg *args, unsigned nargs)
{
    pb->msg = num;
    pb->kind = kind;
    pb_fmt(pb_template(e, num), args, nargs, pb->text, sizeof pb->text);
}

static void pb_finish(uw2_pb_state *pb)
{
    pb->active = 0;
    pb->kind = UW2_PB_KIND_NONE;
    pb->phase = PH_NONE;
}

/* --- data ------------------------------------------------------------- */

static int pb_env_ok(const uw2_pb_env *e)
{
    return e != NULL && e->slot != NULL && e->hero < UW2_PB_SAILOR_COUNT &&
           e->port < 100u;
}

static const uint8_t *pb_meta(const uw2_pb_env *e)
{
    return e->slot + UW2_PB_OFS_META + (size_t)e->port * UW2_PB_META_SIZE;
}

static unsigned pb_economy(const uw2_pb_env *e)
{
    return pb_u16(pb_meta(e) + UW2_PB_META_ECON);
}

static void pb_sailor_name(const uint8_t *slot, unsigned id, char *out,
                           size_t cap)
{
    char a[10];
    char b[10];
    size_t na = 0u;
    size_t nb = 0u;

    if (out == NULL || cap == 0u) {
        return;
    }
    out[0] = '\0';
    if (slot == NULL || id >= UW2_PB_SAILOR_COUNT) {
        return;
    }
    {
        const uint8_t *sa = slot + UW2_PB_OFS_SAILOR +
                            (size_t)id * UW2_PB_SAILOR_SIZE;

        while (na < 9u && sa[UW2_PB_SAILOR_FIRST + na] != 0u) {
            a[na] = (char)sa[UW2_PB_SAILOR_FIRST + na];
            na++;
        }
        a[na] = '\0';
        while (nb < 9u && sa[UW2_PB_SAILOR_LAST + nb] != 0u) {
            b[nb] = (char)sa[UW2_PB_SAILOR_LAST + nb];
            nb++;
        }
        b[nb] = '\0';
    }
    if (na > 0u && nb > 0u) {
        (void)snprintf(out, cap, "%s %s", a, b);
    } else if (na > 0u) {
        (void)snprintf(out, cap, "%s", a);
    } else {
        (void)snprintf(out, cap, "%s", b);
    }
}

static const char *pb_ds_string(const uw2_pb_env *e, unsigned ds)
{
    if (e == NULL || e->image == NULL ||
        (size_t)UW2_DS_OFFSET + (size_t)ds + 1u > e->image_size) {
        return NULL;
    }
    return (const char *)(e->image + UW2_DS_OFFSET + ds);
}

static const char *pb_ds_table_name(const uw2_pb_env *e, unsigned table,
                                    unsigned idx, unsigned count)
{
    unsigned ptr;
    const uint8_t *p;

    if (e == NULL || e->image == NULL || idx >= count) {
        return NULL;
    }
    if ((size_t)UW2_DS_OFFSET + (size_t)table + 2u * idx + 2u >
        e->image_size) {
        return NULL;
    }
    p = e->image + UW2_DS_OFFSET + table + 2u * idx;
    ptr = pb_u16(p);
    return pb_ds_string(e, ptr);
}

const char *uw2_pb_drink_name(const uint8_t *image, size_t image_size,
                              unsigned index)
{
    uw2_pb_env e;

    memset(&e, 0, sizeof e);
    e.image = image;
    e.image_size = image_size;
    return pb_ds_table_name(&e, UW2_PB_DS_DRINKS, index, UW2_PB_DS_DRINKS_N);
}

unsigned uw2_pb_drink_price(const uint8_t *image, size_t image_size,
                            unsigned index)
{
    if (image == NULL || index >= UW2_PB_DS_DRINKS_N ||
        (size_t)UW2_DS_OFFSET + (size_t)UW2_PB_DS_DRINKPRICE + index +
                1u >
            image_size) {
        return 0u;
    }
    return (unsigned)image[UW2_DS_OFFSET + UW2_PB_DS_DRINKPRICE + index];
}

static const char *pb_ability_name(const uw2_pb_env *e, unsigned idx)
{
    const char *p;
    size_t left;

    if (e == NULL || e->image == NULL || idx >= UW2_PB_DS_ABILITY_N) {
        return NULL;
    }
    if ((size_t)UW2_DS_OFFSET + UW2_PB_DS_ABILITIES >= e->image_size) {
        return NULL;
    }
    p = (const char *)(e->image + UW2_DS_OFFSET + UW2_PB_DS_ABILITIES);
    left = e->image_size - (size_t)UW2_DS_OFFSET - UW2_PB_DS_ABILITIES;
    while (idx > 0u && left > 0u) {
        while (left > 0u && *p != '\0') {
            p++;
            left--;
        }
        if (left > 0u) {
            p++;
            left--;
        }
        idx--;
    }
    return (left > 0u) ? p : NULL;
}

static const char *pb_duty_name(const uw2_pb_env *e, unsigned idx)
{
    return pb_ds_table_name(e, UW2_PB_DS_DUTIES, idx, UW2_PB_DS_DUTY_N);
}

static const char *pb_class_name(const uw2_pb_env *e, unsigned fleet_id,
                                 char *fallback, size_t cap)
{
    unsigned rem = fleet_id % 10u;
    unsigned cls = (rem == 0u) ? 0u : (rem / 5u + 1u);
    const char *s = NULL;

    if (e->menubank != NULL) {
        s = uw2_text_at(e->menubank, UW2_PB_MENU_CLASS, cls);
    }
    if (s == NULL) {
        static const char *names[3] = {
            "Fleet", "Merchant Fleet", "Battle Fleet"
        };
        s = (cls < 3u) ? names[cls] : names[0];
    }
    (void)snprintf(fallback, cap, "%s", s);
    return fallback;
}

/* --- local sailors -------------------------------------------------- */

static unsigned pb_collect_sailors(const uw2_pb_env *e, int pub,
                                   unsigned *ids, unsigned max)
{
    const uint8_t *slot = e->slot;
    unsigned hero_fleet;
    const uint8_t *portrec;
    unsigned n = 0u;
    unsigned id;

    if (!pb_env_ok(e)) {
        return 0u;
    }
    hero_fleet = (unsigned)slot[UW2_PB_OFS_SAILOR +
                               (size_t)e->hero * UW2_PB_SAILOR_SIZE +
                               UW2_PB_SAILOR_FLEET];
    portrec = slot + UW2_PB_OFS_PORTMETA + (size_t)e->port * UW2_PB_PORT_SIZE;
    for (id = 0u; id < UW2_PB_SAILOR_COUNT && n < max; id++) {
        const uint8_t *sa;
        unsigned fleet;
        int own, at_port, fleet_here = 0;

        if (id == e->hero) {
            continue;
        }
        sa = slot + UW2_PB_OFS_SAILOR + (size_t)id * UW2_PB_SAILOR_SIZE;
        if ((sa[UW2_PB_SAILOR_STATUS] & UW2_PB_STATUS_ELIG) == 0u) {
            continue;
        }
        if (((sa[UW2_PB_SAILOR_PERS] & UW2_PB_PERS_PUB) != 0u) !=
            (pub != 0)) {
            continue;
        }
        fleet = (unsigned)sa[UW2_PB_SAILOR_FLEET];
        own = (fleet == hero_fleet);
        at_port = ((unsigned)sa[UW2_PB_SAILOR_PORT] == e->port);
        if (!own && !at_port && fleet < UW2_PB_FLEET_LAST_PIRATE) {
            const uint8_t *fr = slot + UW2_PB_OFS_FLEETS +
                                (size_t)fleet * UW2_PB_FLEET_SIZE;

            if ((fr[0x29] & 0x10u) != 0u &&
                pb_u16(fr) == pb_u16(portrec) &&
                pb_u16(fr + 2u) == pb_u16(portrec + 2u)) {
                fleet_here = 1;
            }
        }
        if (!own && !at_port && !fleet_here) {
            continue;
        }
        ids[n++] = id;
    }
    return n;
}

/* --- ships ------------------------------------------------------------ */

/* Collect the hero's active ships. keep_old != 0 — do not touch ship_old
 * (for the Recruit Crew allocation screen). */
static unsigned pb_gather_ships(uw2_pb_state *pb, const uw2_pb_env *e,
                                int keep_old)
{
    const uint8_t *slot = e->slot;
    unsigned fleet_id;
    const uint8_t *fl;
    unsigned n = 0u;
    unsigned i;

    fleet_id = (unsigned)slot[UW2_PB_OFS_SAILOR +
                             (size_t)e->hero * UW2_PB_SAILOR_SIZE + 0x24u];
    if (fleet_id >= 70u) {
        return 0u;
    }
    fl = slot + UW2_PB_OFS_FLEETS + (size_t)fleet_id * UW2_PB_FLEET_SIZE;
    for (i = 0u; i < 10u; i++) {
        const uint8_t *ss = fl + UW2_PB_FLEET_SHIPS +
                            (size_t)i * UW2_PB_SHIP_SLOT;
        const uint8_t *inst;
        unsigned bunks;

        if (ss[0] == 0xFFu || (ss[8] & UW2_PB_SHIP_ON_MASK) != UW2_PB_SHIP_ON) {
            continue;
        }
        if (ss[7] >= 0xFFu) {
            continue;
        }
        inst = slot + UW2_PB_OFS_SHIPINST +
               (size_t)ss[7] * UW2_PB_SHIP_SIZE;
        bunks = pb_u16(inst + UW2_PB_SHIP_BUNKS);
        pb->ship_slot[n] = i;
        pb->ship_bunks[n] = bunks;
        pb->ship_crew[n] = pb_u16(ss);
        if (!keep_old) {
            pb->ship_old[n] = pb->ship_crew[n];
        }
        n++;
    }
    pb->ship_n = n;
    return n;
}

static void pb_ship_name(const uw2_pb_env *e, unsigned ship_slot, char *out,
                         size_t cap)
{
    unsigned fleet_id = (unsigned)e->slot[UW2_PB_OFS_SAILOR +
                                          (size_t)e->hero *
                                              UW2_PB_SAILOR_SIZE + 0x24u];
    const uint8_t *fl = e->slot + UW2_PB_OFS_FLEETS +
                        (size_t)fleet_id * UW2_PB_FLEET_SIZE;
    const uint8_t *ss = fl + UW2_PB_FLEET_SHIPS +
                        (size_t)ship_slot * UW2_PB_SHIP_SLOT;
    const uint8_t *inst = e->slot + UW2_PB_OFS_SHIPINST +
                          (size_t)ss[7] * UW2_PB_SHIP_SIZE;
    size_t n = 0u;

    while (n + 1u < cap && n < 9u && inst[n] != 0u) {
        out[n] = (char)inst[n];
        n++;
    }
    out[n] = '\0';
}

/* List rows 7: name (17) + «%4d/%4d» (crew/berths). */
static void pb_fill_ship_list(uw2_pb_state *pb, const uw2_pb_env *e)
{
    unsigned i;

    memset(pb->list_labels, 0, sizeof pb->list_labels);
    for (i = 0u; i < pb->ship_n && i < UW2_PB_MAX_LABELS; i++) {
        char nm[16];

        pb_ship_name(e, pb->ship_slot[i], nm, sizeof nm);
        (void)snprintf(pb->list_labels[i], sizeof pb->list_labels[i],
                       "%-17s%4u/%4u", nm, pb->ship_crew[i],
                       pb->ship_bunks[i]);
        pb->list_ids[i] = i;
    }
    pb->kind = UW2_PB_KIND_LIST;
    pb->list_type = 7u;
    pb->list_count = pb->ship_n;
    pb->list_cursor = 0u;
    pb->list_scroll = 0u;
    pb->msg = 0u;
    pb->text[0] = '\0';
    pb->input_max = 0u;
}

static void pb_write_crew(const uw2_pb_env *e, unsigned ship_slot,
                          unsigned crew)
{
    unsigned fleet_id = (unsigned)e->slot[UW2_PB_OFS_SAILOR +
                                          (size_t)e->hero *
                                              UW2_PB_SAILOR_SIZE + 0x24u];
    uint8_t *fl = e->slot + UW2_PB_OFS_FLEETS +
                  (size_t)fleet_id * UW2_PB_FLEET_SIZE;
    uint8_t *ss = fl + UW2_PB_FLEET_SHIPS + (size_t)ship_slot * UW2_PB_SHIP_SLOT;

    pb_wr16(ss, crew);
}

/* --- common hire (0x26EEE / 0x2C4EE) ------------------------------------ */

/* Evaluate hiring the selected sailor; fill hire_result (0..3 failure, 4 success)
 * and hire_wage. RNG is touched only with positive successOutcomes. */
static void pb_hire_eval(uw2_pb_state *pb, const uw2_pb_env *e)
{
    const uint8_t *sa = e->slot + UW2_PB_OFS_SAILOR +
                        (size_t)pb->patron * UW2_PB_SAILOR_SIZE;
    const uint8_t *hero = e->slot + UW2_PB_OFS_SAILOR +
                          (size_t)e->hero * UW2_PB_SAILOR_SIZE;
    unsigned i;
    int roster_free = 0;
    unsigned best_idx = 0u;
    unsigned best;
    unsigned sailor_score;
    unsigned player_score;
    unsigned rank;
    unsigned threshold;
    unsigned roll;

    for (i = 0u; i < UW2_PB_ROSTER_N; i++) {
        if (e->slot[UW2_PB_OFS_ROSTER + i] == 0xFFu) {
            roster_free = 1;
            break;
        }
    }
    if (sa[UW2_PB_SAILOR_DUTY] != 0u) {
        pb->hire_result = 0u;                    /* 49 */
        return;
    }
    if (!roster_free) {
        pb->hire_result = 1u;                    /* 140 */
        return;
    }
    if (pb->pub && sa[UW2_PB_SAILOR_LOYAL] <= 30u) {
        pb->hire_result = 2u;                    /* 141 */
        return;
    }
    for (i = 1u; i < 7u; i++) {
        if (sa[UW2_PB_SAILOR_ATTR + i] >
            sa[UW2_PB_SAILOR_ATTR + best_idx]) {
            best_idx = i;
        }
    }
    best = (unsigned)sa[UW2_PB_SAILOR_ATTR + best_idx];
    sailor_score = ((unsigned)sa[UW2_PB_SAILOR_NAVL] +
                    (unsigned)sa[UW2_PB_SAILOR_BATL]) * best;
    player_score = ((unsigned)hero[UW2_PB_SAILOR_NAVL] +
                    (unsigned)hero[UW2_PB_SAILOR_BATL]) *
                   (unsigned)hero[UW2_PB_SAILOR_ATTR + best_idx];
    rank = (unsigned)e->slot[UW2_PB_OFS_FAME +
                             (size_t)e->hero * UW2_PB_FAME_SIZE +
                             UW2_PB_FAME_RANK];
    threshold = player_score + (player_score * rank) / 10u;
    /* MAIN.EXE 0x26FD3..0x26FE0: random(20) is always taken (even if the threshold
     * is certainly unreachable), then random(20)+score >= threshold → 145. */
    roll = pb_random(e->rng, 20u);
    if ((unsigned)(roll + sailor_score) >= threshold) {
        pb->hire_result = 3u;
        return;
    }
    pb->hire_result = 4u;
    pb->hire_wage = 10u * pb_min(20u, sailor_score / 400u +
                                         pb_random(e->rng, 3u) + 1u);
}

static void pb_hire_apply(uw2_pb_state *pb, const uw2_pb_env *e)
{
    uint8_t *slot = e->slot;
    uint8_t *sa = slot + UW2_PB_OFS_SAILOR +
                  (size_t)pb->patron * UW2_PB_SAILOR_SIZE;
    unsigned i;
    unsigned hero_fleet = (unsigned)slot[UW2_PB_OFS_SAILOR +
                                         (size_t)e->hero *
                                             UW2_PB_SAILOR_SIZE + 0x24u];
    unsigned loy = (unsigned)sa[UW2_PB_SAILOR_LOYAL] + 10u;

    for (i = 0u; i < UW2_PB_ROSTER_N; i++) {
        if (slot[UW2_PB_OFS_ROSTER + i] == 0xFFu) {
            break;
        }
    }
    if (i >= UW2_PB_ROSTER_N) {
        return;
    }
    slot[UW2_PB_OFS_ROSTER + i] = (uint8_t)pb->patron;
    slot[UW2_PB_OFS_WAGES + i] = (uint8_t)(pb->hire_wage / 10u);
    sa[UW2_PB_SAILOR_LOYAL] = (uint8_t)((loy > 100u) ? 100u : loy);
    sa[UW2_PB_SAILOR_PORT] = 0xFFu;
    sa[UW2_PB_SAILOR_FLEET] = (uint8_t)hero_fleet;
    sa[UW2_PB_SAILOR_DUTY] = (uint8_t)UW2_PB_DUTY_NAV;
}

/* Start the common hire of the selected sailor: 48, then 142/49/140/141/145.
 * pub=1 — Pub patron (loyalty > 30 and return to its submenu), pub=0 —
 * Lodge Gossip (no loyalty threshold, then return to the list). */
static void pb_start_hire(uw2_pb_state *pb, const uw2_pb_env *e,
                          unsigned sailor, int pub)
{
    pb->pub = pub;
    pb->patron = sailor;
    pb_hire_eval(pb, e);
    pb_show(pb, e, UW2_PB_MSG_HIRE_PROMPT, UW2_PB_KIND_MSG, NULL, 0u);
    pb->phase = PH_HIRE_PROMPT;
}

/* --- menus/lists -------------------------------------------------------- */

static void pb_open_patron_list(uw2_pb_state *pb, const uw2_pb_env *e)
{
    unsigned i;

    pb->patron_n = pb_collect_sailors(e, 1, pb->patron_ids,
                                      UW2_PB_MAX_PATRONS);
    memset(pb->list_labels, 0, sizeof pb->list_labels);
    for (i = 0u; i < pb->patron_n && i < UW2_PB_MAX_LABELS; i++) {
        pb_sailor_name(e->slot, pb->patron_ids[i], pb->list_labels[i],
                       sizeof pb->list_labels[i]);
        pb->list_ids[i] = i;
    }
    pb->kind = UW2_PB_KIND_LIST;
    pb->list_type = 6u;
    pb->list_count = pb->patron_n;
    pb->list_cursor = 0u;
    pb->list_scroll = 0u;
    pb->msg = 0u;
    pb->text[0] = '\0';
    pb->input_max = 0u;
    pb->phase = PH_MEET_LIST;
}

static void pb_open_submenu(uw2_pb_state *pb)
{
    pb->kind = UW2_PB_KIND_CHOICE;
    pb->choice_record = UW2_PB_MENU_PATRON;
    pb->choice_items = uw2_pb_patron_item_count();
    pb->choice_order = 0u;
    pb->choice_mask = 0u;
    pb->choice_epoch++;
    pb->phase = PH_MEET_MENU;
    pb->input_max = 0u;
}

/* Show the submenu after a sub-action; the result text stays. */
static void pb_back_to_submenu(uw2_pb_state *pb)
{
    pb->kind = UW2_PB_KIND_CHOICE;
    pb->choice_record = UW2_PB_MENU_PATRON;
    pb->choice_items = uw2_pb_patron_item_count();
    pb->choice_order = 0u;
    pb->choice_mask = 0u;
    pb->choice_epoch++;
    pb->phase = PH_MEET_MENU;
    pb->input_max = 0u;
}

/* --- Recruit Crew ------------------------------------------------------- */

static void pb_recruit_finish(uw2_pb_state *pb, const uw2_pb_env *e,
                              int refund)
{
    unsigned i;
    unsigned placed;

    if (refund) {
        unsigned left = pb_min(pb->hired, pb->placing);
        uint32_t g = pb_gold(e->slot) + pb->price * left;

        if (g > UW2_PB_GOLD_MAX) {
            g = UW2_PB_GOLD_MAX;
        }
        pb_gold_store(e->slot, g);
    }
    placed = (pb->hired > pb->placing) ? (pb->hired - pb->placing) : 0u;
    /* health of ships that received new men: average with 60 */
    for (i = 0u; i < pb->ship_n; i++) {
        if (pb->ship_crew[i] > pb->ship_old[i]) {
            uint8_t *prov = e->slot + UW2_PB_OFS_PROV +
                            (size_t)pb->ship_slot[i] * UW2_PB_PROV_SIZE;
            unsigned oldc = pb->ship_old[i];
            unsigned newc = pb->ship_crew[i];
            unsigned health = (unsigned)prov[UW2_PB_PROV_HEALTH];
            unsigned nh = (oldc * health + (newc - oldc) * 60u) / newc;

            prov[UW2_PB_PROV_HEALTH] = (uint8_t)nh;
        }
    }
    if (placed > 0u) {
        e->slot[UW2_PB_OFS_DAYFLAGS] |= UW2_PB_DAY_RECRUIT;
    }
    pb_finish(pb);
}

static void pb_recruit_call(uw2_pb_state *pb, const uw2_pb_env *e)
{
    unsigned econ = pb_economy(e);
    unsigned e_ent = (e->visit != NULL) ? e->visit->enthusiasm : 0u;
    unsigned rank = (unsigned)e->slot[UW2_PB_OFS_FAME +
                                      (size_t)e->hero * UW2_PB_FAME_SIZE +
                                      UW2_PB_FAME_RANK];
    uint32_t gold = pb_gold(e->slot);
    unsigned avail;

    pb->price = econ / 20u + 5u;
    avail = pb_min((e_ent * econ) / 500u, (rank + 1u) * e_ent);
    pb->available = avail;
    pb->maximum = pb_min(avail, pb_min(pb->free_capacity,
                                       (pb->price > 0u) ? gold / pb->price
                                                        : 0u));
    pb_show(pb, e, UW2_PB_MSG_REC_CALL, UW2_PB_KIND_MSG, NULL, 0u);
    pb->phase = PH_REC_CALL;
}

static void pb_recruit_begin(uw2_pb_state *pb, const uw2_pb_env *e)
{
    uint32_t gold = pb_gold(e->slot);
    unsigned ent = (e->visit != NULL) ? e->visit->enthusiasm : 0u;

    pb_gather_ships(pb, e, 0);
    pb->free_capacity = 0u;
    for (unsigned i = 0u; i < pb->ship_n; i++) {
        if (pb->ship_bunks[i] > pb->ship_crew[i]) {
            pb->free_capacity += pb->ship_bunks[i] - pb->ship_crew[i];
        }
    }
    pb->pub = 1;
    if (pb->free_capacity == 0u) {
        pb_show(pb, e, UW2_PB_MSG_REC_FULL, UW2_PB_KIND_MSG, NULL, 0u);
        pb->phase = PH_REC_END;
        return;
    }
    if (gold < 10u) {
        pb_show(pb, e, UW2_PB_MSG_REC_POOR, UW2_PB_KIND_MSG, NULL, 0u);
        pb->phase = PH_REC_END;
        return;
    }
    if (ent < 30u) {
        pb_show(pb, e, UW2_PB_MSG_REC_WARN, UW2_PB_KIND_MSG, NULL, 0u);
        pb->phase = PH_REC_WARN;
        return;
    }
    pb_recruit_call(pb, e);
}

static void pb_recruit_amount(uw2_pb_state *pb, const uw2_pb_env *e,
                              uint32_t value)
{
    if (value == 0u) {
        pb_finish(pb);
        return;
    }
    pb_gold_store(e->slot, pb_gold(e->slot) - (uint32_t)pb->price * value);
    pb->hired = (unsigned)value;
    pb->placing = (unsigned)value;
    pb_gather_ships(pb, e, 0);
    if (pb->ship_n == 0u) {
        /* should not happen: free capacity was > 0 */
        pb_gold_store(e->slot, pb_gold(e->slot) +
                                      (uint32_t)pb->price * value);
        pb_finish(pb);
        return;
    }
    pb_fill_ship_list(pb, e);
    /* pb_fill_ship_list resets phase/msg; we set our own phase */
    pb->phase = PH_REC_LIST;
}

/* --- other commands ----------------------------------------------------- */

static void pb_treat_begin(uw2_pb_state *pb, const uw2_pb_env *e)
{
    unsigned idx = (unsigned)pb_meta(e)[UW2_PB_META_BAR];
    const char *name = uw2_pb_drink_name(e->image, e->image_size, idx);
    unsigned price = uw2_pb_drink_price(e->image, e->image_size, idx);
    uint32_t gold = pb_gold(e->slot);
    unsigned maximum;

    pb->pub = 1;
    pb->price = price;
    if (price == 0u) {
        price = 1u;
        pb->price = price;
    }
    maximum = pb_min(50u, gold / price);
    pb->maximum = maximum;
    {
        pb_arg args[3];
        const char *unit = (price == 1u) ? "piece" : "pieces";

        pb_arg_s(&args[0], (name != NULL) ? name : "");
        pb_arg_n(&args[1], (long)price);
        pb_arg_s(&args[2], unit);
        if (maximum == 0u) {
            pb_show(pb, e, UW2_PB_MSG_TREAT_P19, UW2_PB_KIND_MSG, args, 3u);
            pb->phase = PH_TR_MAX0;
        } else {
            pb_show(pb, e, UW2_PB_MSG_TREAT_P19, UW2_PB_KIND_NUM, args, 3u);
            pb->input_max = maximum;
            pb->phase = PH_TR_NUM;
        }
    }
}

static void pb_treat_input(uw2_pb_state *pb, const uw2_pb_env *e,
                           uint32_t value)
{
    uint32_t gold;
    unsigned econ;
    unsigned strength;
    unsigned charm;
    unsigned gain;
    unsigned ent;
    unsigned i;
    unsigned high, high_idx;
    unsigned trade, piracy, adventure;
    const uint8_t *fame;
    char first[10];
    char last[10];
    pb_arg args[3];

    if (value == 0u) {
        pb_finish(pb);
        return;
    }
    gold = pb_gold(e->slot) - (uint32_t)pb->price * value;
    pb_gold_store(e->slot, gold);
    econ = pb_economy(e);
    if (econ == 0u) {
        econ = 1u;
    }
    strength = ((unsigned)value * 200u) / econ;
    charm = (unsigned)e->slot[UW2_PB_OFS_SAILOR +
                              (size_t)e->hero * UW2_PB_SAILOR_SIZE +
                              UW2_PB_SAILOR_CHARM];
    gain = (strength * charm) / 10u;
    ent = (e->visit != NULL) ? e->visit->enthusiasm : 0u;
    ent += gain;
    if (ent > 100u) {
        ent = 100u;
    }
    if (e->visit != NULL) {
        e->visit->enthusiasm = ent;
        e->visit->valid = 1;
    }
    fame = e->slot + UW2_PB_OFS_FAME +
           (size_t)e->hero * UW2_PB_FAME_SIZE;
    trade = pb_u16(fame);
    piracy = pb_u16(fame + 2u);
    adventure = pb_u16(fame + 4u);
    high = trade;
    high_idx = 0u;
    if (piracy > high) {
        high = piracy;
        high_idx = 1u;
    }
    if (adventure > high) {
        high = adventure;
        high_idx = 2u;
    }
    for (i = 0u; i < 10u; i++) {
        first[i] = (char)e->slot[UW2_PB_OFS_SAILOR +
                                 (size_t)e->hero * UW2_PB_SAILOR_SIZE + i];
        last[i] = (char)e->slot[UW2_PB_OFS_SAILOR +
                               (size_t)e->hero * UW2_PB_SAILOR_SIZE + 9u + i];
    }
    first[9] = '\0';
    last[9] = '\0';
    if (high < 1000u) {
        pb_show(pb, e, UW2_PB_MSG_TREAT_FAME0, UW2_PB_KIND_MSG, NULL, 0u);
    } else if (high < 5000u) {
        const char *title = NULL;

        if (e->menubank != NULL) {
            title = uw2_text_at(e->menubank, UW2_PB_MENU_FAME, high_idx);
        }
        if (title == NULL) {
            static const char *names[3] = {
                "Merchant", "Pirate", "Adventurer"
            };
            title = names[high_idx];
        }
        pb_arg_s(&args[0], title);
        pb_arg_s(&args[1], first);
        pb_arg_s(&args[2], last);
        pb_show(pb, e, UW2_PB_MSG_TREAT_FAME1, UW2_PB_KIND_MSG, args, 3u);
    } else {
        pb_arg_s(&args[0], first);
        pb_arg_s(&args[1], last);
        pb_show(pb, e, UW2_PB_MSG_TREAT_FAME2, UW2_PB_KIND_MSG, args, 2u);
    }
    pb->phase = PH_TR_MSG;
}

static void pb_meet_gossip_text(uw2_pb_state *pb, const uw2_pb_env *e)
{
    unsigned p = (unsigned)e->port + pb_random(e->rng, 8u);
    unsigned sub;
    const char *drink_name;
    char pn[24];
    const uint8_t *portrec;

    if (p > 99u) {
        p = 99u;
    }
    sub = pb_random(e->rng, 4u);
    if (sub > p) {
        sub = p;
    }
    p -= sub;
    if (p == (unsigned)e->port) {
        unsigned idx = (unsigned)pb_meta(e)[UW2_PB_META_BAR];

        drink_name = uw2_pb_drink_name(e->image, e->image_size, idx);
        {
            pb_arg a;

            pb_arg_s(&a, (drink_name != NULL) ? drink_name : "");
            pb_show(pb, e, UW2_PB_MSG_MEET_DRINK, UW2_PB_KIND_MSG, &a, 1u);
        }
        return;
    }
    {
        unsigned id;
        const uint8_t *who = NULL;

        for (id = 0u; id < UW2_PB_SAILOR_COUNT; id++) {
            const uint8_t *sa = e->slot + UW2_PB_OFS_SAILOR +
                                (size_t)id * UW2_PB_SAILOR_SIZE;

            if ((unsigned)sa[UW2_PB_SAILOR_PORT] == p &&
                (sa[UW2_PB_SAILOR_STATUS] & UW2_PB_STATUS_ELIG) != 0u) {
                who = sa;
                break;
            }
        }
        portrec = e->slot + UW2_PB_OFS_PORTMETA +
                  (size_t)p * UW2_PB_PORT_SIZE;
        {
            size_t n = 0u;

            while (n + 1u < sizeof pn && n < 19u &&
                   portrec[4u + n] != 0u) {
                pn[n] = (char)portrec[4u + n];
                n++;
            }
            pn[n] = '\0';
        }
        if (who != NULL) {
            pb_arg args[2];

            pb_arg_s(&args[0], (const char *)(who + 9));
            pb_arg_s(&args[1], pn);
            pb_show(pb, e, UW2_PB_MSG_MEET_SAILOR, UW2_PB_KIND_MSG, args,
                    2u);
        } else {
            pb_arg a;

            pb_arg_s(&a, pn);
            pb_show(pb, e, UW2_PB_MSG_MEET_NONE, UW2_PB_KIND_MSG, &a, 1u);
        }
    }
}

static void pb_patron_treat_choose(uw2_pb_state *pb, const uw2_pb_env *e)
{
    const uint8_t *sa = e->slot + UW2_PB_OFS_SAILOR +
                        (size_t)pb->patron * UW2_PB_SAILOR_SIZE;
    const uint8_t *hero = e->slot + UW2_PB_OFS_SAILOR +
                          (size_t)e->hero * UW2_PB_SAILOR_SIZE;
    unsigned idx = (unsigned)pb_meta(e)[UW2_PB_META_BAR];
    unsigned price = uw2_pb_drink_price(e->image, e->image_size, idx);
    uint32_t gold = pb_gold(e->slot);
    unsigned loy, gain;
    unsigned pers, hero_pers;
    int match;
    unsigned i;
    unsigned best_idx = 0u;
    unsigned best;

    if (price == 0u) {
        price = 1u;
    }
    if (gold < price) {
        pb_show(pb, e, UW2_PB_MSG_TREAT_NOGOLD, UW2_PB_KIND_MSG, NULL, 0u);
        pb->phase = PH_PATRON_TREAT_REFUSE;
        return;
    }
    pb_gold_store(e->slot, gold - price);
    pers = (unsigned)sa[UW2_PB_SAILOR_PERS];
    hero_pers = (unsigned)hero[UW2_PB_SAILOR_PERS];
    match = ((pers & 3u) == (hero_pers & 3u));
    gain = 6u * (((pers & UW2_PB_PERS_GROUP) != 0u) ? 2u : 1u) *
           (match ? 3u : 1u);
    loy = (unsigned)sa[UW2_PB_SAILOR_LOYAL];
    loy += gain;
    if (loy > 100u) {
        loy = 100u;
    }
    {
        uint8_t *wsa = e->slot + UW2_PB_OFS_SAILOR +
                       (size_t)pb->patron * UW2_PB_SAILOR_SIZE;

        wsa[UW2_PB_SAILOR_LOYAL] = (uint8_t)loy;
    }
    for (i = 1u; i < 5u; i++) {
        if (sa[UW2_PB_SAILOR_ATTR + i] >
            sa[UW2_PB_SAILOR_ATTR + best_idx]) {
            best_idx = i;
        }
    }
    best = (unsigned)sa[UW2_PB_SAILOR_ATTR + best_idx];
    {
        unsigned fleet = (unsigned)sa[UW2_PB_SAILOR_FLEET];
        int pirate = (fleet >= UW2_PB_FLEET_PIRATE0 &&
                      fleet < UW2_PB_FLEET_LAST_PIRATE);
        const char *an = pb_ability_name(e, best_idx);

        pb_show(pb, e,
                pirate ? UW2_PB_MSG_TREAT_861
                       : (match ? UW2_PB_MSG_TREAT_ME : UW2_PB_MSG_TREAT_NO),
                UW2_PB_KIND_MSG, NULL, 0u);
        pb->treat_extra = (loy > 30u && best > 75u) ? 1u : 0u;
        (void)snprintf(pb->treat_best, sizeof pb->treat_best, "%s",
                       (an != NULL) ? an : "");
    }
    pb->phase = PH_PATRON_TREAT_MSG;
}

static void pb_meet_begin(uw2_pb_state *pb, const uw2_pb_env *e)
{
    pb->pub = 1;
    pb_open_patron_list(pb, e);
    if (pb->patron_n == 0u) {
        unsigned ent = (e->visit != NULL) ? e->visit->enthusiasm : 0u;

        pb_show(pb, e, (ent >= 50u) ? UW2_PB_MSG_LOUNGE_TIP
                                    : UW2_PB_MSG_NOBODY,
                UW2_PB_KIND_MSG, NULL, 0u);
        pb->phase = PH_REC_END; /* just wait for a key and finish */
    }
}

/* --- waitress (waitresses.md; MENU 13/14/44/45) ---------------------- */

static uint8_t *pb_wait_record(const uw2_pb_env *e, unsigned idx)
{
    return e->slot + UW2_PB_OFS_WAITRESS +
           (size_t)idx * UW2_PB_WAITRESS_SIZE;
}

static void pb_waitress_name(const uw2_pb_env *e, unsigned idx, char *out,
                             size_t cap)
{
    const uint8_t *w = pb_wait_record(e, idx);
    size_t n = 0u;

    if (out == NULL || cap == 0u) {
        return;
    }
    out[0] = '\0';
    while (n + 1u < cap && n < UW2_PB_W_PORT && w[n] != 0u) {
        out[n] = (char)w[n];
        n++;
    }
    out[n] = '\0';
}

static int pb_waitress_find(const uw2_pb_env *e, unsigned *idx)
{
    unsigned i;

    if (!pb_env_ok(e) || idx == NULL) {
        return 0;
    }
    for (i = 0u; i < UW2_PB_WAITRESS_N; i++) {
        const uint8_t *w = pb_wait_record(e, i);

        if ((unsigned)w[UW2_PB_W_PORT] != e->port) {
            continue;
        }
        if ((w[UW2_PB_W_FLAGS] & UW2_PB_W_F_ELIG) == 0u ||
            (w[UW2_PB_W_FLAGS] & UW2_PB_W_F_CARLOTTA) != 0u) {
            continue;
        }
        *idx = i;
        return 1;
    }
    return 0;
}

static void pb_open_wait_menu(uw2_pb_state *pb)
{
    pb->kind = UW2_PB_KIND_CHOICE;
    pb->choice_record = UW2_PB_MENU_WAITRESS;
    pb->choice_items = 4u;
    pb->choice_order = 0u;
    pb->choice_mask = 0u;
    pb->choice_epoch++;
    pb->phase = PH_WAIT_MENU;
    pb->input_max = 0u;
}

static void pb_open_ask_menu(uw2_pb_state *pb, const uw2_pb_env *e)
{
    pb_show(pb, e, UW2_PB_MSG_ASK_INTRO, UW2_PB_KIND_CHOICE, NULL, 0u);
    pb->choice_record = UW2_PB_MENU_ASK;
    pb->choice_items = 2u;
    pb->choice_order = 0u;
    pb->choice_mask = (e->slot[UW2_PB_OFS_STORY_SEC] != 0u &&
                       e->slot[UW2_PB_OFS_STORY_SUB] != 0u)
                          ? 0u
                          : 1u;
    pb->choice_epoch++;
    pb->phase = PH_WAIT_ASK_MENU;
    pb->input_max = 0u;
}

static void pb_story_begin(uw2_pb_state *pb, const uw2_pb_env *e)
{
    unsigned n = 0u;
    unsigned i;

    for (i = 0u; i < UW2_PB_DISC_N; i++) {
        const uint8_t *d = e->slot + UW2_PB_OFS_DISC +
                           (size_t)i * UW2_PB_DISC_SIZE;
        const unsigned flags = d[UW2_PB_DISC_FLAGS];

        if ((flags & UW2_PB_DISC_HIDDEN) != 0u ||
            (flags & UW2_PB_DISC_KNOWN) == 0u) {
            continue;
        }
        if (n >= UW2_PB_MAX_LABELS) {
            break;
        }
        pb->list_ids[n] = i;
        (void)snprintf(pb->list_labels[n], sizeof pb->list_labels[n],
                       "Discovery %u", i + 1u);
        n++;
    }
    if (n == 0u) {
        pb_show(pb, e, UW2_PB_MSG_STORY_NONE, UW2_PB_KIND_MSG, NULL, 0u);
        pb->phase = PH_WAIT_STORY_NONE;
        return;
    }
    pb->kind = UW2_PB_KIND_LIST;
    pb->list_type = 0x92u;                       /* Discoveries, Info-list */
    pb->list_count = n;
    pb->list_cursor = 0u;
    pb->list_scroll = 0u;
    pb->msg = 0u;
    pb->text[0] = '\0';
    pb->input_max = 0u;
    pb->phase = PH_WAIT_STORY_LIST;
}

static void pb_story_select(uw2_pb_state *pb, const uw2_pb_env *e,
                            unsigned disc)
{
    const uint8_t *d = e->slot + UW2_PB_OFS_DISC +
                       (size_t)disc * UW2_PB_DISC_SIZE;
    uint8_t *w = pb_wait_record(e, pb->waitress);
    const unsigned flags = d[UW2_PB_DISC_FLAGS];
    const unsigned type = flags & 7u;
    const unsigned diff = d[UW2_PB_DISC_DIFF];
    const unsigned pref = (w[UW2_PB_W_FLAGS] >> UW2_PB_W_PREF_SHIFT) &
                          UW2_PB_W_PREF_MASK;
    const int preferred = (pref >= 2u);
    const unsigned base_gain = diff / 10u + 1u;
    const unsigned gain = base_gain * (preferred ? 2u : 1u);
    const uint8_t day = UW2_PB_DAY_WAITRESS;

    if (preferred) {
        e->slot[UW2_PB_OFS_DAYFLAGS] &= (uint8_t)~day;
        {
            unsigned f = (unsigned)w[UW2_PB_W_FAVOR] + gain;

            w[UW2_PB_W_FAVOR] = (uint8_t)((f > 100u) ? 100u : f);
        }
        e->slot[UW2_PB_OFS_DAYFLAGS] |= day;
    } else if ((e->slot[UW2_PB_OFS_DAYFLAGS] & day) == 0u) {
        unsigned f = (unsigned)w[UW2_PB_W_FAVOR] + gain;

        w[UW2_PB_W_FAVOR] = (uint8_t)((f > 100u) ? 100u : f);
        e->slot[UW2_PB_OFS_DAYFLAGS] |= day;
    }
    pb->story_type = type;
    pb->story_pref = preferred ? 1u : 0u;
    pb_show(pb, e, UW2_PB_MSG_STORY_OK, UW2_PB_KIND_MSG, NULL, 0u);
    pb->phase = PH_WAIT_STORY_313;
}

static void pb_gift_begin(uw2_pb_state *pb, const uw2_pb_env *e)
{
    unsigned n = 0u;
    unsigned any = 0u;
    unsigned i;

    for (i = 0u; i < UW2_PB_ITEMS_N; i++) {
        const unsigned id = e->slot[UW2_PB_OFS_ITEMS + i];
        const uint8_t *r;
        unsigned type;

        if (id == 0xFFu) {
            continue;
        }
        any = 1u;
        if (id >= UW2_PB_ITEM_COUNT) {
            continue;
        }
        r = e->slot + UW2_PB_OFS_ITEMTABLE +
            (size_t)id * UW2_PB_ITEM_SIZE;
        type = r[UW2_PB_ITEM_FLAGS] & UW2_PB_ITEM_TYPE_MASK;
        if (type != UW2_PB_ITEM_ACCESSORY &&
            type != UW2_PB_ITEM_TREASURE) {
            continue;
        }
        if (n >= UW2_PB_MAX_LABELS) {
            break;
        }
        pb->list_ids[n] = i;
        {
            size_t len = 0u;

            while (len + 1u < sizeof pb->list_labels[n] && len < 17u &&
                   r[len] != 0u) {
                pb->list_labels[n][len] = (char)r[len];
                len++;
            }
            pb->list_labels[n][len] = '\0';
        }
        n++;
    }
    if (n == 0u) {
        pb_show(pb, e,
                any ? UW2_PB_MSG_GIFT_330 : UW2_PB_MSG_GIFT_331,
                UW2_PB_KIND_MSG, NULL, 0u);
        pb->phase = PH_WAIT_GIFT_NONE;
        return;
    }
    pb->kind = UW2_PB_KIND_LIST;
    pb->list_type = 0x8Du;                       /* Items, type 13|0x80    */
    pb->list_count = n;
    pb->list_cursor = 0u;
    pb->list_scroll = 0u;
    pb->msg = 0u;
    pb->text[0] = '\0';
    pb->input_max = 0u;
    pb->phase = PH_WAIT_GIFT_LIST;
}

static void pb_gift_select(uw2_pb_state *pb, const uw2_pb_env *e,
                           unsigned list_index)
{
    const unsigned inv_slot = pb->list_ids[list_index];
    const unsigned id = e->slot[UW2_PB_OFS_ITEMS + inv_slot];
    const uint8_t *r;
    uint8_t *w = pb_wait_record(e, pb->waitress);
    unsigned type;
    unsigned rating;
    unsigned pref;
    unsigned old;
    unsigned gain;
    unsigned reaction = 0u;
    int matching;

    if (id >= UW2_PB_ITEM_COUNT) {
        return;
    }
    r = e->slot + UW2_PB_OFS_ITEMTABLE + (size_t)id * UW2_PB_ITEM_SIZE;
    type = r[UW2_PB_ITEM_FLAGS] & UW2_PB_ITEM_TYPE_MASK;
    rating = r[UW2_PB_ITEM_RATING];
    pref = (w[UW2_PB_W_FLAGS] >> UW2_PB_W_PREF_SHIFT) & UW2_PB_W_PREF_MASK;
    matching = (pref == 3u) ||
               (pref == 0u && type == UW2_PB_ITEM_ACCESSORY) ||
               (pref == 1u && type == UW2_PB_ITEM_TREASURE);
    gain = ((rating < 10u) ? rating : 10u) * (matching ? 2u : 1u);
    old = w[UW2_PB_W_FAVOR];
    {
        unsigned f = old + gain;

        w[UW2_PB_W_FAVOR] = (uint8_t)((f > 100u) ? 100u : f);
    }
    e->slot[UW2_PB_OFS_ITEMS + inv_slot] = 0xFFu;
    if (matching && pref == 0u) {
        reaction = UW2_PB_MSG_GIFT_ACC;
    } else if (matching && pref == 1u) {
        reaction = UW2_PB_MSG_GIFT_TRE;
    } else if (matching && pref == 3u) {
        reaction = UW2_PB_MSG_GIFT_EVERY;
    }
    pb->gift_reaction = reaction;
    pb->gift_kiss = (matching && old >= 80u) ? 1u : 0u;
    pb_show(pb, e, UW2_PB_MSG_GIFT_HAPPY, UW2_PB_KIND_MSG, NULL, 0u);
    pb->phase = PH_WAIT_GIFT_321;
}

static void pb_inv_begin(uw2_pb_state *pb, const uw2_pb_env *e)
{
    uint8_t *w = pb_wait_record(e, pb->waitress);
    const unsigned target = w[UW2_PB_W_TARGET];
    const unsigned days = w[UW2_PB_W_DAYS];

    if (target != 0xFFu) {
        if (days != 0u) {
            pb_show(pb, e, UW2_PB_MSG_INV_YET, UW2_PB_KIND_MSG, NULL, 0u);
            pb->phase = PH_WAIT_INV_537;
        } else {
            pb_show(pb, e, UW2_PB_MSG_INV_DONE, UW2_PB_KIND_MSG, NULL, 0u);
            pb->phase = PH_WAIT_INV_538;
        }
        return;
    }
    {
        const unsigned required = 80u / (1u + (w[UW2_PB_W_FLAGS] &
                                              UW2_PB_W_F_LOW));

        if ((unsigned)w[UW2_PB_W_FAVOR] < required) {
            pb_show(pb, e, UW2_PB_MSG_INV_BUSY, UW2_PB_KIND_MSG, NULL, 0u);
            pb->phase = PH_WAIT_INV_533;
            return;
        }
    }
    pb_show(pb, e, UW2_PB_MSG_INV_COUNTRY, UW2_PB_KIND_CHOICE, NULL, 0u);
    pb->choice_order = 1u;
    pb->choice_items = 7u;
    pb->choice_record = 0u;
    pb->choice_mask = 0u;
    pb->choice_epoch++;
    pb->phase = PH_WAIT_INV_NATION;
}

/* --- public API ------------------------------------------------------ */

void uw2_pb_reset(uw2_pb_state *pb)
{
    if (pb != NULL) {
        memset(pb, 0, sizeof *pb);
    }
}

unsigned uw2_pb_begin(uw2_pb_state *pb, const uw2_pb_env *env,
                      unsigned command)
{
    unsigned charm;

    if (pb == NULL) {
        return UW2_PB_OUT_DONE;
    }
    uw2_pb_reset(pb);
    if (!pb_env_ok(env)) {
        return UW2_PB_OUT_DONE;
    }
    if (env->visit != NULL && !env->visit->valid) {
        charm = (unsigned)env->slot[UW2_PB_OFS_SAILOR +
                                    (size_t)env->hero * UW2_PB_SAILOR_SIZE +
                                    UW2_PB_SAILOR_CHARM];
        env->visit->enthusiasm = charm / 3u;
        env->visit->valid = 1;
    }
    pb->active = 1;
    pb->command = command;
    pb->pub = 1;

    if (command == UW2_PB_CMD_RECRUIT) {
        pb_recruit_begin(pb, env);
        return UW2_PB_OUT_STILL;
    }
    if (command == UW2_PB_CMD_DISMISS) {
        pb_gather_ships(pb, env, 0);
        if (pb->ship_n == 0u) {
            pb_finish(pb);
            return UW2_PB_OUT_DONE;
        }
        pb_fill_ship_list(pb, env);
        pb->phase = PH_DIS_LIST;
        return UW2_PB_OUT_STILL;
    }
    if (command == UW2_PB_CMD_TREAT) {
        pb_treat_begin(pb, env);
        return UW2_PB_OUT_STILL;
    }
    if (command == UW2_PB_CMD_MEET) {
        pb_meet_begin(pb, env);
        return UW2_PB_OUT_STILL;
    }
    if (command == UW2_PB_CMD_WAITRESS) {
        unsigned idx = 0u;

        if (!pb_waitress_find(env, &idx)) {
            pb_finish(pb);
            return UW2_PB_OUT_DONE;
        }
        pb->waitress = idx;
        {
            char name[16];
            pb_arg a;

            pb_waitress_name(env, idx, name, sizeof name);
            pb_arg_s(&a, name);
            pb_show(pb, env, UW2_PB_MSG_WAIT_TIP, UW2_PB_KIND_MSG, &a, 1u);
        }
        pb->phase = PH_WAIT_TIP;
        return UW2_PB_OUT_STILL;
    }
    pb_finish(pb);
    return UW2_PB_OUT_DONE;
}

unsigned uw2_pb_begin_hire(uw2_pb_state *pb, const uw2_pb_env *env,
                           unsigned sailor, int pub)
{
    if (pb == NULL || !pb_env_ok(env) ||
        sailor >= UW2_PB_SAILOR_COUNT) {
        return UW2_PB_OUT_DONE;
    }
    uw2_pb_reset(pb);
    pb->active = 1;
    pb->command = (pub != 0) ? UW2_PB_CMD_MEET : UW2_PB_CMD_LODGE_HIRE;
    pb_start_hire(pb, env, sailor, pub);
    return UW2_PB_OUT_STILL;
}

unsigned uw2_pb_advance(uw2_pb_state *pb, const uw2_pb_env *env)
{
    if (pb == NULL || env == NULL || !pb->active) {
        return UW2_PB_OUT_DONE;
    }
    switch (pb->phase) {
    case PH_REC_WARN:
        pb_show(pb, env, UW2_PB_MSG_REC_ASK, UW2_PB_KIND_YN, NULL, 0u);
        pb->phase = PH_REC_ASK;
        return UW2_PB_OUT_STILL;
    case PH_REC_CALL: {
        pb_arg a[2];

        if (pb->available >= 20u) {
            pb_arg_n(&a[0], (long)pb->available);
            pb_show(pb, env, UW2_PB_MSG_REC_FULLMEN, UW2_PB_KIND_MSG, a, 1u);
        } else if (pb->available > 0u) {
            pb_arg_n(&a[0], (long)pb->available);
            pb_arg_s(&a[1], (pb->available == 1u) ? "man" : "men");
            pb_show(pb, env, UW2_PB_MSG_REC_PART, UW2_PB_KIND_MSG, a, 2u);
        } else {
            pb_show(pb, env, UW2_PB_MSG_REC_NONE, UW2_PB_KIND_MSG, NULL, 0u);
        }
        pb->phase = PH_REC_RESP;
        return UW2_PB_OUT_STILL;
    }
    case PH_REC_RESP: {
        pb_arg a[2];

        if (pb->available == 0u) {
            pb_finish(pb);
            return UW2_PB_OUT_DONE;
        }
        pb_arg_n(&a[0], (long)pb->price);
        pb_arg_n(&a[1], (long)pb->maximum);
        pb_show(pb, env, UW2_PB_MSG_REC_AMOUNT, UW2_PB_KIND_NUM, a, 2u);
        pb->input_max = pb->maximum;
        pb->phase = PH_REC_AMOUNT;
        return UW2_PB_OUT_STILL;
    }
    case PH_REC_YN:
        pb_fill_ship_list(pb, env);
        pb->phase = PH_REC_LIST;
        return UW2_PB_OUT_STILL;
    case PH_REC_END:
    case PH_TR_END:
    case PH_TR_MAX0:
        /* PH_TR_MAX0 — after 19 show 28 and wait */
        if (pb->phase == PH_TR_MAX0) {
            pb_show(pb, env, UW2_PB_MSG_NO_GOLD, UW2_PB_KIND_MSG, NULL, 0u);
            pb->phase = PH_TR_END;
            return UW2_PB_OUT_STILL;
        }
        pb_finish(pb);
        return UW2_PB_OUT_DONE;
    case PH_TR_MSG:
        pb_finish(pb);
        return UW2_PB_OUT_DONE;
    case PH_MEET_OWN:
        pb_open_patron_list(pb, env);
        return UW2_PB_OUT_STILL;
    case PH_MEET_PIRATE:
        pb_open_submenu(pb);
        return UW2_PB_OUT_STILL;
    case PH_MEET_INTRO41: {
        const uint8_t *sa = env->slot + UW2_PB_OFS_SAILOR +
                            (size_t)pb->patron * UW2_PB_SAILOR_SIZE;

        if ((unsigned)sa[UW2_PB_SAILOR_FLEET] == 0xFFu) {
            pb_show(pb, env, UW2_PB_MSG_INTRO_VAG, UW2_PB_KIND_MSG, NULL,
                    0u);
            pb->phase = PH_MEET_INTRO43;
        } else {
            pb_show(pb, env, UW2_PB_MSG_INTRO_IAM, UW2_PB_KIND_MSG, NULL,
                    0u);
            pb->phase = PH_MEET_INTRO42;
        }
        return UW2_PB_OUT_STILL;
    }
    case PH_MEET_INTRO42: {
        const uint8_t *sa = env->slot + UW2_PB_OFS_SAILOR +
                            (size_t)pb->patron * UW2_PB_SAILOR_SIZE;
        unsigned fleet = (unsigned)sa[UW2_PB_SAILOR_FLEET];
        char cls[32];
        char name[24];
        pb_arg a[4];

        pb_sailor_name(env->slot, pb->patron, name, sizeof name);
        (void)pb_class_name(env, (fleet < 100u) ? fleet : 0u, cls,
                            sizeof cls);
        if (sa[UW2_PB_SAILOR_DUTY] == 1u) {
            const char *nat = pb_ds_table_name(
                env, UW2_PB_DS_FLEETNATION,
                (fleet < 100u) ? (fleet / 10u) : 0u, 7u);

            pb_arg_s(&a[0], name);
            pb_arg_s(&a[1], cls);
            pb_arg_s(&a[2], (nat != NULL) ? nat : "");
            pb_show(pb, env, UW2_PB_MSG_INTRO_DUTY, UW2_PB_KIND_MSG, a, 3u);
        } else {
            const char *nat = pb_ds_table_name(
                env, UW2_PB_DS_FLEETNATION,
                (fleet < 100u) ? (fleet / 10u) : 0u, 7u);
            const char *duty = pb_duty_name(
                env, (unsigned)sa[UW2_PB_SAILOR_DUTY]);

            pb_arg_s(&a[0], name);
            pb_arg_s(&a[1], (duty != NULL) ? duty : "");
            pb_arg_s(&a[2], cls);
            pb_arg_s(&a[3], (nat != NULL) ? nat : "");
            pb_show(pb, env, UW2_PB_MSG_INTRO_ROLE, UW2_PB_KIND_MSG, a, 4u);
        }
        pb->phase = PH_MEET_INTRO43;
        return UW2_PB_OUT_STILL;
    }
    case PH_MEET_INTRO43:
        pb_open_submenu(pb);
        return UW2_PB_OUT_STILL;
    case PH_PATRON_TREAT_REFUSE:
        pb_back_to_submenu(pb);
        return UW2_PB_OUT_STILL;
    case PH_PATRON_TREAT_MSG:
        if (pb->treat_extra) {
            pb_show(pb, env, UW2_PB_MSG_TREAT_BRAG, UW2_PB_KIND_MSG, NULL,
                    0u);
            pb->phase = PH_PATRON_TREAT_46;
            return UW2_PB_OUT_STILL;
        }
        pb_back_to_submenu(pb);
        return UW2_PB_OUT_STILL;
    case PH_PATRON_TREAT_46: {
        pb_arg a;

        pb_arg_s(&a, pb->treat_best);
        pb_show(pb, env, UW2_PB_MSG_TREAT_KNAP, UW2_PB_KIND_MSG, &a, 1u);
        pb->phase = PH_PATRON_TREAT_139;
        return UW2_PB_OUT_STILL;
    }
    case PH_PATRON_TREAT_139:
        pb_back_to_submenu(pb);
        return UW2_PB_OUT_STILL;
    case PH_PATRON_GOSSIP_MSG:
        pb_back_to_submenu(pb);
        return UW2_PB_OUT_STILL;
    case PH_HIRE_PROMPT:
        if (pb->hire_result == 4u) {
            pb_arg a;

            pb_arg_n(&a, (long)pb->hire_wage);
            pb_show(pb, env, UW2_PB_MSG_HIRE_WAGE, UW2_PB_KIND_YN, &a, 1u);
            pb->phase = PH_HIRE_YN;
        } else {
            static const unsigned msgs[4] = {
                UW2_PB_MSG_HIRE_NOTJOB, UW2_PB_MSG_HIRE_ROSTER,
                UW2_PB_MSG_HIRE_LOY, UW2_PB_MSG_HIRE_FAIL
            };

            pb_show(pb, env, msgs[pb->hire_result & 3u], UW2_PB_KIND_MSG,
                    NULL, 0u);
            pb->phase = PH_HIRE_RESULT;
        }
        return UW2_PB_OUT_STILL;
    case PH_HIRE_RESULT:
        if (pb->command == UW2_PB_CMD_LODGE_HIRE) {
            pb_finish(pb);
            return UW2_PB_OUT_DONE;
        }
        pb_back_to_submenu(pb);
        return UW2_PB_OUT_STILL;
    case PH_HIRE_DONE:
        if (pb->command == UW2_PB_CMD_LODGE_HIRE) {
            pb_finish(pb);
            return UW2_PB_OUT_DONE;
        }
        pb_back_to_submenu(pb);
        return UW2_PB_OUT_STILL;
    case PH_WAIT_TIP:
        if (pb_gold(env->slot) < 10u) {
            pb_show(pb, env, UW2_PB_MSG_WAIT_POOR, UW2_PB_KIND_MSG, NULL,
                    0u);
            pb->phase = PH_WAIT_POOR;
        } else {
            pb_gold_store(env->slot, pb_gold(env->slot) - 10u);
            pb_open_wait_menu(pb);
        }
        return UW2_PB_OUT_STILL;
    case PH_WAIT_POOR:
        pb_finish(pb);
        return UW2_PB_OUT_DONE;
    case PH_WAIT_STORY_NONE:
    case PH_WAIT_STORY_TYPE:
    case PH_WAIT_GIFT_NONE:
    case PH_WAIT_GIFT_325:
    case PH_WAIT_INV_533:
    case PH_WAIT_INV_537:
    case PH_WAIT_INV_536:
        pb_open_wait_menu(pb);
        return UW2_PB_OUT_STILL;
    case PH_WAIT_STORY_313:
        if (pb->story_pref && pb->story_type <= 6u) {
            pb_show(pb, env, UW2_PB_MSG_STORY_TYPE + pb->story_type,
                    UW2_PB_KIND_MSG, NULL, 0u);
            pb->phase = PH_WAIT_STORY_TYPE;
        } else {
            pb_open_wait_menu(pb);
        }
        return UW2_PB_OUT_STILL;
    case PH_WAIT_GIFT_321:
        if (pb->gift_reaction != 0u) {
            pb_show(pb, env, pb->gift_reaction, UW2_PB_KIND_MSG, NULL, 0u);
            pb->phase = PH_WAIT_GIFT_REACT;
        } else if (pb->gift_kiss) {
            pb_show(pb, env, UW2_PB_MSG_GIFT_KISS, UW2_PB_KIND_MSG, NULL,
                    0u);
            pb->phase = PH_WAIT_GIFT_325;
        } else {
            pb_open_wait_menu(pb);
        }
        return UW2_PB_OUT_STILL;
    case PH_WAIT_GIFT_REACT:
        if (pb->gift_kiss) {
            pb_show(pb, env, UW2_PB_MSG_GIFT_KISS, UW2_PB_KIND_MSG, NULL,
                    0u);
            pb->phase = PH_WAIT_GIFT_325;
        } else {
            pb_open_wait_menu(pb);
        }
        return UW2_PB_OUT_STILL;
    case PH_WAIT_ASK_JOB:
    case PH_WAIT_ASK_PORT:
        pb_open_ask_menu(pb, env);
        return UW2_PB_OUT_STILL;
    case PH_WAIT_INV_538: {
        uint8_t *w = pb_wait_record(env, pb->waitress);

        w[UW2_PB_W_TARGET] = 0xFFu;
        w[UW2_PB_W_DAYS] = 0xFFu;
        pb_open_wait_menu(pb);
        return UW2_PB_OUT_STILL;
    }
    default:
        break;
    }
    pb_finish(pb);
    return UW2_PB_OUT_DONE;
}

unsigned uw2_pb_input(uw2_pb_state *pb, const uw2_pb_env *env, uint32_t value)
{
    if (pb == NULL || env == NULL || !pb->active ||
        pb->kind != UW2_PB_KIND_NUM) {
        return UW2_PB_OUT_DONE;
    }
    if (value > pb->input_max) {
        return UW2_PB_OUT_STILL;
    }
    switch (pb->phase) {
    case PH_REC_AMOUNT:
        pb_recruit_amount(pb, env, value);
        return pb->active ? UW2_PB_OUT_STILL : UW2_PB_OUT_DONE;
    case PH_REC_NUM: {
        unsigned idx = pb->sel_ship;
        unsigned old = pb->ship_crew[idx];
        unsigned v = (unsigned)value;

        if (v > old) {
            pb->placing -= (v - old);
        } else {
            pb->placing += (old - v);
        }
        pb->ship_crew[idx] = v;
        pb_write_crew(env, pb->ship_slot[idx], v);
        if (pb->placing == 0u) {
            pb_recruit_finish(pb, env, 0);
            return UW2_PB_OUT_DONE;
        }
        pb_fill_ship_list(pb, env);
        pb->phase = PH_REC_LIST;
        return UW2_PB_OUT_STILL;
    }
    case PH_DIS_NUM:
        if ((unsigned)value >= pb->ship_crew[pb->sel_ship]) {
            pb_fill_ship_list(pb, env);
            pb->phase = PH_DIS_LIST;
            return UW2_PB_OUT_STILL;
        }
        pb->pending_crew = (unsigned)value;
        {
            pb_arg a[2];
            unsigned diff = pb->ship_crew[pb->sel_ship] -
                            (unsigned)value;

            pb_arg_n(&a[0], (long)diff);
            pb_arg_s(&a[1], (diff == 1u) ? "man" : "men");
            pb_show(pb, env, UW2_PB_MSG_DISMISS_ASK, UW2_PB_KIND_YN, a, 2u);
        }
        pb->phase = PH_DIS_YN;
        return UW2_PB_OUT_STILL;
    case PH_TR_NUM:
        pb_treat_input(pb, env, value);
        return UW2_PB_OUT_STILL;
    default:
        break;
    }
    return UW2_PB_OUT_DONE;
}

unsigned uw2_pb_answer(uw2_pb_state *pb, const uw2_pb_env *env, int yes)
{
    if (pb == NULL || env == NULL || !pb->active ||
        pb->kind != UW2_PB_KIND_YN) {
        return UW2_PB_OUT_DONE;
    }
    switch (pb->phase) {
    case PH_REC_ASK:
        if (!yes) {
            pb_finish(pb);
            return UW2_PB_OUT_DONE;
        }
        pb_recruit_call(pb, env);
        return UW2_PB_OUT_STILL;
    case PH_REC_YN:
        if (yes) {
            pb_recruit_finish(pb, env, 1);
            return UW2_PB_OUT_DONE;
        }
        pb_fill_ship_list(pb, env);
        pb->phase = PH_REC_LIST;
        return UW2_PB_OUT_STILL;
    case PH_DIS_YN:
        if (yes) {
            unsigned idx = pb->sel_ship;

            pb->ship_crew[idx] = pb->pending_crew;
            pb_write_crew(env, pb->ship_slot[idx], pb->pending_crew);
        }
        pb_fill_ship_list(pb, env);
        pb->phase = PH_DIS_LIST;
        return UW2_PB_OUT_STILL;
    case PH_HIRE_YN:
        if (yes) {
            pb_hire_apply(pb, env);
            pb_show(pb, env, UW2_PB_MSG_HIRE_YES, UW2_PB_KIND_MSG, NULL, 0u);
        } else {
            pb_show(pb, env, UW2_PB_MSG_HIRE_NO, UW2_PB_KIND_MSG, NULL, 0u);
        }
        pb->phase = PH_HIRE_DONE;
        return UW2_PB_OUT_STILL;
    default:
        break;
    }
    return UW2_PB_OUT_DONE;
}

unsigned uw2_pb_choose(uw2_pb_state *pb, const uw2_pb_env *env, int index)
{
    if (pb == NULL || env == NULL || !pb->active ||
        pb->kind != UW2_PB_KIND_CHOICE) {
        return UW2_PB_OUT_DONE;
    }
    if (index >= 0 && (pb->choice_mask & (1u << (unsigned)index)) != 0u) {
        return UW2_PB_OUT_STILL;                 /* item unavailable        */
    }
    if (pb->phase == PH_MEET_MENU) {
        if (index < 0) {
            pb_open_patron_list(pb, env);
            return UW2_PB_OUT_STILL;
        }
        if (index == 0) {                        /* Treat */
            pb_patron_treat_choose(pb, env);
            return UW2_PB_OUT_STILL;
        }
        if (index == 1) {                        /* Gossip */
            pb_meet_gossip_text(pb, env);
            pb->phase = PH_PATRON_GOSSIP_MSG;
            return UW2_PB_OUT_STILL;
        }
        if (index == 2) {                        /* Hire */
            pb_start_hire(pb, env, pb->patron, 1);
            return UW2_PB_OUT_STILL;
        }
        if (index == 3) {                        /* Duel (opt-in extension) */
            return pb_duel_enabled ? UW2_PB_OUT_DUEL : UW2_PB_OUT_STILL;
        }
        return UW2_PB_OUT_STILL;
    }
    if (pb->phase == PH_WAIT_MENU) {
        if (index < 0) {
            pb_finish(pb);
            return UW2_PB_OUT_DONE;
        }
        if (index == 0) {
            pb_story_begin(pb, env);
        } else if (index == 1) {
            pb_gift_begin(pb, env);
        } else if (index == 2) {
            pb_inv_begin(pb, env);
        } else if (index == 3) {
            pb_open_ask_menu(pb, env);
        }
        return UW2_PB_OUT_STILL;
    }
    if (pb->phase == PH_WAIT_ASK_MENU) {
        if (index < 0) {
            pb_open_wait_menu(pb);
            return UW2_PB_OUT_STILL;
        }
        if (index == 0) {                        /* Job Info [G] */
            pb_show(pb, env, UW2_PB_MSG_ASK_UNKNOWN, UW2_PB_KIND_MSG, NULL,
                    0u);
            pb->phase = PH_WAIT_ASK_JOB;
            return UW2_PB_OUT_STILL;
        }
        if (index == 1) {                        /* Port Info */
            uint8_t *w = pb_wait_record(env, pb->waitress);

            if ((unsigned)w[UW2_PB_W_FAVOR] > 80u) {
                pb_show(pb, env, UW2_PB_MSG_ASK_PORT0 + env->port,
                        UW2_PB_KIND_MSG, NULL, 0u);
            } else {
                pb_show(pb, env, UW2_PB_MSG_ASK_SECRET, UW2_PB_KIND_MSG,
                        NULL, 0u);
            }
            pb->phase = PH_WAIT_ASK_PORT;
        }
        return UW2_PB_OUT_STILL;
    }
    if (pb->phase == PH_WAIT_INV_NATION) {
        if (index < 0) {
            pb_open_wait_menu(pb);
            return UW2_PB_OUT_STILL;
        }
        if (index > 6) {
            return UW2_PB_OUT_STILL;
        }
        pb->inv_nation = (unsigned)index;
        pb_show(pb, env, UW2_PB_MSG_INV_CLASS, UW2_PB_KIND_CHOICE, NULL,
                0u);
        pb->choice_record = (index == 6) ? UW2_PB_MENU_CLASS1
                                         : UW2_PB_MENU_CLASS0;
        pb->choice_items = 3u;
        pb->choice_order = 0u;
        pb->choice_mask = 0u;
        pb->choice_epoch++;
        pb->phase = PH_WAIT_INV_CLASS;
        return UW2_PB_OUT_STILL;
    }
    if (pb->phase == PH_WAIT_INV_CLASS) {
        if (index < 0) {
            pb_open_wait_menu(pb);
            return UW2_PB_OUT_STILL;
        }
        if (index > 2) {
            return UW2_PB_OUT_STILL;
        }
        {
            uint8_t *w = pb_wait_record(env, pb->waitress);
            const unsigned favor = w[UW2_PB_W_FAVOR];
            const unsigned days =
                pb_random(env->rng, 3u) + (110u - favor) / 5u;
            pb_arg a;

            w[UW2_PB_W_TARGET] = (uint8_t)(((unsigned)index << 4) |
                                           (pb->inv_nation & 0x0Fu));
            w[UW2_PB_W_DAYS] = (uint8_t)days;
            pb_arg_n(&a, (long)days);
            pb_show(pb, env, UW2_PB_MSG_INV_DAYS, UW2_PB_KIND_MSG, &a, 1u);
            pb->phase = PH_WAIT_INV_536;
        }
        return UW2_PB_OUT_STILL;
    }
    return UW2_PB_OUT_STILL;
}

unsigned uw2_pb_list_select(uw2_pb_state *pb, const uw2_pb_env *env,
                            int index)
{
    if (pb == NULL || env == NULL || !pb->active ||
        pb->kind != UW2_PB_KIND_LIST) {
        return UW2_PB_OUT_DONE;
    }
    if (pb->phase == PH_MEET_LIST) {
        if (index < 0) {
            pb_finish(pb);
            return UW2_PB_OUT_DONE;
        }
        if ((unsigned)index >= pb->patron_n) {
            return UW2_PB_OUT_STILL;
        }
        pb->patron = pb->patron_ids[index];
        {
            const uint8_t *sa = env->slot + UW2_PB_OFS_SAILOR +
                                (size_t)pb->patron * UW2_PB_SAILOR_SIZE;
            unsigned fleet = (unsigned)sa[UW2_PB_SAILOR_FLEET];
            unsigned hero_fleet =
                (unsigned)env->slot[UW2_PB_OFS_SAILOR +
                                    (size_t)env->hero *
                                        UW2_PB_SAILOR_SIZE + 0x24u];

            if (fleet == hero_fleet) {
                unsigned r = UW2_PB_MSG_OWN0 + pb_random(env->rng, 3u);

                pb_show(pb, env, r, UW2_PB_KIND_MSG, NULL, 0u);
                pb->phase = PH_MEET_OWN;
                return UW2_PB_OUT_STILL;
            }
            if (fleet >= UW2_PB_FLEET_PIRATE0 &&
                fleet < UW2_PB_FLEET_LAST_PIRATE) {
                unsigned r = UW2_PB_MSG_PIRATE0 + pb_random(env->rng, 2u);

                pb_show(pb, env, r, UW2_PB_KIND_MSG, NULL, 0u);
                pb->phase = PH_MEET_PIRATE;
                return UW2_PB_OUT_STILL;
            }
        }
        pb_show(pb, env, UW2_PB_MSG_INTRO_PUB, UW2_PB_KIND_MSG, NULL, 0u);
        pb->phase = PH_MEET_INTRO41;
        return UW2_PB_OUT_STILL;
    }
    if (pb->phase == PH_REC_LIST) {
        if (index < 0) {
            if (pb->placing > 0u) {
                pb_arg a[2];

                pb_arg_n(&a[0], (long)pb->placing);
                pb_arg_s(&a[1], (pb->placing == 1u) ? "man" : "men");
                pb_show(pb, env, UW2_PB_MSG_DISMISS_YN, UW2_PB_KIND_YN, a,
                        2u);
                pb->phase = PH_REC_YN;
                return UW2_PB_OUT_STILL;
            }
            pb_recruit_finish(pb, env, 0);
            return UW2_PB_OUT_DONE;
        }
        if ((unsigned)index >= pb->ship_n) {
            return UW2_PB_OUT_STILL;
        }
        pb->sel_ship = (unsigned)index;
        pb->msg = 0u;
        pb->text[0] = '\0';
        pb->kind = UW2_PB_KIND_NUM;
        pb->input_max = pb_min(pb->placing + pb->ship_crew[pb->sel_ship],
                               pb->ship_bunks[pb->sel_ship]);
        pb->phase = PH_REC_NUM;
        return UW2_PB_OUT_STILL;
    }
    if (pb->phase == PH_DIS_LIST) {
        char nm[16];
        pb_arg a[2];
        unsigned max;

        if (index < 0) {
            pb_finish(pb);
            return UW2_PB_OUT_DONE;
        }
        if ((unsigned)index >= pb->ship_n) {
            return UW2_PB_OUT_STILL;
        }
        pb->sel_ship = (unsigned)index;
        pb_ship_name(env, pb->ship_slot[pb->sel_ship], nm, sizeof nm);
        max = pb_min(pb->ship_crew[pb->sel_ship],
                     pb->ship_bunks[pb->sel_ship]);
        pb_arg_s(&a[0], nm);
        pb_arg_n(&a[1], (long)max);
        pb_show(pb, env, UW2_PB_MSG_ASSIGN_857, UW2_PB_KIND_NUM, a, 2u);
        pb->input_max = max;
        pb->phase = PH_DIS_NUM;
        return UW2_PB_OUT_STILL;
    }
    if (pb->phase == PH_WAIT_STORY_LIST) {
        if (index < 0) {
            pb_open_wait_menu(pb);
            return UW2_PB_OUT_STILL;
        }
        if ((unsigned)index >= pb->list_count) {
            return UW2_PB_OUT_STILL;
        }
        pb_story_select(pb, env, pb->list_ids[index]);
        return UW2_PB_OUT_STILL;
    }
    if (pb->phase == PH_WAIT_GIFT_LIST) {
        if (index < 0) {
            pb_open_wait_menu(pb);
            return UW2_PB_OUT_STILL;
        }
        if ((unsigned)index >= pb->list_count) {
            return UW2_PB_OUT_STILL;
        }
        pb_gift_select(pb, env, (unsigned)index);
        return UW2_PB_OUT_STILL;
    }
    return UW2_PB_OUT_DONE;
}

unsigned uw2_pb_cancel(uw2_pb_state *pb, const uw2_pb_env *env)
{
    if (pb == NULL || env == NULL || !pb->active) {
        return UW2_PB_OUT_DONE;
    }
    switch (pb->kind) {
    case UW2_PB_KIND_NUM:
        if (pb->phase == PH_REC_NUM) {
            pb_fill_ship_list(pb, env);
            pb->phase = PH_REC_LIST;
            return UW2_PB_OUT_STILL;
        }
        if (pb->phase == PH_DIS_NUM) {
            pb_fill_ship_list(pb, env);
            pb->phase = PH_DIS_LIST;
            return UW2_PB_OUT_STILL;
        }
        pb_finish(pb);
        return UW2_PB_OUT_DONE;
    case UW2_PB_KIND_YN:
        return uw2_pb_answer(pb, env, 0);
    case UW2_PB_KIND_CHOICE:
        return uw2_pb_choose(pb, env, -1);
    case UW2_PB_KIND_LIST:
        return uw2_pb_list_select(pb, env, -1);
    case UW2_PB_KIND_MSG:
        return uw2_pb_advance(pb, env);
    default:
        break;
    }
    pb_finish(pb);
    return UW2_PB_OUT_DONE;
}

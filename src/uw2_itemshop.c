/* uw2_itemshop.c - Item Shop: Buy / Sell (doc-first [D], session 31).
 *
 * Sources: buildings.md "Item Shop command dialogue" / "Item Shop
 * presentation"; ordinary-dialogue.ts itemShopStock / itemShopBuyCommand /
 * itemShopSellCommand. Image code: 0x12F4B (item list, file 0x1854B),
 * 0x1A3CC.. (Buy 0x2F9CC), Sell 0x2FB03. [D] — only the item list
 * has been checked against MAIN.EXE (tick 6..8 reads four metadata bytes).
 */
#include "uw2_itemshop.h"

#include <stdio.h>
#include <string.h>

/* Script phases. */
enum {
    IS_PH_NONE = 0,
    IS_PH_LIST,          /* item selection in the list                   */
    IS_PH_END,           /* refusal message, after a key — command end   */
    IS_PH_B_CONFIRM,     /* Buy: 240 + YES/NO                            */
    IS_PH_B_POOR1,       /* Buy: 240 (not enough gold), then 239         */
    IS_PH_B_POOR2,       /* Buy: 239, then the list again                */
    IS_PH_B_BLOCKED,     /* Buy: 332, then the list again                */
    IS_PH_S_OFFER,       /* Sell: 245 + YES/NO                           */
    IS_PH_S_COUNTER,     /* Sell: 246 + YES/NO                           */
    IS_PH_S_BACK         /* Sell: 333/929, then the list again           */
};

static uint16_t is_rd16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t is_gold(const uint8_t *slot)
{
    if (slot == NULL) {
        return 0u;
    }
    return (uint32_t)slot[UW2_IS_OFS_GOLD] |
           ((uint32_t)slot[UW2_IS_OFS_GOLD + 1u] << 8) |
           ((uint32_t)slot[UW2_IS_OFS_GOLD + 2u] << 16) |
           ((uint32_t)slot[UW2_IS_OFS_GOLD + 3u] << 24);
}

static void is_gold_store(uint8_t *slot, uint32_t gold)
{
    if (slot == NULL) {
        return;
    }
    slot[UW2_IS_OFS_GOLD] = (uint8_t)(gold & 0xFFu);
    slot[UW2_IS_OFS_GOLD + 1u] = (uint8_t)((gold >> 8) & 0xFFu);
    slot[UW2_IS_OFS_GOLD + 2u] = (uint8_t)((gold >> 16) & 0xFFu);
    slot[UW2_IS_OFS_GOLD + 3u] = (uint8_t)((gold >> 24) & 0xFFu);
}

/* `0x4B66` + `0x4B98`: the same PRNG as uw2_ba_random. */
static uint32_t is_random(uint32_t *rng, unsigned bound)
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

static const uint8_t *is_item_rec(const uint8_t *slot, unsigned id)
{
    if (slot == NULL || id >= UW2_IT_COUNT) {
        return NULL;
    }
    return slot + UW2_IT_TABLE_OFS + (size_t)id * UW2_IT_REC_SIZE;
}

int uw2_is_item_name(const uint8_t *slot, unsigned id, char *out, size_t cap)
{
    const uint8_t *r = is_item_rec(slot, id);
    size_t n = 0u;

    if (out == NULL || cap == 0u) {
        return 0;
    }
    out[0] = '\0';
    if (r == NULL) {
        return 0;
    }
    while (n + 1u < cap && n < UW2_IT_NAME_MAX &&
           r[UW2_IT_OF_NAME + n] != 0u) {
        out[n] = (char)r[UW2_IT_OF_NAME + n];
        n++;
    }
    out[n] = '\0';
    while (n > 0u && out[n - 1u] == ' ') {
        out[--n] = '\0';
    }
    return 1;
}

unsigned uw2_is_item_price(const uint8_t *slot, unsigned id)
{
    const uint8_t *r = is_item_rec(slot, id);

    if (r == NULL) {
        return 0u;
    }
    return (unsigned)is_rd16(r + UW2_IT_OF_PRICE) * 100u;
}

unsigned uw2_is_base_offer(const uint8_t *slot, unsigned id)
{
    const uint8_t *r = is_item_rec(slot, id);

    if (r == NULL) {
        return 0u;
    }
    /* `0x2FB80`: floor(price / 2) rounded down to hundreds. */
    return (unsigned)(is_rd16(r + UW2_IT_OF_PRICE) / 2u) * 100u;
}

static unsigned is_inv_has(const uw2_is_env *e, unsigned id)
{
    unsigned i;

    for (i = 0u; i < UW2_IS_INVENTORY; i++) {
        if ((unsigned)e->slot[UW2_IS_OFS_INVENTORY + i] == id) {
            return 1u;
        }
    }
    return 0u;
}

static int is_inv_empty_slot(const uw2_is_env *e)
{
    unsigned i;

    for (i = 0u; i < UW2_IS_INVENTORY; i++) {
        if (e->slot[UW2_IS_OFS_INVENTORY + i] == UW2_IS_EMPTY) {
            return (int)i;
        }
    }
    return -1;
}

static unsigned is_inv_count(const uw2_is_env *e)
{
    unsigned i;
    unsigned n = 0u;

    for (i = 0u; i < UW2_IS_INVENTORY; i++) {
        if (e->slot[UW2_IS_OFS_INVENTORY + i] != UW2_IS_EMPTY) {
            n++;
        }
    }
    return n;
}

static unsigned is_luck(const uw2_is_env *e)
{
    return (unsigned)e->slot[UW2_IS_OFS_SAILOR +
                             (size_t)e->hero * UW2_IS_SAILOR_SIZE +
                             UW2_IS_SAILOR_LUCK];
}

static unsigned is_charm(const uw2_is_env *e)
{
    return (unsigned)e->slot[UW2_IS_OFS_SAILOR +
                             (size_t)e->hero * UW2_IS_SAILOR_SIZE +
                             UW2_IS_SAILOR_CHARM];
}

/* ---------------------------------------------------------- text -------- */

typedef struct {
    const char *s;
    long v;
} is_arg;

static const char *is_skip_speaker(const char *s)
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

/* Substitute %s, %d, %u, %ld, %lu, %%; ESC color codes are preserved. */
static void is_fmt(const char *tpl, const is_arg *args, unsigned nargs,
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
    p = is_skip_speaker(tpl);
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

static const char *is_template(const uw2_is_env *e, unsigned num)
{
    if (e == NULL) {
        return NULL;
    }
    if (num >= 1000u) {
        return (e->msg2 != NULL) ? uw2_text_at(e->msg2, num - 1000u, 0) : NULL;
    }
    return (e->msg != NULL) ? uw2_text_at(e->msg, num, 0) : NULL;
}

static void is_arg_s(is_arg *a, const char *s)
{
    a->s = s;
    a->v = 0;
}

static void is_arg_n(is_arg *a, long v)
{
    a->s = NULL;
    a->v = v;
}

static void is_show(uw2_is_state *st, const uw2_is_env *e, unsigned num,
                    int kind, const is_arg *args, unsigned nargs)
{
    st->msg = num;
    st->kind = kind;
    is_fmt(is_template(e, num), args, nargs, st->text, sizeof st->text);
}

static void is_finish(uw2_is_state *st)
{
    st->active = 0;
    st->kind = UW2_IS_KIND_NONE;
    st->phase = IS_PH_NONE;
}

/* ---------------------------------------------------------- lists ------ */

static void is_label_add(uw2_is_state *st, const uint8_t *slot, unsigned id,
                         unsigned n)
{
    char name[UW2_IT_NAME_MAX + 1u];
    const uint8_t *r = is_item_rec(slot, id);
    char star = ' ';

    (void)uw2_is_item_name(slot, id, name, sizeof name);
    if (r != NULL && (r[UW2_IT_OF_FLAGS] & UW2_IT_F_IN_USE) != 0u) {
        star = '*';
    }
    (void)snprintf(st->list_labels[n], sizeof st->list_labels[n], "%c%s",
                   star, name);
    st->list_ids[n] = id;
}

/* Buy list: port metadata +0x1F..; at tick 6..8 — four bytes
 * (`0x12F4B`: cmp byte [737h],6 / 9 → dx = 4 or 3). */
static void is_build_buy_list(uw2_is_state *st, const uw2_is_env *e)
{
    const uint8_t *meta;
    unsigned n = 0u;
    unsigned i;
    unsigned cnt;

    st->list_type = UW2_IS_LIST_TYPE;
    st->list_cursor = 0u;
    st->list_scroll = 0u;
    st->list_count = 0u;
    if (e->port >= 100u) {
        return;
    }
    meta = e->slot + UW2_IS_OFS_META + (size_t)e->port * UW2_IS_META_SIZE;
    cnt = (e->tick >= 6u && e->tick < 9u) ? UW2_IS_META_ITEMS_4
                                          : UW2_IS_META_ITEMS_N;
    for (i = 0u; i < cnt && n < UW2_IS_MAX_LABELS; i++) {
        const unsigned id = (unsigned)meta[UW2_IS_META_ITEMS + i];

        if (id == 0xFFu || id >= UW2_IT_COUNT) {
            continue;
        }
        is_label_add(st, e->slot, id, n);
        n++;
    }
    st->list_count = n;
}

/* Sell list: every non-empty inventory cell (20 B `+0x1DC1`). */
static void is_build_sell_list(uw2_is_state *st, const uw2_is_env *e)
{
    unsigned i;
    unsigned n = 0u;

    st->list_type = UW2_IS_LIST_TYPE;
    st->list_cursor = 0u;
    st->list_scroll = 0u;
    st->list_count = 0u;
    for (i = 0u; i < UW2_IS_INVENTORY && n < UW2_IS_MAX_LABELS; i++) {
        const unsigned id =
            (unsigned)e->slot[UW2_IS_OFS_INVENTORY + i];

        if (id == 0xFFu || id >= UW2_IT_COUNT) {
            continue;
        }
        is_label_add(st, e->slot, id, n);
        n++;
    }
    st->list_count = n;
}

/* ---------------------------------------------------------- Buy --------- */

/* Start of a Buy round: check 236/237, then 238/242 + list. */
static unsigned is_buy_round(uw2_is_state *st, const uw2_is_env *e)
{
    if (is_gold(e->slot) == 0u) {
        is_show(st, e, UW2_IS_MSG_NO_GOLD, UW2_IS_KIND_MSG, NULL, 0u);
        st->phase = IS_PH_END;
        return UW2_IS_OUT_STILL;
    }
    if (is_inv_empty_slot(e) < 0) {
        is_show(st, e, UW2_IS_MSG_FULL, UW2_IS_KIND_MSG, NULL, 0u);
        st->phase = IS_PH_END;
        return UW2_IS_OUT_STILL;
    }
    is_build_buy_list(st, e);
    is_show(st, e, st->prompt, UW2_IS_KIND_LIST, NULL, 0u);
    st->phase = IS_PH_LIST;
    return UW2_IS_OUT_STILL;
}

/* Selection in the Buy list: duplicate 332, 240 (not enough — 239), else YES/NO. */
static unsigned is_buy_select(uw2_is_state *st, const uw2_is_env *e,
                              unsigned id)
{
    const uint8_t *r = is_item_rec(e->slot, id);
    char name[UW2_IT_NAME_MAX + 1u];
    is_arg args[2];
    unsigned price;

    if (r == NULL) {
        return UW2_IS_OUT_STILL;
    }
    (void)uw2_is_item_name(e->slot, id, name, sizeof name);
    /* 0x2FA..: single-copy restriction only for types < 7. */
    if ((r[UW2_IT_OF_FLAGS] & UW2_IT_KIND_MASK) < 7u &&
        is_inv_has(e, id)) {
        is_show(st, e, UW2_IS_MSG_DUP, UW2_IS_KIND_MSG, NULL, 0u);
        st->phase = IS_PH_B_BLOCKED;
        return UW2_IS_OUT_STILL;
    }
    price = uw2_is_item_price(e->slot, id);
    st->item = id;
    st->price = price;
    is_arg_s(&args[0], name);
    is_arg_n(&args[1], (long)price);
    is_show(st, e, UW2_IS_MSG_OFFER, UW2_IS_KIND_YN, args, 2u);
    if (is_gold(e->slot) < price) {
        st->kind = UW2_IS_KIND_MSG;       /* 240, then 239 */
        st->phase = IS_PH_B_POOR1;
    } else {
        st->phase = IS_PH_B_CONFIRM;
    }
    return UW2_IS_OUT_STILL;
}

/* ---------------------------------------------------------- Sell -------- */

/* Start of a Sell round: no items — 243, else 244/248 + list. */
static unsigned is_sell_round(uw2_is_state *st, const uw2_is_env *e)
{
    if (is_inv_count(e) == 0u) {
        is_show(st, e, UW2_IS_MSG_NO_ITEMS, UW2_IS_KIND_MSG, NULL, 0u);
        st->phase = IS_PH_END;
        return UW2_IS_OUT_STILL;
    }
    is_build_sell_list(st, e);
    is_show(st, e, st->prompt, UW2_IS_KIND_LIST, NULL, 0u);
    st->phase = IS_PH_LIST;
    return UW2_IS_OUT_STILL;
}

/* Selection in the Sell list: equipped — 333; not taken — 929; else 245 + YES/NO. */
static unsigned is_sell_select(uw2_is_state *st, const uw2_is_env *e,
                               unsigned id)
{
    const uint8_t *r = is_item_rec(e->slot, id);
    char name[UW2_IT_NAME_MAX + 1u];
    is_arg args[2];
    unsigned offer;

    if (r == NULL) {
        return UW2_IS_OUT_STILL;
    }
    if ((r[UW2_IT_OF_FLAGS] & UW2_IT_F_IN_USE) != 0u) {
        is_show(st, e, UW2_IS_MSG_EQUIPPED, UW2_IS_KIND_MSG, NULL, 0u);
        st->phase = IS_PH_S_BACK;
        return UW2_IS_OUT_STILL;
    }
    offer = uw2_is_base_offer(e->slot, id);
    /* 0x2FB80: byte +0x14 (appeal) is zero or the offer is zero. */
    if (r[UW2_IT_OF_RATING] == 0u || offer == 0u) {
        is_show(st, e, UW2_IS_MSG_REFUSE, UW2_IS_KIND_MSG, NULL, 0u);
        st->phase = IS_PH_S_BACK;
        return UW2_IS_OUT_STILL;
    }
    (void)uw2_is_item_name(e->slot, id, name, sizeof name);
    st->item = id;
    st->offer = offer;
    is_arg_s(&args[0], name);
    is_arg_n(&args[1], (long)offer);
    is_show(st, e, UW2_IS_MSG_SELL_OFFER, UW2_IS_KIND_YN, args, 2u);
    st->phase = IS_PH_S_OFFER;
    return UW2_IS_OUT_STILL;
}

/* Confirmed sale: gold + price with a cap of 600 000 000, the first
 * inventory cell with this number becomes 0xFF. */
static void is_sell_commit(uw2_is_state *st, const uw2_is_env *e,
                           unsigned price)
{
    uint64_t g = (uint64_t)is_gold(e->slot) + (uint64_t)price;
    unsigned i;

    if (g > (uint64_t)UW2_IS_GOLD_MAX) {
        g = (uint64_t)UW2_IS_GOLD_MAX;
    }
    is_gold_store(e->slot, (uint32_t)g);
    for (i = 0u; i < UW2_IS_INVENTORY; i++) {
        if ((unsigned)e->slot[UW2_IS_OFS_INVENTORY + i] == st->item) {
            e->slot[UW2_IS_OFS_INVENTORY + i] = UW2_IS_EMPTY;
            break;
        }
    }
    st->prompt = UW2_IS_MSG_SELL_MORE;
}

/* ---------------------------------------------------------- API --------- */

void uw2_is_reset(uw2_is_state *st)
{
    if (st != NULL) {
        memset(st, 0, sizeof *st);
    }
}

unsigned uw2_is_begin(uw2_is_state *st, const uw2_is_env *e, unsigned command)
{
    if (st == NULL || e == NULL || e->slot == NULL) {
        return UW2_IS_OUT_DONE;
    }
    memset(st, 0, sizeof *st);
    st->active = 1;
    st->command = command;
    st->prompt = (command == UW2_IS_CMD_SELL) ? UW2_IS_MSG_SELL_FIRST
                                              : UW2_IS_MSG_BUY_FIRST;
    if (command == UW2_IS_CMD_BUY) {
        return is_buy_round(st, e);
    }
    if (command == UW2_IS_CMD_SELL) {
        return is_sell_round(st, e);
    }
    is_finish(st);
    return UW2_IS_OUT_DONE;
}

unsigned uw2_is_advance(uw2_is_state *st, const uw2_is_env *e)
{
    if (st == NULL || e == NULL || e->slot == NULL || !st->active) {
        return UW2_IS_OUT_DONE;
    }
    if (st->kind != UW2_IS_KIND_MSG) {
        return UW2_IS_OUT_STILL;
    }
    switch (st->phase) {
    case IS_PH_END:
        is_finish(st);
        return UW2_IS_OUT_DONE;
    case IS_PH_B_POOR1:
        is_show(st, e, UW2_IS_MSG_POOR, UW2_IS_KIND_MSG, NULL, 0u);
        st->phase = IS_PH_B_POOR2;
        return UW2_IS_OUT_STILL;
    case IS_PH_B_POOR2:
    case IS_PH_B_BLOCKED:
        return is_buy_round(st, e);
    case IS_PH_S_BACK:
        return is_sell_round(st, e);
    default:
        is_finish(st);
        return UW2_IS_OUT_DONE;
    }
}

unsigned uw2_is_answer(uw2_is_state *st, const uw2_is_env *e, int yes)
{
    if (st == NULL || e == NULL || e->slot == NULL || !st->active ||
        st->kind != UW2_IS_KIND_YN) {
        return UW2_IS_OUT_DONE;
    }
    if (st->command == UW2_IS_CMD_BUY && st->phase == IS_PH_B_CONFIRM) {
        if (yes) {
            uint32_t g = is_gold(e->slot);

            if (g < st->price) {
                is_show(st, e, UW2_IS_MSG_POOR, UW2_IS_KIND_MSG, NULL, 0u);
                st->phase = IS_PH_B_POOR2;
                return UW2_IS_OUT_STILL;
            }
            is_gold_store(e->slot, g - st->price);
            {
                const int slot = is_inv_empty_slot(e);

                if (slot >= 0) {
                    e->slot[UW2_IS_OFS_INVENTORY + (size_t)slot] =
                        (uint8_t)st->item;
                }
            }
            st->prompt = UW2_IS_MSG_BUY_MORE;
        }
        return is_buy_round(st, e);
    }
    if (st->command == UW2_IS_CMD_SELL && st->phase == IS_PH_S_OFFER) {
        if (yes) {
            is_sell_commit(st, e, st->offer);
            return is_sell_round(st, e);
        }
        /* `0x2FBC0`: refusal → random(100); luck ≥ roll — counter-offer
         * initial + floor(initial × Charm / 200). */
        {
            const uint32_t roll = is_random(e->rng, 100u);

            if (is_luck(e) >= roll) {
                const unsigned charm = is_charm(e);
                const unsigned counter =
                    st->offer + (st->offer * charm) / 200u;
                is_arg a;

                is_arg_n(&a, (long)counter);
                is_show(st, e, UW2_IS_MSG_COUNTER, UW2_IS_KIND_YN, &a, 1u);
                st->offer = counter;
                st->phase = IS_PH_S_COUNTER;
                return UW2_IS_OUT_STILL;
            }
        }
        return is_sell_round(st, e);
    }
    if (st->command == UW2_IS_CMD_SELL && st->phase == IS_PH_S_COUNTER) {
        if (yes) {
            is_sell_commit(st, e, st->offer);
        }
        return is_sell_round(st, e);
    }
    return UW2_IS_OUT_STILL;
}

unsigned uw2_is_list_select(uw2_is_state *st, const uw2_is_env *e, int index)
{
    unsigned id;

    if (st == NULL || e == NULL || e->slot == NULL || !st->active ||
        st->kind != UW2_IS_KIND_LIST) {
        return UW2_IS_OUT_DONE;
    }
    if (index < 0) {
        is_finish(st);
        return UW2_IS_OUT_DONE;
    }
    if ((unsigned)index >= st->list_count ||
        (unsigned)index >= UW2_IS_MAX_LABELS) {
        return UW2_IS_OUT_STILL;
    }
    id = st->list_ids[index];
    if (st->command == UW2_IS_CMD_BUY) {
        return is_buy_select(st, e, id);
    }
    return is_sell_select(st, e, id);
}

unsigned uw2_is_cancel(uw2_is_state *st, const uw2_is_env *e)
{
    if (st == NULL || e == NULL || e->slot == NULL || !st->active) {
        return UW2_IS_OUT_DONE;
    }
    if (st->kind == UW2_IS_KIND_YN) {
        return uw2_is_answer(st, e, 0);
    }
    if (st->kind == UW2_IS_KIND_MSG) {
        return uw2_is_advance(st, e);
    }
    is_finish(st);
    return UW2_IS_OUT_DONE;
}

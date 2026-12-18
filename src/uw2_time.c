/* uw2_time.c - calendar/day/Check In/monthly recalculation. [D] doc-first.
 *
 * Rules and spot checks against MAIN.EXE — in the uw2_time.h header. Module without SDL:
 * works only with the slot (and the PRNG for the monthly rate drift).
 */
#include "uw2_time.h"

#include <string.h>

static unsigned t_rd16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static void t_wr16(uint8_t *p, unsigned v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static uint32_t t_rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void t_wr32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

/* Same PRNG as `0x4B66`+`0x4B98` (see uw2_ba_random). */
static unsigned t_random(uint32_t *rng, unsigned bound)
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

static unsigned t_min(unsigned a, unsigned b)
{
    return (a < b) ? a : b;
}

unsigned uw2_time_month_length(unsigned year_byte, unsigned month)
{
    static const unsigned mlen[12] = {
        31u, 28u, 31u, 30u, 31u, 30u, 31u, 31u, 30u, 31u, 30u, 31u
    };
    unsigned y;

    if (month < 1u || month > 12u) {
        return 30u;
    }
    /* 0x1B0DD: y = year byte + 1500; February is longer if y is divisible by 100
     * and NOT divisible by 400 (as in the game code; does not trigger in 1522..1553). */
    if (month == 2u) {
        y = year_byte + 1500u;
        if (y % 100u == 0u && y % 400u != 0u) {
            return 29u;
        }
    }
    return mlen[month - 1u];
}

/* --- bank account ---------------------------------------------------- */

static int32_t t_account(const uint8_t *slot)
{
    int32_t word = (int32_t)(int16_t)t_rd16(slot + UW2_TIME_OFS_ACCT_W);

    return word * 100 + (int32_t)slot[UW2_TIME_OFS_ACCT_R];
}

/* Monthly record 0x1CB20–0x1CB45: word = floor(B/100), remainder = B−100·word
 * (0..99). Unlike the bank commands, it does not add an extra −1 to the word. */
static void t_account_store_floor(uint8_t *slot, int32_t b)
{
    int32_t q = b / 100;
    int32_t rem;

    if (b < 0 && b % 100 != 0) {
        q -= 1;
    }
    rem = b - q * 100;
    t_wr16(slot + UW2_TIME_OFS_ACCT_W, (unsigned)(uint16_t)(int16_t)q);
    slot[UW2_TIME_OFS_ACCT_R] = (uint8_t)rem;
}

/* --- monthly pass ---------------------------------------------------- */

/* Tax Free Permit expiry (0x1CA0E → image 0x1740E): items 0x23..0x28
 * disappear from the 20 inventory slots. */
static void t_expire_permits(uint8_t *slot, uw2_time_events *ev)
{
    unsigned i;

    for (i = 0u; i < UW2_TIME_ITEMS_N; i++) {
        unsigned id = (unsigned)slot[UW2_TIME_OFS_ITEMS + i];

        if (id >= UW2_TIME_PERMIT_MIN && id <= UW2_TIME_PERMIT_MAX) {
            slot[UW2_TIME_OFS_ITEMS + i] = 0xFFu;
            if (ev != NULL) {
                ev->permits_expired++;
            }
        }
    }
}

/* Interest 0x1CA8F (image 0x1748F): 3 % on savings, 10 % on debt,
 * division toward zero, clamp ±1 000 000. */
static void t_interest(uint8_t *slot)
{
    int32_t b = t_account(slot);
    int64_t add;
    int64_t nb;

    add = ((int64_t)b * (int64_t)((b >= 0) ? 3 : 10)) / 100;
    nb = (int64_t)b + add;
    if (nb > (int64_t)UW2_TIME_ACCT_MAX) {
        nb = (int64_t)UW2_TIME_ACCT_MAX;
    }
    if (nb < -(int64_t)UW2_TIME_ACCT_MAX) {
        nb = -(int64_t)UW2_TIME_ACCT_MAX;
    }
    t_account_store_floor(slot, (int32_t)nb);
}

/* 0x1CB4E (image 0x1754E): 100 ports — Economy/Industry += accumulated/300
 * (cap 1000), investment words are zeroed; then ten rates toward 50:
 * random(5)+1, above 50 — minus, otherwise plus. */
static void t_world_update(uint8_t *slot, uint32_t *rng)
{
    unsigned p;

    for (p = 0u; p < UW2_TIME_PORTS; p++) {
        uint8_t *m = slot + UW2_TIME_OFS_META + (size_t)p * UW2_TIME_META_SIZE;
        unsigned e = t_rd16(m + UW2_TIME_META_ECON) +
                     t_rd16(m + UW2_TIME_META_MARKET) / 300u;
        unsigned ind = t_rd16(m + UW2_TIME_META_IND) +
                       t_rd16(m + UW2_TIME_META_SHIPINV) / 300u;
        unsigned c;

        e = t_min(e, 1000u);
        ind = t_min(ind, 1000u);
        t_wr16(m + UW2_TIME_META_ECON, e);
        t_wr16(m + UW2_TIME_META_IND, ind);
        t_wr16(m + UW2_TIME_META_MARKET, 0u);
        t_wr16(m + UW2_TIME_META_SHIPINV, 0u);
        if (rng == NULL) {
            continue;
        }
        for (c = 0u; c < UW2_TIME_META_RATES_N; c++) {
            unsigned r = t_random(rng, 5u) + 1u;
            unsigned rate = (unsigned)m[UW2_TIME_META_RATES + c];

            if (rate > 50u) {
                m[UW2_TIME_META_RATES + c] = (uint8_t)(rate - r);
            } else {
                m[UW2_TIME_META_RATES + c] = (uint8_t)(rate + r);
            }
        }
    }
}

/* Wages and loyalty 0x1DFF6 (image 0x189F6). */
static void t_wages(uint8_t *slot, unsigned hero, uw2_time_events *ev)
{
    uint32_t total = 0u;
    uint32_t gold = t_rd32(slot + UW2_TIME_OFS_GOLD);
    unsigned i;
    unsigned lead = 0u;

    for (i = 0u; i < UW2_TIME_ROSTER_N; i++) {
        if (slot[UW2_TIME_OFS_ROSTER + i] != 0xFFu) {
            total += (uint32_t)slot[UW2_TIME_OFS_WAGES + i] * 10u;
        }
    }
    if (ev != NULL) {
        ev->wages_total = total;
    }
    if (total != 0u) {
        if (gold >= total) {
            t_wr32(slot + UW2_TIME_OFS_GOLD, gold - total);
            if (ev != NULL) {
                ev->wages_paid = 1u;
            }
        } else {
            for (i = 0u; i < UW2_TIME_ROSTER_N; i++) {
                unsigned id = (unsigned)slot[UW2_TIME_OFS_ROSTER + i];

                if (id == 0xFFu || id >= UW2_TIME_SAILOR_COUNT) {
                    continue;
                }
                slot[UW2_TIME_OFS_SAILOR +
                     (size_t)id * UW2_TIME_SAILOR_SIZE +
                     UW2_TIME_SAILOR_FLAGS] |= UW2_TIME_SAILOR_UNPAID;
            }
            if (ev != NULL) {
                ev->wages_short = 1u;
            }
        }
    }
    if (hero < UW2_TIME_SAILOR_COUNT) {
        lead = (unsigned)slot[UW2_TIME_OFS_SAILOR +
                             (size_t)hero * UW2_TIME_SAILOR_SIZE +
                             UW2_TIME_SAILOR_ATTRIB];
    }
    for (i = 0u; i < UW2_TIME_ROSTER_N; i++) {
        unsigned id = (unsigned)slot[UW2_TIME_OFS_ROSTER + i];
        uint8_t *sa;
        unsigned k;
        unsigned maxa = 0u;
        int change;
        int val;
        unsigned loy;
        unsigned newloy;

        if (id == 0xFFu || id >= UW2_TIME_SAILOR_COUNT) {
            continue;
        }
        sa = slot + UW2_TIME_OFS_SAILOR + (size_t)id * UW2_TIME_SAILOR_SIZE;
        for (k = 0u; k < UW2_TIME_SAILOR_ATTRN; k++) {
            unsigned a = (unsigned)sa[UW2_TIME_SAILOR_ATTRIB + k];

            if (a > maxa) {
                maxa = a;
            }
        }
        change = 2 * (int)slot[UW2_TIME_OFS_WAGES + i] - (int)maxa +
                 (int)lead;
        loy = (unsigned)sa[UW2_TIME_SAILOR_LOYAL];
        if (loy == 100u) {
            continue;                            /* 0x18AE9: 100 are not touched */
        }
        val = (int)loy + change;
        /* unsigned max(0) + unsigned min(100): a negative sum — as a
         * large unsigned → 100 (0x1E0EF–0x1E107). */
        newloy = (val < 0 || val > 100) ? 100u : (unsigned)val;
        sa[UW2_TIME_SAILOR_LOYAL] = (uint8_t)newloy;
        if (ev != NULL) {
            ev->loyalty_changed++;
        }
    }
}

static void t_month_end(uint8_t *slot, unsigned hero, uint32_t *rng,
                        uw2_time_events *ev)
{
    if (ev != NULL) {
        ev->month_end = 1u;
    }
    t_expire_permits(slot, ev);
    t_interest(slot);
    t_world_update(slot, rng);
    t_wages(slot, hero, ev);
}

void uw2_time_month_end(uint8_t *slot, unsigned hero, uint32_t *rng,
                        uw2_time_events *ev)
{
    if (ev != NULL) {
        memset(ev, 0, sizeof *ev);
    }
    if (slot == NULL) {
        return;
    }
    t_month_end(slot, hero, rng, ev);
}

/* --- day, midnight, Check In -------------------------------------------- */

static void t_year_end(uint8_t *slot, uw2_time_events *ev)
{
    unsigned id;

    /* 0x1B23B: each sailor's age +1 (120 records). Waitresses — outside
     * the slot (DS), not modeled in the port [G]. */
    for (id = 0u; id < UW2_TIME_SAILOR_COUNT; id++) {
        uint8_t *sa = slot + UW2_TIME_OFS_SAILOR +
                      (size_t)id * UW2_TIME_SAILOR_SIZE;

        sa[UW2_TIME_SAILOR_AGE] = (uint8_t)(sa[UW2_TIME_SAILOR_AGE] + 1u);
    }
    if (ev != NULL) {
        ev->year_end = 1u;
    }
}

static void t_next_day(uint8_t *slot, unsigned hero, uint32_t *rng,
                       uw2_time_events *ev)
{
    unsigned yb = (unsigned)slot[UW2_TIME_OFS_YEAR];
    unsigned mb = (unsigned)slot[UW2_TIME_OFS_MONTH];
    unsigned db = (unsigned)slot[UW2_TIME_OFS_DAY] + 1u;

    if (db >= uw2_time_month_length(yb, mb + 1u)) {
        t_month_end(slot, hero, rng, ev);
        db = 0u;
        mb++;
        if (mb >= 12u) {
            mb = 0u;
            yb = (unsigned)(uint8_t)(yb + 1u);
            slot[UW2_TIME_OFS_YEAR] = (uint8_t)yb;
            t_year_end(slot, ev);
            if (yb > UW2_TIME_YEAR_LAST && ev != NULL) {
                ev->game_end = 1u;
            }
        }
        slot[UW2_TIME_OFS_MONTH] = (uint8_t)mb;
    }
    slot[UW2_TIME_OFS_DAY] = (uint8_t)db;
}

static void t_midnight(uint8_t *slot, unsigned hero, uint32_t *rng,
                       uw2_time_events *ev)
{
    unsigned sleep = ((unsigned)slot[UW2_TIME_OFS_DAYFLAGS] &
                      (unsigned)UW2_TIME_DAY_SLEEP) != 0u;

    /* 0x1E95E: clear the daily flags and the 0x80 weather bit, days-at-sea counter
     * +1, next-day tick 0 or 24 (after Check In). */
    slot[UW2_TIME_OFS_DAYFLAGS] = 0u;
    slot[UW2_TIME_OFS_WEATHER] &= 0x7Fu;
    slot[UW2_TIME_OFS_DAYS_SEA] =
        (uint8_t)(slot[UW2_TIME_OFS_DAYS_SEA] + 1u);
    slot[UW2_TIME_OFS_TICK] = (uint8_t)(sleep ? UW2_TIME_CHECKIN_TICK : 0u);
    t_next_day(slot, hero, rng, ev);
}

int uw2_time_check_in(uint8_t *slot, unsigned hero, uint32_t *rng,
                      uw2_time_events *ev)
{
    if (ev != NULL) {
        memset(ev, 0, sizeof *ev);
    }
    if (slot == NULL) {
        return 0;
    }
    slot[UW2_TIME_OFS_DAYFLAGS] |= UW2_TIME_DAY_SLEEP;
    t_midnight(slot, hero, rng, ev);
    return 1;
}

int uw2_time_advance_tick(uint8_t *slot, unsigned hero, uint32_t *rng,
                          uw2_time_events *ev)
{
    unsigned tick;

    if (ev != NULL) {
        memset(ev, 0, sizeof *ev);
    }
    if (slot == NULL) {
        return 0;
    }
    tick = (unsigned)slot[UW2_TIME_OFS_TICK] + 1u;
    if (tick >= UW2_TIME_TICKS_PER_DAY) {
        t_midnight(slot, hero, rng, ev);
        return 1;
    }
    slot[UW2_TIME_OFS_TICK] = (uint8_t)tick;
    return 0;
}

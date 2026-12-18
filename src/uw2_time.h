/* uw2_time.h - calendar, day, Check In and monthly recalculation (doc-first [D]).
 *
 * [D] session 25: rules from `Johanli_161226/.../game-details/`:
 *   at-sea.md "Time at sea" (day/midnight, 72 ticks, Check In → 08:00),
 *   at-sea.md "Month lengths" (31,28,...; February +1 per rule 0x1B0DD),
 *   buildings.md "Interest" (0x1CA8F), "Market" (0x1CB4E: inv/300,
 *   rates toward 50), sailors.md "Wages"/"Mate loyalty" (0x1DFF6).
 * Spot-checked against MAIN.EXE (addresses are FILE addresses, our image = file − 0x5600):
 *   monthly recalculation 0x1754E (file 0x1CB4E), interest 0x1748F (file 0x1CA8F),
 *   permit terms 0x1740E (file 0x1CA0E), wages/loyalty 0x189F6
 *   (file 0x1DFF6).
 *
 * Not ported (in the game's monthly pass between our steps): Guild Profit,
 * Relations, fleet replenishment/new captains, sailor regeneration and rivals;
 * from midnight — port controllers, waitresses and Balm, waitress aging;
 * the end-of-game 0x10 is not set (the port does not track it).
 */
#ifndef UW2_TIME_H_INCLUDED
#define UW2_TIME_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

/* Slot: offsets (same as in uw2_save.h / reports). */
#define UW2_TIME_OFS_YEAR      0x06u   /* year − 1501                          */
#define UW2_TIME_OFS_MONTH     0x07u   /* month − 1                           */
#define UW2_TIME_OFS_DAY       0x08u   /* day − 1                            */
#define UW2_TIME_OFS_TICK      0x09u   /* hour·3 + minute/20 (0..71)           */
#define UW2_TIME_OFS_PORT      0x0Au   /* current port                        */
#define UW2_TIME_OFS_DAYFLAGS  0x0Cu   /* `DS:0xE34`: bit 0 Pub, 1 shipyard, 0x80 sleep */
#define UW2_TIME_OFS_WEATHER   0x0Fu   /* `DS:0xE37`: bit 0x80 is cleared at midnight */
#define UW2_TIME_DAY_SLEEP     0x80u
#define UW2_TIME_OFS_GOLD      0x060Au
#define UW2_TIME_OFS_ACCT_W    0x060Eu
#define UW2_TIME_OFS_ACCT_R    0x0610u
#define UW2_TIME_OFS_ITEMS     0x1DC1u
#define UW2_TIME_ITEMS_N       20u
#define UW2_TIME_PERMIT_MIN    0x23u   /* Tax Permit (P)..(H)                 */
#define UW2_TIME_PERMIT_MAX    0x28u
#define UW2_TIME_OFS_DAYS_SEA  0x1D82u
#define UW2_TIME_OFS_ROSTER    0x1D85u
#define UW2_TIME_ROSTER_N      30u
#define UW2_TIME_OFS_WAGES     0x1DA3u
#define UW2_TIME_OFS_SAILOR    0x0612u
#define UW2_TIME_SAILOR_SIZE   0x2Au
#define UW2_TIME_SAILOR_ATTRIB 0x14u   /* +0x14..+0x1B — 8 attributes          */
#define UW2_TIME_SAILOR_ATTRN  8u
#define UW2_TIME_SAILOR_AGE    0x22u
#define UW2_TIME_SAILOR_LOYAL  0x23u
#define UW2_TIME_SAILOR_FLAGS  0x29u
#define UW2_TIME_SAILOR_UNPAID 0x80u
#define UW2_TIME_SAILOR_COUNT  120u
#define UW2_TIME_OFS_META      0x5968u
#define UW2_TIME_META_SIZE     0x25u
#define UW2_TIME_META_ECON     0x00u
#define UW2_TIME_META_MARKET   0x02u
#define UW2_TIME_META_IND      0x04u
#define UW2_TIME_META_SHIPINV  0x06u
#define UW2_TIME_META_RATES    0x0Eu
#define UW2_TIME_META_RATES_N  10u
#define UW2_TIME_PORTS         100u
#define UW2_TIME_TICKS_PER_DAY 72u
#define UW2_TIME_CHECKIN_TICK  24u     /* 08:00 after overnight stay                 */
#define UW2_TIME_YEAR_LAST     52u     /* 1553: year byte; >52 → end of game    */
#define UW2_TIME_ACCT_MAX      1000000
#define UW2_TIME_MSG_WAGES_OK   574u
#define UW2_TIME_MSG_WAGES_SHORT 572u

/* What happened during the day/month transition. */
typedef struct {
    unsigned month_end;      /* 1 — month closed (monthly pass has run)    */
    unsigned year_end;       /* 1 — December has ended, year +1               */
    unsigned game_end;       /* 1 — year byte > 52 (year 1554) — end of game        */
    unsigned permits_expired;/* how many Tax Permits were removed              */
    unsigned wages_total;    /* total monthly salary                            */
    unsigned wages_paid;     /* 1 — paid, 0 — not paid (or salary is 0)      */
    unsigned wages_short;    /* 1 — bit 0x80 was set for the sailors          */
    unsigned loyalty_changed;/* how many sailors were counted                 */
} uw2_time_events;

/* Length of the month: year_byte is the year byte (year − 1501), month 1..12. */
unsigned uw2_time_month_length(unsigned year_byte, unsigned month);

/* Full monthly pass (subset of 0x1E16D, order preserved):
 * permit expiry → bank interest (0x1CA8F) → investments and rates (0x1CB4E)
 * → salaries and loyalty (0x1DFF6). rng == NULL — rates do not drift. */
void uw2_time_month_end(uint8_t *slot, unsigned hero, uint32_t *rng,
                        uw2_time_events *ev);

/* One tick (20 minutes). On reaching 72 — midnight and day transition.
 * Returns 1 if the day/month/year changed. */
int uw2_time_advance_tick(uint8_t *slot, unsigned hero, uint32_t *rng,
                          uw2_time_events *ev);

/* Lodge Check In: flag 0x80 → night → next day 08:00. Day/month/year
 * advance as at midnight; returns 1. */
int uw2_time_check_in(uint8_t *slot, unsigned hero, uint32_t *rng,
                      uw2_time_events *ev);

#endif /* UW2_TIME_H_INCLUDED */

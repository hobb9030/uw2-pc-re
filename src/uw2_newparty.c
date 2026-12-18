/* uw2_newparty.c - new-game party initialization (see uw2_newparty.h). */
#include "uw2_newparty.h"

#include <string.h>

static unsigned rd16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static void wr16(uint8_t *p, unsigned v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

uint32_t uw2_np_rng_next(uint32_t *state)
{
    uint32_t s;

    if (state == NULL) {
        return 0;
    }
    /* `0x4B66`: `ax = 0x4E6D, dx = 0x41C6` -> `call 0:378ch` (LMUL, 32-bit),
     * then `add ax,0x3039; adc dx,0`; return `dx & 0x7FFF`. */
    s = (uint32_t)(*state * UW2_NP_RNG_MUL + UW2_NP_RNG_ADD);
    *state = s;
    return (uint32_t)((s >> 16) & UW2_NP_RNG_MASK);
}

unsigned uw2_np_rng_below(uint32_t *state, unsigned n, unsigned *value_out)
{
    uint32_t v;

    if (value_out != NULL) {
        *value_out = 0u;
    }
    /* `0x4B9F: or ax,ax; je 4BAE` — on zero the RNG is NOT advanced and the result is 0
     * (the seed stays the same: this is visible from `0x4B66` — the call comes after the check). */
    if (n == 0u) {
        return 0u;
    }
    v = uw2_np_rng_next(state);
    if (value_out != NULL) {
        *value_out = v;
    }
    return (unsigned)(v % n);
}

void uw2_np_baseline(const uint8_t *tmpl, size_t tmpl_len, uint8_t *slot)
{
    if (slot == NULL) {
        return;
    }
    memset(slot, 0, UW2_SAVE_SLOT_SIZE);
    if (tmpl != NULL && tmpl_len > 0u) {
        const size_t n = (tmpl_len < UW2_SAVE_SLOT_SIZE) ? tmpl_len
                                                         : (size_t)UW2_SAVE_SLOT_SIZE;

        memcpy(slot, tmpl, n);
    }
    /* journal: `0x164F5` — 768 B of 0xFF (segment from `[0xE12]`) */
    memset(slot + UW2_NP_JOURNAL_OFF, 0xFF, UW2_NP_JOURNAL_SIZE);
}

int uw2_np_map_bit(const uint8_t *slot, unsigned col, unsigned row)
{
    unsigned byte;
    unsigned bit;

    if (slot == NULL || row >= UW2_NP_MAP_BYTES / UW2_NP_MAP_ROW_BYTES) {
        return 0;
    }
    byte = (col >> 3) + row * UW2_NP_MAP_ROW_BYTES;
    if (byte >= UW2_NP_MAP_BYTES) {
        return 0;
    }
    bit = 0x80u >> (col & 7u);
    return (slot[UW2_NP_MAP_OFF + byte] & bit) != 0u;
}

unsigned uw2_np_map_count(const uint8_t *slot)
{
    unsigned n = 0;

    if (slot == NULL) {
        return 0;
    }
    for (unsigned i = 0; i < UW2_NP_MAP_BYTES; i++) {
        unsigned v = slot[UW2_NP_MAP_OFF + i];

        while (v != 0u) {
            n += (v & 1u);
            v >>= 1;
        }
    }
    return n;
}

int uw2_np_build(const uint8_t *tmpl, size_t tmpl_len, unsigned hero,
                 uint32_t *rng, uint8_t *slot, uw2_np_info *info, uw2_err *err)
{
    uw2_np_info local;
    uint32_t seed;
    uint8_t *hr;
    uint8_t *fl;
    uint8_t *port;
    unsigned fleet_id;
    unsigned port_no;
    unsigned calls = 0;

    if (slot == NULL || rng == NULL) {
        uw2_err_set(err, "new party: empty arguments");
        return 0;
    }
    if (tmpl == NULL || tmpl_len < UW2_NP_TEMPLATE_SIZE) {
        uw2_err_set(err, "new party: world template %lu bytes, need %u",
                    (unsigned long)tmpl_len, (unsigned)UW2_NP_TEMPLATE_SIZE);
        return 0;
    }
    if (hero >= UW2_SAVE_SAILORS) {
        uw2_err_set(err, "new party: hero %u outside sailor table", hero);
        return 0;
    }
    memset(&local, 0, sizeof local);
    seed = *rng;
    uw2_np_baseline(tmpl, tmpl_len, slot);      /* template + journal 0xFF */

    /* 16D4E -> 0:5952: hero record = slot +0x0612 + hero*0x2A */
    hr = slot + UW2_SAVE_OFS_SAILORS + (size_t)hero * UW2_SAVE_SAILOR_SIZE;
    fleet_id = hr[UW2_NP_HERO_FLEET];
    if (fleet_id >= UW2_SAVE_FLEETS) {
        uw2_err_set(err, "new party: fleet index %u of hero %u outside table",
                    fleet_id, hero);
        return 0;
    }
    /* 0:597C: fleet record = slot +0x1DE0 + fleet*0x85 */
    fl = slot + UW2_SAVE_OFS_FLEETS + (size_t)fleet_id * UW2_SAVE_FLEET_SIZE;
    local.hero = hero;
    local.fleet_id = fleet_id;
    local.scroll = slot[UW2_SAVE_OFS_SCROLL];
    local.year = (unsigned)slot[UW2_SAVE_OFS_YEAR] + UW2_SAVE_YEAR_BASE;
    local.month = (unsigned)slot[UW2_SAVE_OFS_MONTH] + 1u;
    local.day = (unsigned)slot[UW2_SAVE_OFS_DAY] + 1u;
    local.tick = slot[UW2_SAVE_OFS_TICK];

    /* 164A5: `or byte [bx+29h],1` — player's fleet */
    fl[UW2_NP_FLEET_PLAYER] = (uint8_t)(fl[UW2_NP_FLEET_PLAYER] | 0x01u);
    /* 164A9: `ax = 0x65; lcall 0:4B98` -> hero's Luck (164B5) */
    {
        unsigned v = 0;

        local.luck = uw2_np_rng_below(&seed, 0x65u, &v);
        calls++;
        hr[UW2_NP_HERO_LUCK] = (uint8_t)local.luck;
    }
    /* 164BC: `[0xE32] = [fleet+26h]` — current port (slot +0x0A) */
    port_no = fl[UW2_NP_FLEET_PORT];
    if (port_no >= UW2_SAVE_PORTS) {
        uw2_err_set(err, "new party: port %u outside port table", port_no);
        return 0;
    }
    slot[UW2_SAVE_OFS_PORT] = (uint8_t)port_no;
    local.port = port_no;
    /* 164C2 -> 0:59EE: port record = slot +0x4F40 + port*20; 164C9 — `or 0x50` */
    port = slot + UW2_SAVE_OFS_PORTS + (size_t)port_no * UW2_SAVE_PORT_SIZE;
    port[UW2_SAVE_PORT_FLAGS] = (uint8_t)(port[UW2_SAVE_PORT_FLAGS]
                                          | UW2_SAVE_PORT_KNOWN
                                          | UW2_SAVE_PORT_VISITED);

    /* --- 0x163A2: 98 records of 7 B each and 10 "items" -------------------- */
    for (unsigned i = 0; i < UW2_NP_REC_COUNT; i++) {
        slot[UW2_NP_REC_OFF + (size_t)i * UW2_NP_REC_SIZE + UW2_NP_REC_FLAGS] |=
            UW2_NP_REC_FLAG_OFF;
    }
    {
        unsigned cnt = 0;
        unsigned guard = 0;

        while (cnt < UW2_NP_REC_CLEAR) {
            unsigned k = uw2_np_rng_below(&seed, UW2_NP_REC_COUNT, NULL);
            uint8_t *rec = slot + UW2_NP_REC_OFF + (size_t)k * UW2_NP_REC_SIZE;

            calls++;
            if ((rec[UW2_NP_REC_FLAGS] & UW2_NP_REC_FLAG_OFF) != 0u) {
                rec[UW2_NP_REC_FLAGS] &= (uint8_t)(~UW2_NP_REC_FLAG_OFF);
                cnt++;
            }
            if (++guard > 100000u) {          /* safeguard: the game loop is unconditional */
                break;
            }
        }
        local.cleared = cnt;
    }
    {
        unsigned cnt = 0;
        unsigned guard = 0;

        while (cnt < UW2_NP_ITEM_COUNT) {
            unsigned k = uw2_np_rng_below(&seed, UW2_NP_REC_COUNT, NULL);
            uint8_t *rec = slot + UW2_NP_REC_OFF + (size_t)k * UW2_NP_REC_SIZE;

            calls++;
            /* `1640C: test [si+6],80h; 16412: cmp [si+4],5Ah` */
            if ((rec[UW2_NP_REC_FLAGS] & UW2_NP_REC_FLAG_OFF) != 0u &&
                rec[UW2_NP_REC_FIELD] < UW2_NP_ITEM_LIMIT) {
                rec[UW2_NP_REC_FIELD] =
                    (uint8_t)(UW2_NP_ITEM_LIMIT + cnt);
                cnt++;
            }
            if (++guard > 100000u) {
                break;
            }
        }
        local.items = cnt;
    }

    /* --- 0x16438: sea window --------------------------------------------- */
    {
        unsigned x = rd16(fl + UW2_NP_FLEET_X);
        unsigned y = rd16(fl + UW2_NP_FLEET_Y);
        unsigned band = (x / UW2_NP_WIN_BAND) * UW2_NP_WIN_BAND;
        unsigned wx = (x > UW2_NP_WIN_DELTA) ? (x - UW2_NP_WIN_DELTA) : 0u;
        unsigned wy;

        /* In the original, `sub ax,0xb` without a check — but fleet X >= 0xB (for all
         * six heroes 118..352), so "minus 11" does not go negative. */
        if (x <= UW2_NP_WIN_DELTA) {
            wx = 0u;
        }
        if (wx < band) {
            wx = band;
        } else if (wx >= band + UW2_NP_WIN_SPAN) {
            wx = band + UW2_NP_WIN_SPAN;
        }
        wy = (y > UW2_NP_WIN_DELTA) ? (y - UW2_NP_WIN_DELTA) : 0u;
        if (wy >= UW2_NP_WIN_MAX_Y) {
            wy = UW2_NP_WIN_MAX_Y;
        }
        wr16(slot + UW2_NP_WINX_OFF, wx);
        wr16(slot + UW2_NP_WINY_OFF, wy);
        local.win_x = wx;
        local.win_y = wy;
    }

    /* --- 0x16368: the clock is taken FROM THE SLOT (`[0x734..0x737] = slot +6..+9`),
     * `[0xC09] = hero + '1'`. The helper does not write into the slot itself. --------------- */

    /* --- 0x1630A: charted cells map -------------------------------- */
    memset(slot + UW2_NP_MAP_OFF, 0, UW2_NP_MAP_BYTES);
    {
        unsigned cnt = 0;

        for (unsigned row = UW2_NP_MAP_ROW0; row <= UW2_NP_MAP_ROW1; row++) {
            for (unsigned col = UW2_NP_MAP_COL0; col <= UW2_NP_MAP_COL1; col++) {
                const unsigned si = (col >> 3) + row * UW2_NP_MAP_ROW_BYTES;
                const unsigned bit = 0x80u >> (col & 7u);

                if (si < UW2_NP_MAP_BYTES) {
                    slot[UW2_NP_MAP_OFF + si] = (uint8_t)(slot[UW2_NP_MAP_OFF + si] | bit);
                }
                cnt++;
            }
        }
        /* `16350: inc word [0x1192]` — counter from the template (0) plus the opened ones */
        {
            const unsigned w = rd16(slot + UW2_NP_MAPCOUNT_OFF) + cnt;

            wr16(slot + UW2_NP_MAPCOUNT_OFF, w);
            local.counter = w;
        }
        local.cells = cnt;
    }

    /* --- journal: `0x164DD..0x16501` — 768 B of 0xFF --------------------- */
    memset(slot + UW2_NP_JOURNAL_OFF, 0xFF, UW2_NP_JOURNAL_SIZE);

    /* --- result ------------------------------------------------------------ */
    {
        unsigned known = 0;
        unsigned visited = 0;

        for (unsigned p = 0; p < UW2_SAVE_PORTS; p++) {
            const uint8_t f = slot[UW2_SAVE_OFS_PORTS + (size_t)p * UW2_SAVE_PORT_SIZE +
                                   UW2_SAVE_PORT_FLAGS];

            known += ((f & UW2_SAVE_PORT_KNOWN) != 0u) ? 1u : 0u;
            visited += ((f & UW2_SAVE_PORT_VISITED) != 0u) ? 1u : 0u;
        }
        local.known_ports = known;
        local.visited_ports = visited;
    }
    {
        /* "template + journal 0xFF" without a second 32-kilobyte buffer */
        local.diff_bytes = 0;
        for (size_t i = 0; i < UW2_SAVE_SLOT_SIZE; i++) {
            uint8_t want;

            if (i >= (size_t)UW2_NP_JOURNAL_OFF) {
                want = 0xFFu;
            } else if (i < tmpl_len) {
                want = tmpl[i];
            } else {
                want = 0x00u;
            }
            if (want != slot[i]) {
                local.diff_bytes++;
            }
        }
    }
    local.rng_calls = calls;
    local.rng_after = seed;
    *rng = seed;
    if (info != NULL) {
        *info = local;
    }
    return 1;
}

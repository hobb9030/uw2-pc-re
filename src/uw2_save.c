/* uw2_save.c - KOUKAI2.DAT parsing (save slots).
 *
 * Layout: uw2_save.h; verified against the research (save-editor/format.ts) and against our
 * file (319 591 B). Numbers are little-endian.
 */
#include "uw2_save.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned rd16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static uint32_t rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

void uw2_save_tick_split(unsigned tick, unsigned *hour, unsigned *minute)
{
    if (hour != NULL) {
        *hour = tick / 3u;
    }
    if (minute != NULL) {
        *minute = (tick % 3u) * 20u;
    }
}

int uw2_save_open(const char *path, uw2_save *out, uw2_err *err)
{
    uw2_buf file;

    if (out == NULL || path == NULL) {
        uw2_err_set(err, "savegame: empty arguments");
        return 0;
    }
    memset(out, 0, sizeof(*out));
    memset(&file, 0, sizeof file);
    if (!uw2_read_file(path, &file, err)) {
        return 0;
    }
    if (file.size != UW2_SAVE_FILE_SIZE) {
        uw2_err_set(err, "%s: %lu B, expected %u (0x%X + %u × 0x%X)", path,
                    (unsigned long)file.size, UW2_SAVE_FILE_SIZE,
                    UW2_SAVE_HEADER, UW2_SAVE_SLOTS, UW2_SAVE_SLOT_SIZE);
        uw2_buf_free(&file);
        return 0;
    }
    out->data = file.data;
    out->size = file.size;
    return 1;
}

void uw2_save_free(uw2_save *s)
{
    if (s == NULL) {
        return;
    }
    free(s->data);
    memset(s, 0, sizeof(*s));
}

static const uint8_t *slot_base(const uw2_save *s, unsigned slot)
{
    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS) {
        return NULL;
    }
    return s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
}

int uw2_save_slot(const uw2_save *s, unsigned slot, uw2_save_slot_info *out)
{
    const uint8_t *b = slot_base(s, slot);
    unsigned year;
    unsigned port;

    if (b == NULL || out == NULL) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    year = (unsigned)b[UW2_SAVE_OFS_YEAR] + UW2_SAVE_YEAR_BASE;
    port = b[UW2_SAVE_OFS_PORT];
    out->year = year;
    out->month = (unsigned)b[UW2_SAVE_OFS_MONTH] + 1u;
    out->day = (unsigned)b[UW2_SAVE_OFS_DAY] + 1u;
    out->tick = b[UW2_SAVE_OFS_TICK];
    uw2_save_tick_split(out->tick, &out->hour, &out->minute);
    out->port = port;
    out->scroll = b[UW2_SAVE_OFS_SCROLL];
    out->cam_x = rd16(b + UW2_SAVE_OFS_CAM_X);
    out->cam_y = rd16(b + UW2_SAVE_OFS_CAM_Y);
    out->player_x = rd16(b + UW2_SAVE_OFS_PLAY_X);
    out->player_y = rd16(b + UW2_SAVE_OFS_PLAY_Y);
    out->gold = rd32(b + UW2_SAVE_OFS_GOLD);
    out->occupied = (port < UW2_SAVE_PORTS && year <= 1756u && out->month >= 1u &&
                     out->month <= 12u && out->day >= 1u && out->day <= 31u &&
                     out->tick < 72u) ? 1u : 0u;
    /* slot tag in the header: 1 + (slot) * 15, 12 characters */
    {
        const size_t at = 1u + (size_t)slot * 15u;

        if (at + 12u <= s->size) {
            memcpy(out->label, s->data + at, 12u);
            out->label[12] = '\0';
        }
    }
    return 1;
}

int uw2_save_fame(const uw2_save *s, unsigned slot, unsigned hero,
                  uw2_save_fame_info *out)
{
    const uint8_t *b = slot_base(s, slot);
    const uint8_t *f;
    const uint8_t *sailor;

    if (b == NULL || out == NULL || hero >= UW2_SAVE_FAME_HEROES) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    f = b + UW2_SAVE_OFS_FAME + (size_t)hero * UW2_SAVE_FAME_SIZE;
    out->trade = (uint16_t)rd16(f);
    out->piracy = (uint16_t)rd16(f + 2);
    out->adventure = (uint16_t)rd16(f + 4);
    out->rank = f[UW2_SAVE_FAME_SIZE - 1u];
    /* hero name — from the sailor record (first 9 bytes) */
    sailor = b + UW2_SAVE_OFS_SAILORS + (size_t)hero * UW2_SAVE_SAILOR_SIZE;
    for (unsigned i = 0; i < 9u; i++) {
        out->name[i] = (char)sailor[i];
    }
    out->name[9] = '\0';
    return 1;
}

int uw2_save_port_flags(const uw2_save *s, unsigned slot, unsigned port,
                        uint8_t *flags)
{
    const uint8_t *b = slot_base(s, slot);

    if (b == NULL || port >= UW2_SAVE_PORTS) {
        return 0;
    }
    if (flags != NULL) {
        *flags = b[UW2_SAVE_OFS_PORTS + (size_t)port * UW2_SAVE_PORT_SIZE +
                   UW2_SAVE_PORT_FLAGS];
    }
    return 1;
}

int uw2_save_port(const uw2_save *s, unsigned slot, unsigned port,
                  uw2_save_port_info *out)
{
    const uint8_t *b = slot_base(s, slot);
    const uint8_t *rec;
    unsigned i;

    if (b == NULL || out == NULL || port >= UW2_SAVE_PORTS) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    rec = b + UW2_SAVE_OFS_PORTS + (size_t)port * UW2_SAVE_PORT_SIZE;
    out->x = rd16(rec + UW2_SAVE_PORT_X);
    out->y = rd16(rec + UW2_SAVE_PORT_Y);
    out->flags = rec[UW2_SAVE_PORT_FLAGS];
    for (i = 0; i < UW2_SAVE_PORT_NAME_LEN; i++) {
        const uint8_t ch = rec[UW2_SAVE_PORT_NAME + i];

        if (ch == 0u) {
            break;
        }
        out->name[i] = (char)ch;
    }
    out->name[i] = '\0';
    return 1;
}

int uw2_save_portmeta(const uw2_save *s, unsigned slot, unsigned port,
                      uw2_save_portmeta_info *out)
{
    const uint8_t *b = slot_base(s, slot);
    const uint8_t *rec;
    unsigned i;
    unsigned sum = 0;

    if (b == NULL || out == NULL || port >= UW2_SAVE_PORTMETA_COUNT) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    rec = b + UW2_SAVE_OFS_PORTMETA + (size_t)port * UW2_SAVE_PORTMETA_SIZE;
    out->economy = rd16(rec + UW2_SAVE_PM_ECONOMY);
    out->market_invest = rd16(rec + UW2_SAVE_PM_MARKETINV);
    out->industry = rd16(rec + UW2_SAVE_PM_INDUSTRY);
    out->shipyard_invest = rd16(rec + UW2_SAVE_PM_SHIPINV);
    for (i = 0; i < UW2_SAVE_PM_RATES_N; i++) {
        out->rates[i] = rec[UW2_SAVE_PM_RATES + i];
        sum += out->rates[i];
    }
    out->market_id = rec[UW2_SAVE_PM_MARKET_ID];
    /* 0:0xB480: sum of ten bets / 10 (integer), then +50 (0xD9DC). */
    out->price_index = 50u + (sum / UW2_SAVE_PM_RATES_N);
    return 1;
}

int uw2_save_citizens(const uw2_save *s, unsigned slot,
                      uint8_t out[UW2_SAVE_NPC_COUNT * UW2_SAVE_NPC_SIZE])
{
    const uint8_t *b = slot_base(s, slot);

    if (b == NULL || out == NULL) {
        return 0;
    }
    memcpy(out, b + UW2_SAVE_OFS_NPC, UW2_SAVE_NPC_COUNT * UW2_SAVE_NPC_SIZE);
    return 1;
}

int uw2_save_nation_status(const uw2_save *s, unsigned slot, unsigned nation,
                           unsigned other, uint8_t *status)
{
    const uint8_t *b = slot_base(s, slot);
    const size_t at = UW2_SAVE_OFS_NATIONS + (size_t)nation * UW2_SAVE_NATION_SIZE +
                      UW2_SAVE_NATION_STATUS + other;

    if (b == NULL || nation >= UW2_SAVE_NATIONS || other > 0x0Fu ||
        at >= UW2_SAVE_SLOT_SIZE) {
        return 0;
    }
    if (status != NULL) {
        *status = b[at];
    }
    return 1;
}

int uw2_save_fleet(const uw2_save *s, unsigned slot, unsigned hero,
                   uw2_save_fleet_info *out)
{
    const uint8_t *b = slot_base(s, slot);
    const uint8_t *sailor;
    const uint8_t *slots;
    unsigned fleet_id;

    if (b == NULL || out == NULL || hero >= UW2_SAVE_SAILORS) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    /* `protagonist[0x24]` — the hero's fleet number (research `fleets.md`: chain
 * hero -> fleet; `0x59AC` takes slots as `[0xC76E] + 0x2B`) */
    sailor = b + UW2_SAVE_OFS_SAILORS + (size_t)hero * UW2_SAVE_SAILOR_SIZE;
    fleet_id = sailor[UW2_SAVE_SAILOR_FLEET];
    out->fleet_id = fleet_id;
    if (fleet_id >= UW2_SAVE_FLEETS) {
        return 1;                       /* no fleet — 0 ships */
    }
    /* crew: sailors of the same fleet with duty != 0 (`DS:0x2BAD` — list of
 * those on board; duties 1..6 — Commodore…Navigator, `sailors.md`) */
    for (unsigned i = 0; i < UW2_SAVE_SAILORS; i++) {
        const uint8_t *r = b + UW2_SAVE_OFS_SAILORS +
                           (size_t)i * UW2_SAVE_SAILOR_SIZE;

        if (r[UW2_SAVE_SAILOR_FLEET] == (uint8_t)fleet_id &&
            r[UW2_SAVE_SAILOR_DUTY] != 0u) {
            out->crew++;
        }
    }
    slots = b + UW2_SAVE_OFS_FLEETS + (size_t)fleet_id * UW2_SAVE_FLEET_SIZE +
            UW2_SAVE_FLEET_SHIPS;
    for (unsigned i = 0; i < UW2_SAVE_FLEET_SHIPS_N; i++) {
        const uint8_t *sl = slots + (size_t)i * UW2_SAVE_SHIP_SLOT;

        if ((sl[UW2_SAVE_SHIP_STATUS] & UW2_SAVE_SHIP_ON_MASK) != UW2_SAVE_SHIP_ON) {
            continue;
        }
        out->ids[out->ships] = sl[UW2_SAVE_SHIP_INSTANCE];
        out->ships++;
        /* `0x20D0C`: ship cargo — the provisions record with the same number, goods
 * at `+0x16`, `0xFF` — empty */
        {
            const uint8_t *prov = b + UW2_SAVE_OFS_PROVISIONS +
                                  (size_t)i * UW2_SAVE_PROVISION_SIZE;
            int cargo = 0;

            for (unsigned g = 0; g < UW2_SAVE_PROV_GOODS_N; g++) {
                if (prov[UW2_SAVE_PROV_GOODS + g] != 0xFFu) {
                    cargo = 1;
                }
            }
            if (cargo != 0) {
                out->cargo_ships++;
            }
        }
    }
    return 1;
}

int uw2_save_ship_name(const uw2_save *s, unsigned slot, unsigned used, char *out,
                       size_t out_n)
{
    const uint8_t *b = slot_base(s, slot);
    const unsigned id = used + UW2_SAVE_SHIPINST_ID_ADD;
    const size_t at = UW2_SAVE_OFS_SHIPINST + (size_t)id * UW2_SAVE_SHIPINST_SIZE;
    size_t o = 0;

    if (out == NULL || out_n == 0u) {
        return 0;
    }
    out[0] = '\0';
    if (b == NULL || used == 0xFFu || at + UW2_SAVE_SHIP_NAME_LEN > UW2_SAVE_SLOT_SIZE) {
        return 0;
    }
    for (unsigned i = 0; i < UW2_SAVE_SHIP_NAME_LEN; i++) {
        const uint8_t ch = b[at + i];

        if (ch < 0x20u || ch >= 0x7Fu) {
            break;
        }
        if (o + 1u < out_n) {
            out[o++] = (char)ch;
        }
    }
    out[o] = '\0';
    return (o > 0u) ? 1 : 0;
}

int uw2_save_header_port(const uw2_save *s, unsigned slot, unsigned *port)
{
    const size_t at = 1u + (size_t)slot * UW2_SAVE_LABEL_STEP + UW2_SAVE_HDR_PORT;

    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS ||
        at >= s->size || port == NULL) {
        return 0;
    }
    *port = s->data[at];
    return 1;
}

int uw2_save_protagonist(const uw2_save *s, unsigned slot, unsigned *hero)
{
    const size_t at = 1u + (size_t)slot * UW2_SAVE_LABEL_STEP + UW2_SAVE_HDR_HERO;

    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS ||
        at >= s->size || hero == NULL) {
        return 0;
    }
    *hero = s->data[at];
    return 1;
}

/* DISCOVERIES: `0:0x5A22(n)` = `DS:0x7C9C + 7*n` = slot `+0x6E74`, 100 records.
 * Info tab condition (`0x20F5B`..`0x20F99`): a record counts as a discovery when
 * `(flags+6 & 0xC0) == 0x40` and `(flags+6 & 0x20) != 0`. */
unsigned uw2_save_discovery_count(const uw2_save *s, unsigned slot)
{
    const uint8_t *b;
    unsigned n = 0;

    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS) {
        return 0;
    }
    b = s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
    for (unsigned i = 0; i < UW2_SAVE_DISCOVERY_N; i++) {
        const uint8_t f = b[UW2_SAVE_OFS_DISCOVERY +
                            (size_t)i * UW2_SAVE_DISCOVERY_SIZE +
                            UW2_SAVE_DISC_FLAGS];

        if ((f & 0xC0u) == 0x40u && (f & 0x20u) != 0u) {
            n++;
        }
    }
    return n;
}

int uw2_save_have_discovery(const uw2_save *s, unsigned slot)
{
    return (uw2_save_discovery_count(s, slot) > 0u) ? 1 : 0;
}

/* --- journal (`0x79C8`…`0x7CC7` of the slot: 48 records of 16 B each) ---------------- */

unsigned uw2_save_journal_count(const uw2_save *s, unsigned slot)
{
    const uint8_t *b;
    unsigned n = 0;

    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS) {
        return 0;
    }
    b = s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
    /* `0x1E0B2`..`0x1E0C5`: advance until the date word != 0xFFFF, at most 48 */
    for (; n < UW2_SAVE_JOURNAL_N; n++) {
        if (rd16(b + UW2_SAVE_OFS_JOURNAL +
                 (size_t)n * UW2_SAVE_JOURNAL_SIZE) == 0xFFFFu) {
            break;
        }
    }
    return n;
}

int uw2_save_journal_entry(const uw2_save *s, unsigned slot, unsigned i,
                           unsigned out[6])
{
    const uint8_t *b;
    const uint8_t *r;
    unsigned k;

    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS || out == NULL ||
        i >= UW2_SAVE_JOURNAL_N) {
        return 0;
    }
    b = s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
    r = b + UW2_SAVE_OFS_JOURNAL + (size_t)i * UW2_SAVE_JOURNAL_SIZE;
    for (k = 0; k < 6u; k++) {
        out[k] = rd16(r + 2u * k);
    }
    return (out[0] != 0xFFFFu) ? 1 : 0;
}

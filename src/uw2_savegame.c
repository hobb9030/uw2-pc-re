/* uw2_savegame.c - slot writing: game state -> bytes of KOUKAI2.DAT.
 *
 * Layout — `uw2_save.h`; see the `uw2_savegame.h` header.
 */
#include "uw2_savegame.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void wr16(uint8_t *p, unsigned v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static void wr32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static unsigned rd16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static const uint8_t *slot_base(const uw2_save *s, unsigned slot)
{
    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS) {
        return NULL;
    }
    return s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
}

int uw2_sg_months(const uint8_t *image, size_t image_size,
                  uint8_t out[UW2_SG_MONTHS * UW2_SG_MONTH_STRIDE])
{
    const size_t need = (size_t)UW2_SG_MONTHS * UW2_SG_MONTH_STRIDE;

    if (image == NULL || out == NULL || image_size < UW2_SG_MONTHS_IMAGE + need) {
        return 0;
    }
    memcpy(out, image + UW2_SG_MONTHS_IMAGE, need);
    return 1;
}

void uw2_sg_label(const uw2_sg_state *st, const uint8_t *months, char out[16])
{
    static const char *fallback[UW2_SG_MONTHS] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun",
        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };
    char mon[4] = "Jan";
    unsigned m;

    if (out == NULL) {
        return;
    }
    m = (st != NULL && st->month >= 1u && st->month <= UW2_SG_MONTHS) ? st->month - 1u
                                                                     : 0u;
    if (months != NULL) {
        for (unsigned i = 0; i < 3u; i++) {
            const uint8_t ch = months[m * UW2_SG_MONTH_STRIDE + i];

            mon[i] = (ch >= 0x20u && ch < 0x7Fu) ? (char)ch : '\0';
        }
        mon[3] = '\0';
    } else {
        (void)snprintf(mon, sizeof mon, "%s", fallback[m]);
    }
    /* The tag is assembled PIECEWISE (`0x168A8..0x1691B`, session 20 — correction):
 *   month — from the pointer table `DS:0x8ED0 + 2i` -> strings `DS:0x8EA0 + 4i`;
 *   168BB  `[si+3] = '/'`;
 *   168BF  day — TWO digits: `cmp [0x736],8` (day−1), and if it is greater than 8
 *          (day ≥ 10) — tens digit `day/10`, OTHERWISE A SPACE `0x20`; units —
 *          `day % 10` always;
 *   168EF  string `DS:0xA78D` = "/15" — LITERAL: the century in the tag is always "15xx";
 *   168F8  two digits `(year − 1501 + 1)`: for 1522 this is "22" -> "…/1522".
 * Total 11 characters + NUL. The previous version of the port wrote the day without a leading
 * zero (`%u`), which differed from the game for days 1..9 ("May/ 7/1522"). */
    {
        const unsigned day = (st != NULL) ? st->day : 1u;
        const unsigned yr = (st != NULL && st->year >= UW2_SAVE_YEAR_BASE)
                                ? (st->year - UW2_SAVE_YEAR_BASE + 1u) : 1u;
        const char d0 = (day > 9u) ? (char)('0' + (int)(day / 10u)) : ' ';
        const char d1 = (char)('0' + (int)(day % 10u));
        const char y0 = (char)('0' + (int)(yr / 10u));
        const char y1 = (char)('0' + (int)(yr % 10u));

        (void)snprintf(out, 16, "%s/%c%c/15%c%c", mon, d0, d1, y0, y1);
    }
}

int uw2_sg_read(const uw2_save *s, unsigned slot, const uint8_t *image,
                size_t image_size, uw2_sg_state *out)
{
    const uint8_t *b = slot_base(s, slot);
    const uint8_t *f;
    const uint8_t *meta;
    unsigned port;
    unsigned fleet = 0;

    (void)image;
    (void)image_size;

    if (b == NULL || out == NULL) {
        return 0;
    }
    memset(out, 0, sizeof *out);
    out->fleet_index = UW2_SG_NO_FLEET;
    out->year = (unsigned)b[UW2_SAVE_OFS_YEAR] + UW2_SAVE_YEAR_BASE;
    out->month = (unsigned)b[UW2_SAVE_OFS_MONTH] + 1u;
    out->day = (unsigned)b[UW2_SAVE_OFS_DAY] + 1u;
    out->tick = b[UW2_SAVE_OFS_TICK];
    out->port = b[UW2_SAVE_OFS_PORT];
    out->scroll = b[UW2_SAVE_OFS_SCROLL];
    out->cam_x = rd16(b + UW2_SAVE_OFS_CAM_X);
    out->cam_y = rd16(b + UW2_SAVE_OFS_CAM_Y);
    out->player_x = rd16(b + UW2_SAVE_OFS_PLAY_X);
    out->player_y = rd16(b + UW2_SAVE_OFS_PLAY_Y);
    memcpy(out->actors, b + UW2_SAVE_OFS_NPC,
           UW2_SAVE_NPC_COUNT * UW2_SAVE_NPC_SIZE);
    out->gold = (uint32_t)rd16(b + UW2_SAVE_OFS_GOLD) |
                ((uint32_t)rd16(b + UW2_SAVE_OFS_GOLD + 2u) << 16);
    for (unsigned i = 0; i < UW2_SAVE_FAME_HEROES; i++) {
        f = b + UW2_SAVE_OFS_FAME + (size_t)i * UW2_SAVE_FAME_SIZE;
        out->fame[i].trade = (uint16_t)rd16(f);
        out->fame[i].piracy = (uint16_t)rd16(f + 2u);
        out->fame[i].adventure = (uint16_t)rd16(f + 4u);
        out->fame[i].rank = f[UW2_SAVE_FAME_SIZE - 1u];
        memcpy(out->fame[i].rest, f, UW2_SAVE_FAME_SIZE);
    }
    port = out->port;
    if (port < UW2_SAVE_PORTMETA_COUNT) {
        meta = b + UW2_SAVE_OFS_PORTMETA + (size_t)port * UW2_SAVE_PORTMETA_SIZE;
        out->economy = rd16(meta + UW2_SAVE_PM_ECONOMY);
        out->market_invest = rd16(meta + UW2_SAVE_PM_MARKETINV);
        out->industry = rd16(meta + UW2_SAVE_PM_INDUSTRY);
        out->shipyard_invest = rd16(meta + UW2_SAVE_PM_SHIPINV);
        memcpy(out->rates, meta + UW2_SAVE_PM_RATES, UW2_SAVE_PM_RATES_N);
        out->market_id = meta[UW2_SAVE_PM_MARKET_ID];
    }
    /* hero fleet: the fleet number is taken from the SLOT (`protagonist[0x24]`, sailor table
 * `+0x0612`), NOT from the hero record in the image: in our slot, hero 4
 * is fleet 40, not 6 (fleet 6 is NPC Diego Souson; research
 * `game-details/fleets.md`, "Current player's fleet"). */
    {
        const unsigned h = s->data[1u + (size_t)slot * UW2_SAVE_LABEL_STEP +
                                    UW2_SAVE_HDR_HERO];
        uw2_save_fleet_info fi;

        memset(&fi, 0, sizeof fi);
        out->hero = h;
        out->fleet_index = UW2_SG_NO_FLEET;
        if (uw2_save_fleet(s, slot, h, &fi) && fi.fleet_id < UW2_SAVE_FLEETS) {
            fleet = fi.fleet_id;
        }
    }
    if (fleet < UW2_SAVE_FLEETS) {
        out->fleet_index = fleet;
        memcpy(out->fleet, b + UW2_SAVE_OFS_FLEETS + (size_t)fleet * UW2_SAVE_FLEET_SIZE,
               UW2_SAVE_FLEET_SIZE);
    } else {
        out->fleet_index = UW2_SG_NO_FLEET;
    }
    return 1;
}

void uw2_sg_write_slot(uint8_t *slot, const uw2_sg_state *st)
{
    uint8_t *f;
    uint8_t *meta;

    if (slot == NULL || st == NULL) {
        return;
    }
    slot[UW2_SAVE_OFS_SCROLL] = (uint8_t)st->scroll;
    slot[UW2_SAVE_OFS_YEAR] = (uint8_t)((st->year >= UW2_SAVE_YEAR_BASE)
                                           ? (st->year - UW2_SAVE_YEAR_BASE)
                                           : 0u);
    slot[UW2_SAVE_OFS_MONTH] = (uint8_t)((st->month >= 1u) ? (st->month - 1u) : 0u);
    slot[UW2_SAVE_OFS_DAY] = (uint8_t)((st->day >= 1u) ? (st->day - 1u) : 0u);
    slot[UW2_SAVE_OFS_TICK] = (uint8_t)(st->tick & 0x7Fu);
    slot[UW2_SAVE_OFS_PORT] = (uint8_t)st->port;
    wr16(slot + UW2_SAVE_OFS_CAM_X, st->cam_x);
    wr16(slot + UW2_SAVE_OFS_CAM_Y, st->cam_y);
    wr16(slot + UW2_SAVE_OFS_PLAY_X, st->player_x);
    wr16(slot + UW2_SAVE_OFS_PLAY_Y, st->player_y);
    memcpy(slot + UW2_SAVE_OFS_NPC, st->actors,
           UW2_SAVE_NPC_COUNT * UW2_SAVE_NPC_SIZE);
    wr32(slot + UW2_SAVE_OFS_GOLD, st->gold);
    for (unsigned i = 0; i < UW2_SAVE_FAME_HEROES; i++) {
        f = slot + UW2_SAVE_OFS_FAME + (size_t)i * UW2_SAVE_FAME_SIZE;
        /* 14 B of the fame record: write its same bytes, but with our fields */
        memcpy(f, st->fame[i].rest, UW2_SAVE_FAME_SIZE);
        wr16(f, st->fame[i].trade);
        wr16(f + 2u, st->fame[i].piracy);
        wr16(f + 4u, st->fame[i].adventure);
        f[UW2_SAVE_FAME_SIZE - 1u] = st->fame[i].rank;
    }
    if (st->port < UW2_SAVE_PORTMETA_COUNT) {
        meta = slot + UW2_SAVE_OFS_PORTMETA +
               (size_t)st->port * UW2_SAVE_PORTMETA_SIZE;
        wr16(meta + UW2_SAVE_PM_ECONOMY, st->economy);
        wr16(meta + UW2_SAVE_PM_MARKETINV, st->market_invest);
        wr16(meta + UW2_SAVE_PM_INDUSTRY, st->industry);
        wr16(meta + UW2_SAVE_PM_SHIPINV, st->shipyard_invest);
        memcpy(meta + UW2_SAVE_PM_RATES, st->rates, UW2_SAVE_PM_RATES_N);
        meta[UW2_SAVE_PM_MARKET_ID] = (uint8_t)st->market_id;
    }
    if (st->fleet_index < UW2_SAVE_FLEETS) {
        memcpy(slot + UW2_SAVE_OFS_FLEETS +
                   (size_t)st->fleet_index * UW2_SAVE_FLEET_SIZE,
               st->fleet, UW2_SAVE_FLEET_SIZE);
    }
}

void uw2_sg_write_header(uint8_t *file, unsigned slot, const uw2_sg_state *st,
                         const uint8_t *months)
{
    const size_t at = 1u + (size_t)slot * UW2_SAVE_LABEL_STEP;
    char label[16];

    if (file == NULL || st == NULL || slot >= UW2_SAVE_SLOTS ||
        at + UW2_SAVE_LABEL_STEP > UW2_SAVE_HEADER) {
        return;
    }
    uw2_sg_label(st, months, label);
    /* 12 B tag: 11 characters and NUL; pad the tail with zeros */
    for (unsigned i = 0; i < UW2_SG_LABEL_BYTES; i++) {
        file[at + i] = (uint8_t)label[i];
    }
    file[at + UW2_SAVE_HDR_PORT] = (uint8_t)st->port;
    file[at + UW2_SAVE_HDR_HERO] = (uint8_t)st->hero;
}

int uw2_sg_write_file(const char *src, const char *dst, unsigned slot,
                      const uw2_sg_state *st, const uint8_t *months, uw2_err *err)
{
    uw2_buf file;
    int ok = 0;

    memset(&file, 0, sizeof file);
    if (src == NULL || dst == NULL || st == NULL || slot >= UW2_SAVE_SLOTS) {
        uw2_err_set(err, "slot record: empty arguments");
        return 0;
    }
    /* read the source as is: it is the reference, we do not touch it */
    if (!uw2_read_file(src, &file, err)) {
        return 0;
    }
    if (file.size != UW2_SAVE_FILE_SIZE) {
        uw2_err_set(err, "%s: %lu bytes, expected %u", src, (unsigned long)file.size,
                    UW2_SAVE_FILE_SIZE);
        uw2_buf_free(&file);
        return 0;
    }
    uw2_sg_write_slot(file.data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE,
                      st);
    uw2_sg_write_header(file.data, slot, st, months);
    ok = uw2_write_file(dst, file.data, file.size, err);
    uw2_buf_free(&file);
    return ok;
}

int uw2_sg_write_block_file(const char *src, const char *dst, unsigned slot,
                            const uint8_t *block, const uw2_sg_state *st,
                            const uint8_t *months, uw2_err *err)
{
    uw2_buf file;
    int ok = 0;

    memset(&file, 0, sizeof file);
    if (src == NULL || dst == NULL || block == NULL || st == NULL ||
        slot >= UW2_SAVE_SLOTS) {
        uw2_err_set(err, "slot record: empty arguments");
        return 0;
    }
    if (!uw2_read_file(src, &file, err)) {
        return 0;
    }
    if (file.size != UW2_SAVE_FILE_SIZE) {
        uw2_err_set(err, "%s: %lu bytes, expected %u", src, (unsigned long)file.size,
                    UW2_SAVE_FILE_SIZE);
        uw2_buf_free(&file);
        return 0;
    }
    memcpy(file.data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE, block,
           UW2_SAVE_SLOT_SIZE);
    uw2_sg_write_header(file.data, slot, st, months);
    ok = uw2_write_file(dst, file.data, file.size, err);
    uw2_buf_free(&file);
    return ok;
}

unsigned uw2_sg_diff(const uint8_t *a, const uint8_t *b, size_t n, long *first)
{
    unsigned count = 0;

    if (first != NULL) {
        *first = -1;
    }
    if (a == NULL || b == NULL) {
        return 0;
    }
    for (size_t i = 0; i < n; i++) {
        if (a[i] != b[i]) {
            if (count == 0u && first != NULL) {
                *first = (long)i;
            }
            count++;
        }
    }
    return count;
}

/* uw2_nbwithdraw.c - crew withdrawal by Loyalty (doc-first [D]). */
#include "uw2_nbwithdraw.h"

#include <string.h>

#include "uw2_duel.h"
#include "uw2_nbenc.h"
#include "uw2_save.h"

static void nbw_wr16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)(v >> 8);
}

static void nbw_name_part(const uint8_t *slot, unsigned id, unsigned off,
                          char *out, size_t cap)
{
    const uint8_t *sp;
    size_t n = 0u;

    if (out == NULL || cap == 0u) {
        return;
    }
    out[0] = '\0';
    if (slot == NULL || id >= UW2_SAVE_SAILORS) {
        return;
    }
    sp = slot + UW2_SAVE_OFS_SAILORS + (size_t)id * UW2_SAVE_SAILOR_SIZE + off;
    while (n + 1u < cap && n < 9u && sp[n] != 0u) {
        out[n] = (char)sp[n];
        n++;
    }
    out[n] = '\0';
    while (n > 0u && out[n - 1u] == ' ') {
        out[--n] = '\0';
    }
}

int uw2_nbw_captain_name(const uint8_t *slot, unsigned id, char *out,
                         size_t cap)
{
    char first[10];
    char last[10];
    size_t a;

    if (out == NULL || cap == 0u) {
        return 0;
    }
    if (slot == NULL || id >= UW2_SAVE_SAILORS) {
        out[0] = '\0';
        return 0;
    }
    nbw_name_part(slot, id, 0u, first, sizeof first);
    nbw_name_part(slot, id, 9u, last, sizeof last);
    for (a = 0u; a + 1u < cap && first[a] != '\0'; a++) {
        out[a] = first[a];
    }
    if (a > 0u && a + 1u < cap && last[0] != '\0') {
        out[a++] = ' ';
    }
    for (size_t b = 0u; a + 1u < cap && last[b] != '\0'; b++) {
        out[a++] = last[b];
    }
    out[a] = '\0';
    return 1;
}

int uw2_nbw_captain_last(const uint8_t *slot, unsigned id, char *out,
                         size_t cap)
{
    if (slot == NULL || id >= UW2_SAVE_SAILORS || out == NULL || cap == 0u) {
        if (out != NULL && cap > 0u) {
            out[0] = '\0';
        }
        return 0;
    }
    nbw_name_part(slot, id, 9u, out, cap);
    return 1;
}

static unsigned nbw_strength(const uw2_nbattle *b, const uint8_t *slot,
                             unsigned side_a, unsigned side_b)
{
    unsigned total = 0u;

    if (side_a < UW2_SAVE_FLEETS) {
        total += uw2_nbenc_rating(slot, side_a);
    }
    if (side_b < UW2_SAVE_FLEETS) {
        total += uw2_nbenc_rating(slot, side_b);
    }
    (void)b;
    return total;
}

/* Dismissal at 0x13EE5 + freeing the ship (like ns_clear_player_ship). */
static void nbw_dismiss(uint8_t *slot, const uw2_nb_ship *ship,
                        unsigned captain, uint32_t *rng)
{
    uint8_t *sp;
    uint8_t *roster;
    uint8_t *fl;
    uint8_t *sl;
    uint8_t *pr;
    uint8_t *inst;
    unsigned inst_id;
    unsigned ship_slot;

    if (slot == NULL || ship == NULL || captain >= UW2_SAVE_SAILORS) {
        return;
    }
    sp = slot + UW2_SAVE_OFS_SAILORS + (size_t)captain * UW2_SAVE_SAILOR_SIZE;
    roster = slot + UW2_NBW_ROSTER_OFS;
    for (unsigned i = 0u; i < UW2_NBW_ROSTER_N; i++) {
        if ((unsigned)roster[i] == captain) {
            roster[i] = 0xFFu;
            break;
        }
    }
    sp[UW2_NBW_SAILOR_FLEET] = 0xFFu;
    sp[UW2_NBW_SAILOR_DUTY] = 0u;
    sp[UW2_NBW_SAILOR_PORT] = (uint8_t)(UW2_NBW_PORT_BASE +
        uw2_duel_random(rng, UW2_NBW_PORT_ROLL));

    if (ship->fleet_id >= UW2_SAVE_FLEETS ||
        ship->slot >= UW2_SAVE_FLEET_SHIPS_N) {
        return;
    }
    ship_slot = ship->slot;
    fl = slot + UW2_SAVE_OFS_FLEETS + (size_t)ship->fleet_id * UW2_SAVE_FLEET_SIZE;
    sl = fl + UW2_SAVE_FLEET_SHIPS + (size_t)ship_slot * UW2_SAVE_SHIP_SLOT;
    pr = slot + UW2_SAVE_OFS_PROVISIONS +
         (size_t)ship_slot * UW2_SAVE_PROVISION_SIZE;
    inst_id = (unsigned)sl[UW2_SAVE_SHIP_INSTANCE];
    if (inst_id < 65u) {
        inst = slot + UW2_SAVE_OFS_SHIPINST +
               (size_t)inst_id * UW2_SAVE_SHIPINST_SIZE;
        inst[0x11] = 0xFFu;
        inst[0x12] = 0u;
        inst[0x13] = 0u;
        nbw_wr16(inst + 0x14, 0u);
        nbw_wr16(inst + 0x16, 0u);
    }
    sl[0] = 0u;
    sl[1] = 0u;
    sl[2] = 0xFFu;
    sl[3] = 0xFFu;
    sl[4] = 0xFFu;
    sl[5] = 0xFFu;
    sl[6] = 0xFFu;
    sl[UW2_SAVE_SHIP_STATUS] = 0u;

    nbw_wr16(pr + 0x00u, 0u);
    nbw_wr16(pr + 0x02u, 0u);
    nbw_wr16(pr + 0x04u, 0u);
    nbw_wr16(pr + 0x06u, 0u);
    pr[0x08] = 0x19u;
    pr[0x0A] = 0u;
    pr[0x0B] = 0u;
    for (unsigned k = 0u; k < UW2_SAVE_PROV_GOODS_N; k++) {
        nbw_wr16(pr + 0x0C + 2u * k, 0u);
        pr[UW2_SAVE_PROV_GOODS + k] = 0xFFu;
    }
    pr[0x1B] = 0xFFu;
    pr[0x1C] = 0u;
    pr[0x1D] = 0u;
}

static unsigned nbw_loyalty(const uint8_t *slot, unsigned captain)
{
    const uint8_t *sp;

    if (slot == NULL || captain >= UW2_SAVE_SAILORS) {
        return 255u;
    }
    sp = slot + UW2_SAVE_OFS_SAILORS + (size_t)captain * UW2_SAVE_SAILOR_SIZE;
    return (unsigned)sp[UW2_NBW_SAILOR_LOYALTY];
}

static unsigned nbw_personality(const uint8_t *slot, unsigned captain)
{
    const uint8_t *sp;

    if (slot == NULL || captain >= UW2_SAVE_SAILORS) {
        return 0u;
    }
    sp = slot + UW2_SAVE_OFS_SAILORS + (size_t)captain * UW2_SAVE_SAILOR_SIZE;
    return (unsigned)sp[UW2_NBW_SAILOR_PERS];
}

/* Common pass: selects ships of the player's side (except the flagship) whose
 * captain has Loyalty < 40; message_base — 787 at start or 791 on withdrawal. */
static unsigned nbw_collect(uw2_nbattle *b, uint8_t *slot, unsigned hero,
                            uint32_t *rng, uw2_nbw_event *out, unsigned cap,
                            unsigned message_base)
{
    unsigned count = 0u;

    if (b == NULL || slot == NULL) {
        return 0u;
    }
    for (unsigned i = 0u; i < b->ship_count && count < cap; i++) {
        uw2_nb_ship *s = &b->ships[i];
        unsigned captain;

        if (s->side != 0u || s->flagship || s->withdrawn) {
            continue;
        }
        if (b->side_ids[0] < UW2_SAVE_FLEETS &&
            s->fleet_id != b->side_ids[0]) {
            continue;
        }
        captain = s->captain_id;
        if (captain >= UW2_SAVE_SAILORS || captain == hero) {
            continue;
        }
        if (nbw_loyalty(slot, captain) >= UW2_NBW_LOYALTY_LIMIT) {
            continue;
        }
        if (message_base == UW2_NBW_MSG_WITHDRAW0) {
            const unsigned sel = (nbw_personality(slot, captain) >> 6) & 3u;

            if (out != NULL) {
                out[count].message = UW2_NBW_MSG_WITHDRAW0 + sel;
            }
        } else {
            if (out != NULL) {
                out[count].message = message_base;
            }
        }
        if (out != NULL) {
            out[count].ship_index = i;
            out[count].captain = captain;
        }
        nbw_dismiss(slot, s, captain, rng);
        s->withdrawn = 1;
        s->hull = 0u;
        s->crew = 0u;
        count++;
    }
    return count;
}

unsigned uw2_nbw_withdraw_mates(uw2_nbattle *b, uint8_t *slot, unsigned hero,
                                uint32_t *rng, uw2_nbw_event *out,
                                unsigned cap)
{
    unsigned player_strength;
    unsigned enemy_strength;

    if (b == NULL || slot == NULL) {
        return 0u;
    }
    player_strength = nbw_strength(b, slot, b->side_ids[0], b->side_ids[2]);
    enemy_strength = nbw_strength(b, slot, b->side_ids[1], b->side_ids[3]);
    if (enemy_strength < player_strength + UW2_NBW_STRENGTH_GAP) {
        return 0u;
    }
    return nbw_collect(b, slot, hero, rng, out, cap, UW2_NBW_MSG_WITHDRAW0);
}

unsigned uw2_nbw_retreat_losses(uw2_nbattle *b, uint8_t *slot, unsigned hero,
                                uint32_t *rng, uw2_nbw_event *out,
                                unsigned cap)
{
    if (b == NULL || slot == NULL) {
        return 0u;
    }
    if (b->outcome != UW2_NB_OUT_PLAYER_WITHDREW &&
        b->outcome != UW2_NB_OUT_SURRENDERED) {
        return 0u;
    }
    return nbw_collect(b, slot, hero, rng, out, cap, UW2_NBW_MSG_LOST);
}

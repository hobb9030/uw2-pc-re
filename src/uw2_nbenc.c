/* uw2_nbenc.c — pre-naval-battle dialogue (see uw2_nbenc.h). */
#include "uw2_nbenc.h"

#include <stdio.h>
#include <string.h>

#include "uw2_duel.h"
#include "uw2_save.h"

#define NBENC_SHIP_DURABILITY 2u

int uw2_nbenc_is_pirate(unsigned fleet)
{
    return (fleet >= 60u && fleet <= 69u) ? 1 : 0;
}

int uw2_nbenc_is_merchant(unsigned fleet)
{
    const unsigned block = fleet % 10u;

    return (fleet < 60u && block >= 1u && block <= 4u) ? 1 : 0;
}

unsigned uw2_nbenc_rating(const uint8_t *slot, unsigned fleet)
{
    const uint8_t *fl;
    unsigned sum = 0u;

    if (slot == NULL || fleet >= UW2_SAVE_FLEETS) {
        return 0u;
    }
    fl = slot + UW2_SAVE_OFS_FLEETS + (size_t)fleet * UW2_SAVE_FLEET_SIZE;
    for (unsigned i = 0u; i < UW2_SAVE_FLEET_SHIPS_N; i++) {
        const uint8_t *sh = fl + UW2_SAVE_FLEET_SHIPS +
                            (size_t)i * UW2_SAVE_SHIP_SLOT;

        if ((sh[UW2_SAVE_SHIP_STATUS] & UW2_SAVE_SHIP_ON_MASK) ==
            UW2_SAVE_SHIP_ON) {
            sum += (unsigned)sh[NBENC_SHIP_DURABILITY];
        }
    }
    return ((sum + 4u) / 5u) & 0xFFu;
}

int uw2_nbenc_merchant_offer(unsigned enemy_fleet, unsigned player_strength,
                             unsigned merchant_strength)
{
    if (!uw2_nbenc_is_merchant(enemy_fleet)) {
        return 0;
    }
    return (player_strength > (3u * merchant_strength) / 2u) ? 1 : 0;
}

int uw2_nbenc_flee(unsigned luck, unsigned navigation_level, uint32_t *rng)
{
    if (rng == NULL) {
        return 0;
    }
    return ((luck + navigation_level) > uw2_duel_random(rng, 150u)) ? 1 : 0;
}

unsigned uw2_nbenc_mate_line(unsigned player_strength, unsigned enemy_strength)
{
    return (((3u * player_strength) / 2u) >= enemy_strength)
               ? UW2_NBENC_MSG_MATE_GOOD
               : UW2_NBENC_MSG_MATE_BAD;
}

unsigned uw2_nbenc_attack_line(unsigned enemy_fleet, int has_route)
{
    if (uw2_nbenc_is_pirate(enemy_fleet)) {
        return has_route ? UW2_NBENC_MSG_PIRATE_ROUTE : UW2_NBENC_MSG_PIRATE;
    }
    return UW2_NBENC_MSG_STOP;
}

unsigned uw2_nbenc_defend_line(unsigned enemy_fleet, unsigned objective)
{
    if (uw2_nbenc_is_pirate(enemy_fleet)) {
        return UW2_NBENC_MSG_ENEMY_PIRATE;
    }
    if (objective == 3u) {
        return UW2_NBENC_MSG_ARREST;
    }
    return UW2_NBENC_MSG_ENEMY_OTHER;
}

unsigned uw2_nbenc_reply_line(unsigned enemy_fleet, int refused_offer)
{
    if (uw2_nbenc_is_pirate(enemy_fleet)) {
        return UW2_NBENC_MSG_PIRATE_REPLY;
    }
    if (refused_offer) {
        return UW2_NBENC_MSG_REFUSE;
    }
    return UW2_NBENC_MSG_CHALLENGE;
}

unsigned uw2_nbenc_surrender_line(unsigned enemy_fleet, uint32_t gold)
{
    if (!uw2_nbenc_is_pirate(enemy_fleet)) {
        return UW2_NBENC_MSG_SURR_NATION;
    }
    if (gold < 1000u) {
        return UW2_NBENC_MSG_SURR_LOW;
    }
    if (gold >= 10000u) {
        return UW2_NBENC_MSG_SURR_HIGH;
    }
    return UW2_NBENC_MSG_SURR_MID;
}

unsigned uw2_nbenc_outcome(unsigned choice)
{
    switch (choice) {
    case UW2_NBENC_OFFER: return 2u;
    case UW2_NBENC_FLEE: return 3u;
    case UW2_NBENC_SURRENDER: return 9u;
    case UW2_NBENC_FIGHT:
    default: return 0u;
    }
}

void uw2_nbenc_text(const uw2_text_bank *msg, unsigned number,
                    const char *a1, const char *a2, char *out, size_t cap)
{
    const char *tpl = (msg != NULL) ? uw2_text_at(msg, number, 0) : NULL;
    const char *args[2];
    unsigned ai = 0u;
    size_t o = 0u;

    if (out == NULL || cap == 0u) {
        return;
    }
    out[0] = '\0';
    if (tpl == NULL) {
        return;
    }
    args[0] = a1;
    args[1] = a2;
    for (const char *p = tpl; *p != '\0' && o + 1u < cap;) {
        if (*p != '%') {
            out[o++] = *p++;
            continue;
        }
        if (p[1] == '%') {
            out[o++] = '%';
            p += 2;
            continue;
        }
        if (p[1] == 's') {
            const char *s = (ai < 2u && args[ai] != NULL) ? args[ai] : "";
            ai++;
            while (*s != '\0' && o + 1u < cap) {
                out[o++] = *s++;
            }
            p += 2;
            continue;
        }
        out[o++] = *p++;
    }
    out[o] = '\0';
}

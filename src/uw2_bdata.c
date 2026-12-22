/* uw2_bdata.c — duel fighters from the raw save slot. */
#include "uw2_bdata.h"

#include <stdio.h>
#include <string.h>

#include "uw2_item.h"
#include "uw2_save.h"

static unsigned bd_rd16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

int uw2_bdata_read_sailor(const uint8_t *slot, unsigned sailor_id,
                          uw2_duel_fighter *out)
{
    const uint8_t *sp;

    if (slot == NULL || out == NULL || sailor_id >= UW2_SAVE_SAILORS) {
        return 0;
    }
    sp = slot + UW2_SAVE_OFS_SAILORS +
         (size_t)sailor_id * UW2_SAVE_SAILOR_SIZE;
    memset(out, 0, sizeof *out);
    out->sailor_id = sailor_id;
    out->leadership = sp[0x14];
    out->seamanship = sp[0x15];
    out->knowledge = sp[0x16];
    out->intuition = sp[0x17];
    out->courage = sp[0x18];
    out->swordplay = sp[0x19];
    out->charm = sp[0x1A];
    out->luck = sp[0x1B];
    out->navigation_level = sp[0x1C];
    out->battle_level = sp[0x1D];
    out->navigation_experience = bd_rd16(sp + 0x1E);
    out->battle_experience = bd_rd16(sp + 0x20);
    out->skills = sp[0x28];
    out->weapon_id = 0xFFu;
    out->armor_id = 0xFFu;
    return 1;
}

void uw2_bdata_load_player_equipment(const uint8_t *slot, uw2_duel_fighter *f)
{
    unsigned i;

    if (f == NULL) {
        return;
    }
    f->weapon = 0u;
    f->weapon_kind = 0u;
    f->weapon_id = 0xFFu;
    f->armor = 0u;
    f->armor_id = 0xFFu;
    if (slot == NULL) {
        return;
    }
    for (i = 0u; i < UW2_IT_INVENTORY; i++) {
        const unsigned item = slot[UW2_SAVE_OFS_ITEMS + i];
        const uint8_t *rec;
        unsigned flags;
        unsigned type;
        unsigned rating;

        if (item == UW2_IT_EMPTY || item >= UW2_IT_COUNT) {
            continue;
        }
        rec = slot + UW2_IT_TABLE_OFS + (size_t)item * UW2_IT_REC_SIZE;
        flags = rec[UW2_IT_OF_FLAGS];
        if ((flags & UW2_IT_F_IN_USE) == 0u) {
            continue;
        }
        type = flags & UW2_IT_KIND_MASK;
        rating = rec[UW2_IT_OF_RATING];
        if (rating == 0u) {
            continue;
        }
        if (type <= 3u && f->weapon == 0u) {
            f->weapon = rating;
            f->weapon_kind = type;
            f->weapon_id = item;
        } else if (type == UW2_IT_K_ARMOR && f->armor == 0u) {
            f->armor = rating;
            f->armor_id = item;
        }
        if (f->weapon != 0u && f->armor != 0u) {
            break;
        }
    }
}

int uw2_bdata_player(const uint8_t *slot, unsigned hero,
                     uw2_duel_fighter *out)
{
    if (!uw2_bdata_read_sailor(slot, hero, out)) {
        return 0;
    }
    uw2_bdata_load_player_equipment(slot, out);
    return 1;
}

int uw2_bdata_npc(const uint8_t *slot, unsigned sailor_id,
                   uw2_duel_fighter *out)
{
    if (!uw2_bdata_read_sailor(slot, sailor_id, out)) {
        return 0;
    }
    uw2_duel_generate_npc_equipment(out);
    return 1;
}

static void bd_item_name(const uint8_t *slot, unsigned id,
                         char *out, size_t cap)
{
    unsigned n = 0u;

    if (out == NULL || cap == 0u) {
        return;
    }
    out[0] = '\0';
    if (slot != NULL && id < UW2_IT_COUNT) {
        const uint8_t *rec = slot + UW2_IT_TABLE_OFS +
                             (size_t)id * UW2_IT_REC_SIZE;

        while (n + 1u < cap && n < 16u &&
               rec[UW2_IT_OF_NAME + n] != 0u) {
            out[n] = (char)rec[UW2_IT_OF_NAME + n];
            n++;
        }
        out[n] = '\0';
    }
}

void uw2_bdata_equipment_caption(const uint8_t *slot,
                                 const uw2_duel_fighter *f, int weapon,
                                 int protagonist, char *out, size_t cap)
{
    char name[32];
    unsigned id = 0u;

    if (out == NULL || cap == 0u) {
        return;
    }
    out[0] = '\0';
    if (f == NULL) {
        return;
    }
    name[0] = '\0';
    id = weapon ? f->weapon_id : f->armor_id;
    if (id < UW2_IT_COUNT) {
        bd_item_name(slot, id, name, sizeof name);
    } else if (weapon) {
        if (f->weapon_kind == 2u && f->weapon == 15u) {
            (void)snprintf(name, sizeof name, "Saber");
        } else if (f->weapon_kind == 2u && f->weapon == 20u) {
            (void)snprintf(name, sizeof name, "Scimitar");
        } else if (f->weapon_kind == 0u && f->weapon == 25u) {
            (void)snprintf(name, sizeof name, "Basterd Sword");
        } else if (f->weapon_kind == 1u && f->weapon == 25u) {
            (void)snprintf(name, sizeof name, "Flamberge");
        } else if (f->weapon_kind == 3u && f->weapon == 25u) {
            (void)snprintf(name, sizeof name, "Claymore");
        } else if (f->weapon_kind == 3u && f->weapon == 30u) {
            (void)snprintf(name, sizeof name, "Blue Crescent");
        }
    } else {
        if (f->armor == 20u) {
            (void)snprintf(name, sizeof name, "Chain Mail");
        } else if (f->armor == 30u) {
            (void)snprintf(name, sizeof name, "Half Plate");
        } else if (f->armor == 40u) {
            (void)snprintf(name, sizeof name, "Plate Mail");
        }
    }
    if (name[0] == '\0') {
        return;
    }
    if (protagonist) {
        (void)snprintf(out, cap, "%14s", name);
    } else {
        (void)snprintf(out, cap, "%s", name);
    }
}

void uw2_bdata_write_sailor_combat(uint8_t *slot, unsigned sailor_id,
                                   const uw2_duel_fighter *f)
{
    uint8_t *sp;
    unsigned experience;

    if (slot == NULL || f == NULL || sailor_id >= UW2_SAVE_SAILORS) {
        return;
    }
    sp = slot + UW2_SAVE_OFS_SAILORS +
         (size_t)sailor_id * UW2_SAVE_SAILOR_SIZE;
    sp[0x14] = (uint8_t)f->leadership;
    sp[0x15] = (uint8_t)f->seamanship;
    sp[0x16] = (uint8_t)f->knowledge;
    sp[0x17] = (uint8_t)f->intuition;
    sp[0x18] = (uint8_t)f->courage;
    sp[0x19] = (uint8_t)f->swordplay;
    sp[0x1D] = (uint8_t)f->battle_level;
    experience = f->battle_experience & 0xFFFFu;
    sp[0x20] = (uint8_t)(experience & 0xFFu);
    sp[0x21] = (uint8_t)((experience >> 8) & 0xFFu);
}

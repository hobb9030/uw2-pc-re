/* uw2_bdata.h — reading duel fighters from the save slot.
 *
 * The slot is a raw pointer to 0x7CC8 bytes (without the KOUKAI2.DAT header).
 * The module knows nothing of SDL/windows; it is needed by both the duel and the future naval battle. */
#ifndef UW2_BDATA_H_INCLUDED
#define UW2_BDATA_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_duel.h"

/* Sailor record: name, attributes +0x14..+0x1B, Navigation +0x1C,
 * Battle +0x1D, experience +0x1E/+0x20, fleet +0x24, duty +0x26. */
int uw2_bdata_read_sailor(const uint8_t *slot, unsigned sailor_id,
                          uw2_duel_fighter *out);

/* Equipped weapon/armor from the slot's inventory (+0x1DC1) and the item table
 * (+0x7130). The first equipped item of family 0..3 / type 6 is taken. */
void uw2_bdata_load_player_equipment(const uint8_t *slot, uw2_duel_fighter *f);

/* Protagonist: sailor record hero + equipment from the inventory. */
int uw2_bdata_player(const uint8_t *slot, unsigned hero,
                     uw2_duel_fighter *out);

/* NPC captain: sailor record sailor_id + level-generated
 * equipment (original 0x178CC), not the protagonist's inventory. */
int uw2_bdata_npc(const uint8_t *slot, unsigned sailor_id,
                   uw2_duel_fighter *out);

/* Caption for one weapon/armor slot of a duel fighter.
 * Empty/no item produces an empty string (the original skips the text);
 * synthetic NPC equipment uses its generated item name.  For the
 * protagonist the caption is formatted as "%14s" (right-aligned in 14
 * columns), for the opponent as "%s"; see dueling.md and the decoded
 * format strings DS:0xA53C..0xA547. */
void uw2_bdata_equipment_caption(const uint8_t *slot,
                                 const uw2_duel_fighter *f, int weapon,
                                 int protagonist, char *out, size_t cap);

/* Write the sailor's battle fields back (attributes +0x14..+0x19, Battle Level
 * +0x1D and experience +0x20) after the duel/battle. The other fields of the record are untouched. */
void uw2_bdata_write_sailor_combat(uint8_t *slot, unsigned sailor_id,
                                   const uw2_duel_fighter *f);

#endif /* UW2_BDATA_H_INCLUDED */

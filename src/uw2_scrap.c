/* uw2_scrap.c - "Scrap": selection table, prompt, and "scrap the ship".
 *
 * See the header `uw2_scrap.h`; analysis in `notes/findings/port-screen.md` §21.
 */
#include "uw2_scrap.h"

#include <string.h>

static const uint8_t *slot_base(const uw2_save *s, unsigned slot)
{
    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS) {
        return NULL;
    }
    return s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
}

static uint8_t *slot_base_mut(uw2_save *s, unsigned slot)
{
    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS) {
        return NULL;
    }
    return s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
}

/* Hero's fleet: `protagonist[0x24]` (`0x59AC` takes the fleet record from `[0xC76E]`,
 * which is set to this number on load). */
static const uint8_t *fleet_rec(const uw2_save *s, unsigned slot, unsigned hero)
{
    const uint8_t *b = slot_base(s, slot);
    unsigned fleet;

    if (b == NULL || hero >= UW2_SAVE_SAILORS) {
        return NULL;
    }
    fleet = b[UW2_SAVE_OFS_SAILORS + (size_t)hero * UW2_SAVE_SAILOR_SIZE +
              UW2_SAVE_SAILOR_FLEET];
    if (fleet >= UW2_SAVE_FLEETS) {
        return NULL;
    }
    return b + UW2_SAVE_OFS_FLEETS + (size_t)fleet * UW2_SAVE_FLEET_SIZE;
}

static unsigned ship_on(const uint8_t *sl)
{
    return ((sl[UW2_SAVE_SHIP_STATUS] & UW2_SAVE_SHIP_ON_MASK) == UW2_SAVE_SHIP_ON)
               ? 1u
               : 0u;
}

unsigned uw2_sc_ships(const uw2_save *s, unsigned slot, unsigned hero,
                      unsigned out_slots[UW2_SAVE_FLEET_SHIPS_N])
{
    const uint8_t *fl = fleet_rec(s, slot, hero);
    unsigned n = 0;

    if (fl == NULL) {
        return 0;
    }
    for (unsigned i = 0; i < UW2_SAVE_FLEET_SHIPS_N; i++) {
        const uint8_t *sl = fl + UW2_SAVE_FLEET_SHIPS + (size_t)i * UW2_SAVE_SHIP_SLOT;

        /* `0x12ACA`: `[di+8] & 0x30 == 0x10` -> slot into `[0x73A]`, counter++ */
        if (ship_on(sl)) {
            if (out_slots != NULL) {
                out_slots[n] = i;
            }
            n++;
        }
    }
    return n;
}

int uw2_sc_pick_build(const uw2_save *s, unsigned slot, unsigned hero,
                      uw2_sc_pick *out)
{
    const uint8_t *b = slot_base(s, slot);
    const uint8_t *fl = fleet_rec(s, slot, hero);

    if (b == NULL || fl == NULL || out == NULL) {
        return 0;
    }
    memset(out, 0, sizeof *out);
    out->rows = uw2_sc_ships(s, slot, hero, out->row_slot);
    for (unsigned g = 0; g < out->rows; g++) {
        const unsigned ship = out->row_slot[g];
        const uint8_t *prov = b + UW2_SAVE_OFS_PROVISIONS +
                              (size_t)ship * UW2_SAVE_PROVISION_SIZE;
        const unsigned k = out->picks;
        int *r = out->rect[k];

        /* `0x1F3ED`: scrapped ships (`provisions+0x1B & 0x80`) are skipped */
        if ((prov[UW2_SC_PROV_CAPTAIN] & 0x80u) != 0u) {
            continue;
        }
        r[0] = UW2_SC_HIT_X1;
        r[1] = UW2_SC_HIT_X2;
        r[2] = (int)((g + UW2_SC_HIT_Y0_ADD) * UW2_SC_ROW_H);
        r[3] = (int)(g * UW2_SC_ROW_H) + UW2_SC_HIT_Y1_ADD;
        out->pick_slot[k] = ship;
        out->pick_row[k] = g;
        out->picks++;
    }
    /* last entry — "cancel": `0x68/0x1C0/0x20/0x50 + 0x18*[0xA560]` */
    {
        int *r = out->rect[out->picks];

        r[0] = UW2_SC_CANCEL_X1;
        r[1] = UW2_SC_CANCEL_X2;
        r[2] = UW2_SC_CANCEL_Y1;
        r[3] = (int)(out->picks * UW2_SC_ROW_H) + UW2_SC_CANCEL_Y2_ADD;
    }
    out->rects = out->picks + 1u;
    return 1;
}

int uw2_sc_hit(const uw2_sc_pick *p, int x, int y)
{
    if (p == NULL) {
        return -1;
    }
    for (unsigned i = 0; i < p->rects && i < UW2_SAVE_FLEET_SHIPS_N + 1u; i++) {
        const int *r = p->rect[i];

        if (x >= r[0] && x <= r[1] && y >= r[2] && y <= r[3]) {
            return (int)i;
        }
    }
    return -1;
}

int uw2_sc_is_scrapped(const uw2_save *s, unsigned slot, unsigned ship)
{
    const uint8_t *b = slot_base(s, slot);

    if (b == NULL || ship >= UW2_SAVE_FLEET_SHIPS_N) {
        return 0;
    }
    return ((b[UW2_SAVE_OFS_PROVISIONS + (size_t)ship * UW2_SAVE_PROVISION_SIZE +
              UW2_SC_PROV_CAPTAIN] &
             0x80u) != 0u)
               ? 1
               : 0;
}

uw2_sc_ask uw2_sc_ask_of(const uw2_save *s, unsigned slot, unsigned ship,
                      unsigned hero)
{
    const uint8_t *b = slot_base(s, slot);
    const uint8_t *fl = fleet_rec(s, slot, hero);
    const uint8_t *prov;
    const uint8_t *sl;

    if (b == NULL || fl == NULL || ship >= UW2_SAVE_FLEET_SHIPS_N) {
        return UW2_SC_ASK_BAD;
    }
    sl = fl + UW2_SAVE_FLEET_SHIPS + (size_t)ship * UW2_SAVE_SHIP_SLOT;
    prov = b + UW2_SAVE_OFS_PROVISIONS + (size_t)ship * UW2_SAVE_PROVISION_SIZE;
    if (!ship_on(sl)) {
        return UW2_SC_ASK_BAD;
    }
    /* already scrapped: in the game such a ship simply never enters the selection table
     * (`0x1F3ED`: `test byte [bx+0x1B], 0x80; jne`), so here too — BAD */
    if ((prov[UW2_SC_PROV_CAPTAIN] & 0x80u) != 0u) {
        return UW2_SC_ASK_BAD;
    }
    /* `0x1F4CA`: `cmp [provisions+0x1B], [0x1439]` — flagship is not scrapped */
    if (prov[UW2_SC_PROV_CAPTAIN] == (uint8_t)hero) {
        return UW2_SC_ASK_FLAGSHIP;
    }
    return UW2_SC_ASK_OK;
}

int uw2_sc_scrap(uw2_save *s, unsigned slot, unsigned ship, unsigned hero)
{
    uint8_t *b = slot_base_mut(s, slot);
    const uint8_t *fl = fleet_rec(s, slot, hero);
    uint8_t *prov;
    uint8_t *sl;
    uint8_t *inst;
    unsigned captain;

    if (b == NULL || fl == NULL || ship >= UW2_SAVE_FLEET_SHIPS_N) {
        return 0;
    }
    sl = (uint8_t *)fl + UW2_SAVE_FLEET_SHIPS + (size_t)ship * UW2_SAVE_SHIP_SLOT;
    prov = b + UW2_SAVE_OFS_PROVISIONS + (size_t)ship * UW2_SAVE_PROVISION_SIZE;
    if (!ship_on(sl) || uw2_sc_ask_of(s, slot, ship, hero) != UW2_SC_ASK_OK) {
        return 0;
    }
    /* --- 0x5B3F: instance record (`0x59CE` = 0x5624 + 0x18 * `[slot+7]`) */
    if (UW2_SAVE_OFS_SHIPINST +
            (size_t)sl[UW2_SAVE_SHIP_INSTANCE] * UW2_SAVE_SHIPINST_SIZE +
            UW2_SAVE_SHIPINST_SIZE >
        UW2_SAVE_SLOT_SIZE) {
        return 0;
    }
    inst = b + UW2_SAVE_OFS_SHIPINST +
           (size_t)sl[UW2_SAVE_SHIP_INSTANCE] * UW2_SAVE_SHIPINST_SIZE;
    /* `0x59DE` (model record `0x5C3C + 0xC*type`) is called, but the result is not
     * used — not needed in the port. */
    inst[UW2_SC_INST_TYPE] = UW2_SC_EMPTY;
    inst[UW2_SC_INST_ZERO + 1u] = 0u;
    inst[UW2_SC_INST_ZERO] = 0u;
    inst[UW2_SC_INST_W16] = 0u;
    inst[UW2_SC_INST_W16 + 1u] = 0u;
    inst[UW2_SC_INST_W14] = 0u;
    inst[UW2_SC_INST_W14 + 1u] = 0u;
    /* --- slot: word 0 = 0, bytes 2..6 = 0xFF, `+8 = 0` ------------------- */
    sl[0] = 0u;
    sl[1] = 0u;
    sl[2] = (uint8_t)UW2_SC_EMPTY;
    sl[3] = (uint8_t)UW2_SC_EMPTY;
    sl[4] = (uint8_t)UW2_SC_EMPTY;
    sl[5] = (uint8_t)UW2_SC_EMPTY;
    sl[6] = (uint8_t)UW2_SC_EMPTY;
    sl[UW2_SAVE_SHIP_STATUS] = 0u;
    /* --- provisions --------------------------------------------------------- */
    prov[0] = 0u;
    prov[1] = 0u;
    prov[2] = 0u;
    prov[3] = 0u;
    prov[4] = 0u;
    prov[5] = 0u;
    prov[6] = 0u;
    prov[7] = 0u;
    for (unsigned k = 0; k < UW2_SAVE_PROV_GOODS_N; k++) {
        prov[UW2_SAVE_PROV_GOODS + k] = (uint8_t)UW2_SC_EMPTY;
        prov[0x0C + 2u * k] = 0u;
        prov[0x0C + 2u * k + 1u] = 0u;
    }
    prov[0x0A] = 0u;
    prov[0x0B] = 0u;
    /* `0x5BD1`: to the captain (`provisions+0x1B`), if this is not the protagonist —
     * duty 6 (`0x5952` = `0x143A + 0x2A*n`, byte `+0x26`) */
    captain = prov[UW2_SC_PROV_CAPTAIN];
    if (captain != hero && captain < UW2_SAVE_SAILORS) {
        b[UW2_SAVE_OFS_SAILORS + captain * UW2_SAVE_SAILOR_SIZE +
          UW2_SAVE_SAILOR_DUTY] = (uint8_t)UW2_SC_DUTY_OFF;
    }
    prov[UW2_SC_PROV_CAPTAIN] = (uint8_t)UW2_SC_EMPTY;
    prov[UW2_SC_PROV_TRAIL0] = 0u;
    prov[UW2_SC_PROV_TRAIL0 + 1u] = 0u;
    prov[8] = (uint8_t)UW2_SC_PROV_LOOK;
    /* --- 0x1F484: slot is "occupied" again, the row stays in the list ----------- */
    sl[UW2_SAVE_SHIP_STATUS] = (uint8_t)UW2_SC_SLOT_ON;
    return 1;
}

unsigned uw2_sc_cleanup(uw2_save *s, unsigned slot, unsigned hero)
{
    uint8_t *b = slot_base_mut(s, slot);
    const uint8_t *fl = fleet_rec(s, slot, hero);
    unsigned freed = 0;

    if (b == NULL || fl == NULL) {
        return 0;
    }
    for (unsigned i = 0; i < UW2_SAVE_FLEET_SHIPS_N; i++) {
        uint8_t *sl = (uint8_t *)fl + UW2_SAVE_FLEET_SHIPS +
                      (size_t)i * UW2_SAVE_SHIP_SLOT;
        const uint8_t *prov = b + UW2_SAVE_OFS_PROVISIONS +
                              (size_t)i * UW2_SAVE_PROVISION_SIZE;

        if (ship_on(sl) && prov[UW2_SC_PROV_CAPTAIN] == UW2_SC_EMPTY) {
            sl[UW2_SAVE_SHIP_STATUS] = 0u;
            freed++;
        }
    }
    return freed;
}

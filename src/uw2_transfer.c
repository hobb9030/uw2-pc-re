/* uw2_transfer.c - data for four Fleet/Crew tab forms (without SDL).
 *
 * See the header `uw2_transfer.h`; analysis in `notes/findings/port-screen.md` §22.
 */
#include "uw2_transfer.h"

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

static unsigned u_min(unsigned a, unsigned b)
{
    return (a < b) ? a : b;
}

/* Pointers to slot records (all bounds checks are here so the function bodies
 * stay short). Slot `slot` is already validated by the caller. */
static const uint8_t *xf_slotb(const uw2_save *s, unsigned slot)
{
    return s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
}

static uint8_t *xf_slotb_mut(uw2_save *s, unsigned slot)
{
    return s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
}

/* Hero's fleet (`0xFC4:0x12ACA`-like path: `protagonist[0x24]`). */
static int xf_fleet_b(const uw2_save *s, unsigned slot, unsigned hero,
                      const uint8_t **fl_out)
{
    const uint8_t *b;
    unsigned fleet;

    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS ||
        hero >= UW2_SAVE_SAILORS) {
        return 0;
    }
    b = xf_slotb(s, slot);
    fleet = b[UW2_SAVE_OFS_SAILORS + (size_t)hero * UW2_SAVE_SAILOR_SIZE +
              UW2_SAVE_SAILOR_FLEET];
    if (fleet >= UW2_SAVE_FLEETS) {
        return 0;
    }
    *fl_out = b + UW2_SAVE_OFS_FLEETS + (size_t)fleet * UW2_SAVE_FLEET_SIZE;
    return 1;
}

/* Same, but the hero is taken from the slot header (`uw2_save_protagonist`) — for
 * functions that do not take the hero as an argument (`0x5B05`, `0x1E8F5`). */
static int xf_fleet_hero(const uw2_save *s, unsigned slot,
                         const uint8_t **fl_out)
{
    unsigned hero = 0;

    if (!uw2_save_protagonist(s, slot, &hero)) {
        return 0;
    }
    return xf_fleet_b(s, slot, hero, fl_out);
}

/* Offset of the fleet from the start of the slot record — to edit the slot in place. */
static int xf_fleet_ofs(const uw2_save *s, unsigned slot, size_t *ofs)
{
    const uint8_t *fl = NULL;

    if (ofs == NULL || !xf_fleet_hero(s, slot, &fl)) {
        return 0;
    }
    *ofs = (size_t)(fl - xf_slotb(s, slot));
    return 1;
}

/* `0x59AC(al)` — ship slot record (9 B). */
static const uint8_t *xf_ship(const uint8_t *fl, unsigned ship)
{
    return fl + UW2_SAVE_FLEET_SHIPS + (size_t)ship * UW2_SAVE_SHIP_SLOT;
}

/* `0x598C(al)` — provisions record (0x1E). */
static const uint8_t *xf_prov(const uint8_t *b, unsigned ship)
{
    return b + UW2_SAVE_OFS_PROVISIONS + (size_t)ship * UW2_SAVE_PROVISION_SIZE;
}

static uint8_t *xf_prov_mut(uint8_t *b, unsigned ship)
{
    return b + UW2_SAVE_OFS_PROVISIONS + (size_t)ship * UW2_SAVE_PROVISION_SIZE;
}

/* `0x5952(al)` — crewman record (0x2A). */
static const uint8_t *xf_sailor(const uint8_t *b, unsigned sailor)
{
    return b + UW2_SAVE_OFS_SAILORS + (size_t)sailor * UW2_SAVE_SAILOR_SIZE;
}

static uint8_t *xf_sailor_mut(uint8_t *b, unsigned sailor)
{
    return b + UW2_SAVE_OFS_SAILORS + (size_t)sailor * UW2_SAVE_SAILOR_SIZE;
}

/* `0x59CE(al)` — ship instance record (0x18). */
static const uint8_t *xf_inst(const uint8_t *b, unsigned inst)
{
    if (inst >= 0xFFu) {
        return NULL;
    }
    if ((size_t)(UW2_SAVE_OFS_SHIPINST + (size_t)inst * UW2_SAVE_SHIPINST_SIZE +
                 UW2_SAVE_SHIPINST_SIZE) > UW2_SAVE_SLOT_SIZE) {
        return NULL;
    }
    return b + UW2_SAVE_OFS_SHIPINST + (size_t)inst * UW2_SAVE_SHIPINST_SIZE;
}

/* Whether the ship slot is occupied (`[8] & 0x30 == 0x10`). */
static int xf_slot_on(const uint8_t *sl)
{
    return (sl[UW2_SAVE_SHIP_STATUS] & UW2_SAVE_SHIP_ON_MASK) == UW2_SAVE_SHIP_ON;
}

/* `0x5A8A` — cargo: water/10 + food/10 + timber + cannonballs + goods. */
static unsigned xf_cargo(const uint8_t *prov)
{
    unsigned cargo = rd16(prov + UW2_TC_PROV_WATER) / 10u +
                     rd16(prov + UW2_TC_PROV_FOOD) / 10u +
                     rd16(prov + UW2_TC_PROV_LUMBER) + rd16(prov + UW2_TC_PROV_SHOT);
    unsigned k;

    for (k = 0; k < 5u; k++) {
        if (prov[UW2_TC_PROV_GOODI + k] != UW2_TC_EMPTY) {
            cargo += rd16(prov + UW2_TC_PROV_GOODQ + 2u * k);
        }
    }
    return cargo;
}

/* --- crewmen by roster --------------------------------------------------- */
unsigned uw2_xf_mates(const uw2_save *s, unsigned slot, unsigned hero,
                      int with_hero, uint8_t out[UW2_XF_MATES_MAX])
{
    const uint8_t *b;
    unsigned n = 0;
    unsigned i;

    if (out == NULL) {
        return 0;
    }
    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS) {
        return 0;
    }
    b = xf_slotb(s, slot);
    if (with_hero) {
        /* `0x12BD2`: `[0x73A] = [0x1439]`, di = 1 */
        if (hero >= 0xFFu) {
            return 0;
        }
        out[n++] = (uint8_t)hero;
    }
    for (i = 0; i < UW2_XF_ROSTER_N && n < UW2_XF_MATES_MAX; i++) {
        const uint8_t v = b[UW2_XF_OFS_ROSTER + i];

        if (v != UW2_XF_ROSTER_EMPTY) {
            out[n++] = v;
        }
    }
    return n;
}

/* --- Transfer Cargo ------------------------------------------------------- */
void uw2_tc_area_clear(uw2_tc_list *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof *out);
    out->rows = 0;
    for (unsigned i = 0; i < UW2_TC_ROWS; i++) {
        out->item[i].id = UW2_TC_EMPTY;
        out->item[i].amount = 0;
    }
}

int uw2_tc_ship_read(const uw2_save *s, unsigned slot, unsigned ship,
                     uw2_tc_list *out)
{
    const uint8_t *b;
    const uint8_t *prov;
    unsigned n = 0;

    if (out == NULL) {
        return 0;
    }
    uw2_tc_area_clear(out);
    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS ||
        ship >= UW2_SAVE_FLEET_SHIPS_N) {
        return 0;
    }
    b = xf_slotb(s, slot);
    prov = xf_prov(b, ship);
    /* `0x1F6B9`: water and food are DIVIDED by 10, timber and cannonballs — as is */
    out->item[n].id = UW2_TC_ID_WATER;
    out->item[n].amount = rd16(prov + UW2_TC_PROV_WATER) / 10u;
    n++;
    out->item[n].id = UW2_TC_ID_FOOD;
    out->item[n].amount = rd16(prov + UW2_TC_PROV_FOOD) / 10u;
    n++;
    out->item[n].id = UW2_TC_ID_LUMBER;
    out->item[n].amount = rd16(prov + UW2_TC_PROV_LUMBER);
    n++;
    out->item[n].id = UW2_TC_ID_SHOT;
    out->item[n].amount = rd16(prov + UW2_TC_PROV_SHOT);
    n++;
    for (unsigned k = 0; k < 5u && n < UW2_TC_ROWS; k++) {
        const uint8_t id = prov[UW2_TC_PROV_GOODI + k];

        if (id == UW2_TC_EMPTY) {
            continue;
        }
        out->item[n].id = id;
        out->item[n].amount = rd16(prov + UW2_TC_PROV_GOODQ + 2u * k);
        n++;
    }
    out->rows = n;
    return 1;
}

unsigned uw2_tc_total(const uw2_tc_list *l)
{
    unsigned sum = 0;

    if (l == NULL) {
        return 0;
    }
    for (unsigned i = 0; i < UW2_TC_ROWS; i++) {
        if (l->item[i].id != UW2_TC_EMPTY) {
            sum += l->item[i].amount;
        }
    }
    return sum;
}

unsigned uw2_tc_leave_msg(const uw2_tc_list *area)
{
    /* `0x1FD48`: `cmp si,1; sbb ax,ax; and ax,0xFB7E; add ax,0x55D`
     * → 0x55D (1373) if something remains, 0xDB (219) if the area is empty */
    return (uw2_tc_total(area) >= 1u) ? UW2_TC_E_LEFT_ITEMS : UW2_TC_E_OK;
}

int uw2_tc_write_back(uw2_save *s, unsigned slot, unsigned ship,
                      const uw2_tc_list *in)
{
    uint8_t *b;
    uint8_t *prov;
    unsigned g = 0;

    if (s == NULL || s->data == NULL || in == NULL ||
        slot >= UW2_SAVE_SLOTS || ship >= UW2_SAVE_FLEET_SHIPS_N) {
        return 0;
    }
    b = xf_slotb_mut(s, slot);
    prov = xf_prov_mut(b, ship);
    /* `0x1F8F4`: first everything is zeroed… */
    for (unsigned i = 0; i < 5u; i++) {
        prov[UW2_TC_PROV_GOODI + i] = UW2_TC_EMPTY;
        wr16(prov + UW2_TC_PROV_GOODQ + 2u * i, 0);
    }
    wr16(prov + UW2_TC_PROV_WATER, 0);
    wr16(prov + UW2_TC_PROV_FOOD, 0);
    wr16(prov + UW2_TC_PROV_LUMBER, 0);
    wr16(prov + UW2_TC_PROV_SHOT, 0);
    /* …and filled row by row */
    for (unsigned i = 0; i < UW2_TC_ROWS; i++) {
        const uw2_tc_item it = in->item[i];

        if (it.id == UW2_TC_EMPTY) {
            continue;
        }
        switch (it.id) {
        case UW2_TC_ID_WATER:
            wr16(prov + UW2_TC_PROV_WATER, 10u * it.amount);
            break;
        case UW2_TC_ID_FOOD:
            wr16(prov + UW2_TC_PROV_FOOD, 10u * it.amount);
            break;
        case UW2_TC_ID_LUMBER:
            wr16(prov + UW2_TC_PROV_LUMBER, it.amount);
            break;
        case UW2_TC_ID_SHOT:
            wr16(prov + UW2_TC_PROV_SHOT, it.amount);
            break;
        default:
            if (it.id < UW2_TC_GOODS_MAX && g < 5u) {
                prov[UW2_TC_PROV_GOODI + g] = it.id;
                wr16(prov + UW2_TC_PROV_GOODQ + 2u * g, it.amount);
                g++;
            }
            break;
        }
    }
    /* `[provisions+0x0A] = 0x5B05(slot)` — load cache for speed */
    wr16(prov + UW2_TC_PROV_LOAD, uw2_tc_load_5b05(s, slot, ship, NULL, 0));
    return 1;
}

unsigned uw2_tc_load_5b05(const uw2_save *s, unsigned slot, unsigned ship,
                          const uint8_t *image, size_t image_size)
{
    const uint8_t *b;
    const uint8_t *fl = NULL;
    const uint8_t *prov;
    const uint8_t *sl;
    unsigned guns;
    unsigned factor;

    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS ||
        ship >= UW2_SAVE_FLEET_SHIPS_N) {
        return 0;
    }
    b = xf_slotb(s, slot);
    prov = xf_prov(b, ship);
    if (!xf_fleet_hero(s, slot, &fl)) {
        /* without a fleet, the ship slot cannot be found — count only cargo (`0x5A8A`) */
        return xf_cargo(prov);
    }
    sl = xf_ship(fl, ship);
    guns = sl[UW2_TC_SLOT_GUNS];
    if (image != NULL &&
        UW2_DS_OFFSET + UW2_TC_DS_GUNFACT + 16u <= image_size) {
        factor = rd16(image + UW2_DS_OFFSET + UW2_TC_DS_GUNFACT +
                      2u * (sl[UW2_TC_SLOT_STATUS] & 7u));
    } else {
        /* fallback image table `DS:0x9DE`: 0, 20, 13, 10, 15, 11, 4, 15 */
        static const uint16_t fallback[8] = { 0, 20, 13, 10, 15, 11, 4, 15 };

        factor = fallback[sl[UW2_TC_SLOT_STATUS] & 7u];
    }
    return xf_cargo(prov) + guns + (guns * factor) / 10u + rd16(sl);
}

/* --- Change Captain ------------------------------------------------------ */
int uw2_cc_can_leave(const uw2_save *s, unsigned slot, unsigned hero)
{
    const uint8_t *b;
    const uint8_t *fl = NULL;

    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS ||
        !xf_fleet_b(s, slot, hero, &fl)) {
        return 0;
    }
    b = xf_slotb(s, slot);
    for (unsigned i = 0; i < UW2_SAVE_FLEET_SHIPS_N; i++) {
        if (!xf_slot_on(xf_ship(fl, i))) {
            continue;
        }
        if (xf_prov(b, i)[UW2_TC_PROV_CAPTAIN] == (uint8_t)hero) {
            return 1;
        }
    }
    return 0;
}

int uw2_cc_set_captain(uw2_save *s, unsigned slot, unsigned ship,
                       unsigned sailor)
{
    uint8_t *b;
    uint8_t *fl;
    uint8_t *prov;
    size_t fl_ofs = 0;
    unsigned old_cap;
    int swap_ship = -1;

    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS ||
        ship >= UW2_SAVE_FLEET_SHIPS_N || sailor >= 0xFFu) {
        return 0;
    }
    if (!xf_fleet_ofs(s, slot, &fl_ofs)) {
        return 0;
    }
    b = xf_slotb_mut(s, slot);
    fl = b + fl_ofs;
    prov = xf_prov_mut(b, ship);
    old_cap = prov[UW2_TC_PROV_CAPTAIN];
    if (sailor == old_cap) {
        return 1;
    }
    /* new crewman — commodore (1) or captain (2)? Then find the ship
     * he already commands and put the PREVIOUS captain there */
    {
        const uint8_t duty = xf_sailor(b, sailor)[UW2_SAVE_SAILOR_DUTY];

        if (duty == UW2_XF_DUTY_COMMODORE || duty == UW2_XF_DUTY_CAPTAIN) {
            for (unsigned i = 0; i < UW2_SAVE_FLEET_SHIPS_N; i++) {
                if (!xf_slot_on(xf_ship(fl, i))) {
                    continue;
                }
                if (xf_prov(b, i)[UW2_TC_PROV_CAPTAIN] == (uint8_t)sailor) {
                    swap_ship = (int)i;
                    break;
                }
            }
        }
    }
    if (swap_ship >= 0) {
        xf_prov_mut(b, (unsigned)swap_ship)[UW2_TC_PROV_CAPTAIN] =
            (uint8_t)old_cap;
    } else {
        if (old_cap < 0xFFu) {
            uint8_t *o = xf_sailor_mut(b, old_cap);

            if (o[UW2_SAVE_SAILOR_DUTY] != UW2_XF_DUTY_COMMODORE) {
                o[UW2_SAVE_SAILOR_DUTY] = UW2_XF_DUTY_NONE;
            }
        }
        {
            uint8_t *n = xf_sailor_mut(b, sailor);

            if (n[UW2_SAVE_SAILOR_DUTY] != UW2_XF_DUTY_COMMODORE) {
                n[UW2_SAVE_SAILOR_DUTY] = UW2_XF_DUTY_CAPTAIN;
            }
        }
    }
    prov[UW2_TC_PROV_CAPTAIN] = (uint8_t)sailor;
    return 1;
}

/* --- Change Job Duty ----------------------------------------------------- */
int uw2_jd_holders(const uw2_save *s, unsigned slot, uint8_t out[UW2_JD_ROWS])
{
    const uint8_t *b;

    if (out == NULL) {
        return 0;
    }
    for (unsigned i = 0; i < UW2_JD_ROWS; i++) {
        out[i] = UW2_TC_EMPTY;
    }
    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS) {
        return 0;
    }
    b = xf_slotb(s, slot);
    /* `0x1E773`: walk 30 roster records (`DS:0x2BAD`), duties 3/4/5 */
    for (unsigned i = 0; i < UW2_XF_ROSTER_N; i++) {
        const uint8_t who = b[UW2_XF_OFS_ROSTER + i];
        unsigned duty;

        if (who == UW2_XF_ROSTER_EMPTY || who >= UW2_SAVE_SAILORS) {
            continue;
        }
        duty = xf_sailor(b, who)[UW2_SAVE_SAILOR_DUTY];
        if (duty >= UW2_JD_DUTY_BASE && duty < UW2_JD_DUTY_BASE + UW2_JD_ROWS) {
            out[duty - UW2_JD_DUTY_BASE] = who;
        }
    }
    return 1;
}

unsigned uw2_jd_assign(uw2_save *s, unsigned slot, unsigned sailor,
                       unsigned duty_idx, uint8_t holders[UW2_JD_ROWS])
{
    uint8_t *b;
    unsigned old;

    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS ||
        holders == NULL || duty_idx >= UW2_JD_ROWS || sailor >= UW2_SAVE_SAILORS) {
        return 0;
    }
    b = xf_slotb_mut(s, slot);
    old = holders[duty_idx];
    /* `0x1EC56`: duty 1..6 → ax = duty − 2; 0 → "captain" (227) */
    {
        const unsigned duty = xf_sailor(b, sailor)[UW2_SAVE_SAILOR_DUTY];

        if (duty == UW2_XF_DUTY_COMMODORE || duty == UW2_XF_DUTY_CAPTAIN) {
            return UW2_JD_E_CAPTAIN;
        }
        if (duty >= UW2_JD_DUTY_BASE && duty < UW2_JD_DUTY_BASE + UW2_JD_ROWS) {
            holders[duty - UW2_JD_DUTY_BASE] = UW2_TC_EMPTY;
        }
    }
    if (old < UW2_SAVE_SAILORS) {
        uint8_t *o = xf_sailor_mut(b, old);

        o[UW2_SAVE_SAILOR_DUTY] = UW2_XF_DUTY_NONE;
    }
    xf_sailor_mut(b, sailor)[UW2_SAVE_SAILOR_DUTY] =
        (uint8_t)(UW2_JD_DUTY_BASE + duty_idx);
    holders[duty_idx] = (uint8_t)sailor;
    return UW2_JD_E_APPOINTED;
}

unsigned uw2_jd_hitboxes(int out[][4])
{
    unsigned n = 0;

    if (out == NULL) {
        return 0;
    }
    /* `0x1EAC8`..`0x1EBF7`: three strings and the whole window (`DS:0xC20C`) */
    for (unsigned r = 0; r < UW2_JD_ROWS; r++) {
        out[n][0] = (int)UW2_JD_HIT_X1;
        out[n][1] = (int)((UW2_JD_LABEL_COL + UW2_JD_HIT_W_ADD) * 8u);
        out[n][2] = (int)UW2_JD_ROW_Y0 + (int)UW2_JD_ROW_DY * (int)r;
        out[n][3] = out[n][2] + UW2_JD_HIT_H;
        n++;
    }
    out[n][0] = (int)UW2_JD_HIT_WIN_X1;
    out[n][1] = (int)UW2_JD_HIT_WIN_X2;
    out[n][2] = (int)UW2_JD_HIT_WIN_Y1;
    out[n][3] = (int)UW2_JD_HIT_WIN_Y2;
    n++;
    return n;
}

/* --- Transfer Crew ------------------------------------------------------- */
void uw2_tw_pool_clear(uw2_tw_pool *p)
{
    if (p == NULL) {
        return;
    }
    p->count = 0;
    p->health = 0;
}

unsigned uw2_tw_max(const uw2_save *s, unsigned slot, unsigned ship,
                    const uw2_tw_pool *p)
{
    const uint8_t *b;
    const uint8_t *fl = NULL;
    const uint8_t *sl;
    const uint8_t *inst;
    unsigned crew;
    unsigned bunks;

    if (s == NULL || s->data == NULL || p == NULL || slot >= UW2_SAVE_SLOTS ||
        ship >= UW2_SAVE_FLEET_SHIPS_N) {
        return 0;
    }
    b = xf_slotb(s, slot);
    if (!xf_fleet_hero(s, slot, &fl)) {
        return 0;
    }
    sl = xf_ship(fl, ship);
    inst = xf_inst(b, sl[UW2_SAVE_SHIP_INSTANCE]);
    if (inst == NULL) {
        return 0;
    }
    crew = rd16(sl);
    bunks = rd16(inst + UW2_TC_INST_BUNKS);
    /* `0x1EE15`..`0x1EE1D`: `0x4B54(crew + pool, berths)` */
    return u_min(crew + p->count, bunks);
}

int uw2_tw_assign(uw2_save *s, unsigned slot, unsigned ship, unsigned count,
                  uw2_tw_pool *p)
{
    uint8_t *b;
    uint8_t *sl;
    uint8_t *prov;
    size_t fl_ofs = 0;
    unsigned crew;
    unsigned health;
    unsigned pool_before;
    unsigned pool_health;

    if (s == NULL || s->data == NULL || p == NULL || slot >= UW2_SAVE_SLOTS ||
        ship >= UW2_SAVE_FLEET_SHIPS_N) {
        return 0;
    }
    if (!xf_fleet_ofs(s, slot, &fl_ofs)) {
        return 0;
    }
    b = xf_slotb_mut(s, slot);
    sl = b + fl_ofs + UW2_SAVE_FLEET_SHIPS +
         (size_t)ship * UW2_SAVE_SHIP_SLOT;
    prov = xf_prov_mut(b, ship);
    crew = rd16(sl);
    health = prov[UW2_TC_PROV_HEALTH];
    pool_before = p->count;
    pool_health = p->health;
    if (count > crew + pool_before) {
        return 0;
    }
    /* `0x1EE92`..`0x1EEA7`: new crew, new pool, ship health — 0 */
    wr16(sl, count);
    p->count = pool_before + crew - count;
    prov[UW2_TC_PROV_HEALTH] = 0;
    if (count != 0u) {
        if (crew >= count) {
            /* `0x1EEDC`: ship health stays as before */
            prov[UW2_TC_PROV_HEALTH] = (uint8_t)health;
        } else {
            /* `0x1EEB3`: (crew*health + (count−crew)*pool_health) / count */
            const unsigned nh =
                (crew * health + (count - crew) * pool_health) / count;

            prov[UW2_TC_PROV_HEALTH] = (uint8_t)nh;
        }
    }
    /* `0x1EEE5`: pool health — average over those left in it */
    p->health = 0;
    if (p->count != 0u) {
        if (crew >= count) {
            /* `0x1EEF5`: the pool keeps its previous pool health */
            p->health = pool_health;
        } else {
            /* `0x1EEFA`: (pool*pool_health + (crew−count)*ship_health)
             * is divided by the NEW pool count; the difference is taken as 16-bit
             * (`sub ax,di`), as in the code — the result is the same, but we port
             * it literally */
            const unsigned diff = (crew - count) & 0xFFFFu;
            const unsigned long long num =
                (unsigned long long)pool_before * pool_health +
                (unsigned long long)diff * health;
            const unsigned ph = (unsigned)((num / p->count) & 0xFFu);

            p->health = ph;
        }
    }
    return 1;
}

unsigned uw2_tw_leave_msg(const uw2_tw_pool *p)
{
    if (p == NULL || p->count == 0u) {
        return 0;
    }
    return UW2_TW_E_DISMISS;
}

/* --- Rations ------------------------------------------------------------- */
int uw2_rt_shares(const uw2_save *s, unsigned slot, uint8_t out[2])
{
    const uint8_t *b;

    if (out == NULL) {
        return 0;
    }
    out[0] = UW2_RT_MAX;
    out[1] = UW2_RT_MAX;
    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS) {
        return 0;
    }
    b = xf_slotb(s, slot);
    /* `0x209EF`: `mov al,[0x2BAB]` / `mov al,[0x2BAC]` */
    out[0] = b[UW2_RT_OFS_WATER];
    out[1] = b[UW2_RT_OFS_FOOD];
    return 1;
}

void uw2_rt_adjust(uint8_t shares[2], int cell)
{
    if (shares == NULL) {
        return;
    }
    /* `0x20A77`..`0x20AA5`: four branches, bounds 0 and 0x64 */
    switch (cell) {
    case 0:
        if (shares[0] != 0u) {
            shares[0]--;
        }
        break;
    case 1:
        if (shares[0] < UW2_RT_MAX) {
            shares[0]++;
        }
        break;
    case 2:
        if (shares[1] != 0u) {
            shares[1]--;
        }
        break;
    case 3:
        if (shares[1] < UW2_RT_MAX) {
            shares[1]++;
        }
        break;
    default:
        break;
    }
}

unsigned uw2_rt_hitboxes(int out[][4])
{
    unsigned n = 0;

    if (out == NULL) {
        return 0;
    }
    for (unsigned r = 0; r < UW2_RT_ROWS; r++) {
        for (unsigned a = 0; a < 2u; a++) {
            const int col = (int)UW2_RT_TEXT_COL +
                            (int)(a * 11u + UW2_RT_ARROW_L_DX);

            out[n][0] = col * 8;
            out[n][1] = col * 8 + UW2_RT_CELL_W;
            out[n][2] = (int)UW2_RT_CELL_Y0 + 32 * (int)r;
            out[n][3] = out[n][2] + UW2_RT_CELL_W;
            n++;
        }
    }
    out[n][0] = UW2_RT_HIT_X1;
    out[n][1] = UW2_RT_HIT_X2;
    out[n][2] = UW2_RT_HIT_Y1;
    out[n][3] = UW2_RT_HIT_Y2;
    n++;
    return n;
}

/* --- Rearrange ----------------------------------------------------------- */
int uw2_rg_read(const uw2_save *s, unsigned slot, unsigned hero,
                uw2_rg_state *out)
{
    const uint8_t *b;
    const uint8_t *fl = NULL;
    unsigned n = 0;

    if (out == NULL) {
        return 0;
    }
    memset(out, 0, sizeof *out);
    out->question_msg = UW2_RG_E_ONE_SHIP;
    out->confirm_msg = UW2_RG_E_OK;
    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS ||
        !xf_fleet_b(s, slot, hero, &fl)) {
        return 0;
    }
    b = xf_slotb(s, slot);
    (void)b;
    /* `0x206FD`: `0xFC4:0x12ACA` — occupied slots into `[0x73A]` */
    for (unsigned i = 0; i < UW2_SAVE_FLEET_SHIPS_N && n < UW2_RG_SHIPS; i++) {
        if (xf_slot_on(xf_ship(fl, i))) {
            out->slot[n++] = i;
        }
    }
    out->rows = n;
    if (n == 0u) {
        out->mode = UW2_RG_MODE_EMPTY;
    } else if (n == 1u) {
        out->mode = UW2_RG_MODE_ONE;
        out->question_msg = UW2_RG_E_ONE_SHIP;
    } else {
        uint8_t neworder[UW2_RG_SHIPS];

        out->mode = UW2_RG_MODE_ORDER;
        out->question_msg = UW2_RG_E_QUESTION;
        /* at the start nothing is assigned (`0x2070B`: 10 bytes of 0xFF) */
        memset(neworder, 0xFF, sizeof neworder);
        out->confirm_msg = uw2_rg_confirm_msg(neworder);
    }
    return 1;
}

unsigned uw2_rg_confirm_msg(const uint8_t neworder[UW2_RG_SHIPS])
{
    if (neworder == NULL) {
        return UW2_RG_E_CANCEL;
    }
    /* `0x207F3`: at least one record not 0xFF → 0xDB (219), else 0x586 (1414) */
    for (unsigned i = 0; i < UW2_RG_SHIPS; i++) {
        if (neworder[i] != 0xFFu) {
            return UW2_RG_E_OK;
        }
    }
    return UW2_RG_E_CANCEL;
}

/* --- Cargo Info ---------------------------------------------------------- */
int uw2_ci_read(const uw2_save *s, unsigned slot, unsigned ship,
                uw2_ci_card *out)
{
    const uint8_t *b;
    const uint8_t *fl = NULL;
    const uint8_t *sl;
    const uint8_t *prov;
    const uint8_t *inst;

    if (out == NULL) {
        return 0;
    }
    memset(out, 0, sizeof *out);
    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS ||
        ship >= UW2_SAVE_FLEET_SHIPS_N) {
        return 0;
    }
    b = xf_slotb(s, slot);
    if (!xf_fleet_hero(s, slot, &fl)) {
        return 0;
    }
    sl = xf_ship(fl, ship);
    prov = xf_prov(b, ship);
    inst = xf_inst(b, sl[UW2_SAVE_SHIP_INSTANCE]);
    out->valid = 1;
    if (inst != NULL) {
        size_t i = 0;

        for (; i + 1u < sizeof out->name && i < 9u && inst[i] != 0u; i++) {
            out->name[i] = (char)inst[i];
        }
        out->name[i] = '\0';
    }
    /* `0x1CAB4`: first check "is there at least one good" */
    for (unsigned k = 0; k < UW2_CI_GOODS; k++) {
        if (prov[UW2_TC_PROV_GOODI + k] == UW2_TC_EMPTY) {
            continue;
        }
        out->has_goods = 1;
        out->good[out->rows] = prov[UW2_TC_PROV_GOODI + k];
        out->qty[out->rows] = rd16(prov + UW2_TC_PROV_GOODQ + 2u * k);
        out->rows++;
    }
    return 1;
}

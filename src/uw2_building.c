/* uw2_building.c - building data, greeting and menu masks (no SDL).
 *
 * All numbers are from the code; commands — `notes/findings/port-screen.md` §41.
 */
#include "uw2_building.h"

#include <string.h>

/* MENU.DAT records of the main menu (from the handlers: Market 0x25A2B `mov ax,6`,
 * Pub 0x27EAB `mov ax,0xF`, Shipyard 0x2D3F4 `mov ax,0x16`, Harbor 0x29167
 * `mov ax,9`, Lodge 0x29571 `mov ax,4`, Palace 0x2B4BA `mov ax,0x10`,
 * Guild 0x2DD02 `mov ax,1`, Bank 0x29B84 `sub ax,ax` (0), Item Shop 0x2A6CC
 * `mov ax,5`, Church 0x2D643 `mov ax,7`, Fortune 0x2DF3A `mov ax,0x11`),
 * NPC house: Collector — `0x2E3F8` `mov ax,0x18` (24), Cartographer — `0x2E982`
 * `mov ax,0x19` (25). */
unsigned uw2_bld_menu_record(unsigned building)
{
    switch (building) {
    case 0u: return 6u;    /* Buy Goods; Sell Goods; Invest; Market Rate */
    case 1u: return 15u;   /* Recruit Crew; Dismiss Crew; Treat; Meet; Waitress; Gamble */
    case 2u: return 22u;   /* New Ship; Used Ship; Repair; Sell; Remodel; Invest */
    case 3u: return 9u;    /* Sail; Supply; Moor */
    case 4u: return 4u;    /* Check In; Gossip; Port Info */
    case 5u: return 16u;   /* Meet Ruler; Defect; Gold; Ship; Secret Call */
    case 6u: return 1u;    /* Job Assignment; Country Info */
    case 7u: return 24u;   /* Collector (by type in `0x2ECC7` → table 0xB9B2) */
    case 8u: return 0u;    /* Deposit; Withdraw; Borrow; Repay */
    case 9u: return 5u;    /* Buy; Sell */
    case 10u: return 7u;   /* Pray; Donate */
    case 11u: return 17u;  /* Life; Career; Love; Mates */
    default: return 0u;
    }
}

/* Shown items (`bl` in `0xFC4:0xB4A4`): Palace 16 — 4 (the fifth, Secret Call,
 * is not shown, `0x2B52A: b3 04`), Church 7 — 2 (`0x2D67B`), Bank 0 — 4
 * (`0x29B9C`), NPC Collector 24 — 3 (`0x2E3F8`..), Cartographer 25 — 4. */
unsigned uw2_bld_menu_items(unsigned building)
{
    switch (building) {
    case 0u: return 4u;
    case 1u: return 6u;
    case 2u: return 6u;
    case 3u: return 3u;
    case 4u: return 3u;
    case 5u: return 4u;
    case 6u: return 2u;
    case 7u: return 3u;    /* Collector: 3; Cartographer — 4 (see below) */
    case 8u: return 4u;
    case 9u: return 2u;
    case 10u: return 2u;
    case 11u: return 4u;
    default: return 0u;
    }
}

unsigned uw2_bld_vendor_graph(unsigned building, const uw2_bld_state *st)
{
    /* `0x8D4E`: `bx = si + 6`; 0x58B7 — a GRAPH.DAT frame, not KAO.
     * With tile set 2 and building 10 — `bx = 0x14` (20). */
    if (st != NULL && st->mosque && building == 10u) {
        return UW2_BLD_VENDOR_MOSQUE;
    }
    return UW2_BLD_VENDOR_BASE + building;
}

/* One call `0x063E` (near-call with 16-bit address wrap
 * `0x1063E`) → `0x572` in mode 1: source — 1 bit per pixel, x/y — in
 * VGA byte columns (1 byte = 8 pixels), the blitter itself clears all
 * planes and writes to plane 0, so the result — color 0 or 1. */
static void bld_bg_block(uint8_t *canvas, int cw, int ch, const uint8_t *src,
                         unsigned bx, unsigned by, unsigned wbytes, unsigned rows)
{
    unsigned row;
    unsigned col;
    unsigned bit;

    for (row = 0u; row < rows; row++) {
        const int y = (int)(by + row);

        for (col = 0u; col < wbytes; col++) {
            const uint8_t bits = src[row * wbytes + col];

            for (bit = 0u; bit < 8u; bit++) {
                const int x = (int)((bx + col) * 8u + bit);

                if (x >= 0 && x < cw && y >= 0 && y < ch) {
                    canvas[(size_t)y * (size_t)cw + (size_t)x] =
                        (uint8_t)((bits >> (7u - bit)) & 1u);
                }
            }
        }
    }
}

int uw2_bld_background_draw(uint8_t *canvas, int canvas_w, int canvas_h,
                            const uint8_t *record, size_t size)
{
    unsigned dx;
    unsigned si;

    if (canvas == NULL || record == NULL || canvas_w <= 0 || canvas_h <= 0 ||
        size < (size_t)UW2_BLD_BG_RECORD_SIZE) {
        return 0;
    }
    /* `0x8C8F`: `dx` = 0..5 (y = 8+64·dx), `si` = 0..2 (x = 12+16·si and
     * 20+16·si in VGA byte columns). Three calls per step: A (0x3CA0,
     * 8×64), B (0x3CA0, 8×32 at y+40), C (0x3DA0, 8×32 at y). */
    for (dx = 0u; dx < 6u; dx++) {
        for (si = 0u; si < 3u; si++) {
            bld_bg_block(canvas, canvas_w, canvas_h,
                         record + UW2_BLD_BG_SRC_A,
                         12u + 16u * si, 8u + 64u * dx, 8u, 64u);
            bld_bg_block(canvas, canvas_w, canvas_h,
                         record + UW2_BLD_BG_SRC_A,
                         20u + 16u * si, 40u + 64u * dx, 8u, 32u);
            bld_bg_block(canvas, canvas_w, canvas_h,
                         record + UW2_BLD_BG_SRC_C,
                         20u + 16u * si, 8u + 64u * dx, 8u, 32u);
        }
    }
    return 1;
}

unsigned uw2_bld_mask(unsigned building, const uw2_bld_state *st)
{
    unsigned mask = 0u;

    if (st == NULL) {
        return 0u;
    }
    switch (building) {
    case 0u:   /* Market `0x25A3F`: 0xFC4:0x2E8A == 0 → Buy/Sell (0,1) */
        if (!st->have_fleet) {
            mask |= 0x03u;
        }
        break;
    case 1u:   /* Pub `0x27EBA`..: [0xE34]&1 → 0; [0xB4DE]==0 (no
                * waitress) → 0x10; 0x2E8A == 0 → 0x03 */
        if (st->pub_full) {
            mask |= 0x01u;
        }
        if (!st->pub_waitress) {
            mask |= 0x10u;
        }
        if (!st->have_fleet) {
            mask |= 0x03u;
        }
        break;
    case 2u:   /* Shipyard `0x2D403`..: no Used Ship (`+0x6E5C`, != 0xFF) → 2 */
        if (st->used_ships <= 0) {
            mask |= 0x02u;
        }
        break;
    case 3u:   /* Harbor `0x291E2`..: `0xB44C` == 0 (not a capital) → 4 (Moor);
                * 0x2E8A == 0 → 0x03 (Sail, Supply) */
        if (!st->capital) {
            mask |= 0x04u;
        }
        if (!st->have_fleet) {
            mask |= 0x03u;
        }
        break;
    case 4u:   /* Lodge `0x29595`: capital → 4 (Port Info) */
        if (st->capital) {
            mask |= 0x04u;
        }
        break;
    case 5u:   /* Palace `0x2B4C9`..: own nation → 2 (Defect), foreign → 0xC
                * (Gold, Ship); story flags 17/18 and shared section/variable
                * 6 can additionally disable Defect (`0x30ACA–0x30B1F`). */
        if ((st->port_nation & 7u) == (st->hero_nation & 7u)) {
            mask |= 0x02u;
        } else {
            mask |= 0x0Cu;
        }
        if ((st->shared_flags & 0x06u) != 0u ||
            (st->shared_section != 0u && st->shared_section != 0xFFu &&
             st->shared_var6 >= 6u)) {
            mask |= 0x02u;
        }
        break;
    case 6u:
        break;
    case 7u:   /* NPC: Collector `0x2E40B`: contract → 1, otherwise 6
                * (Discovery, Rumor); Cartographer `0x2E998`..: contract → 1,
                * otherwise 4 (Learn Skills, Report), +2 if hero +0x28 & 8,
                * +8 if there are no known discoveries (DS:0x2BE9, not modeled) */
        if (st->npc_found && st->npc_type == 1u) {
            mask = st->npc_contract ? 0x01u : 0x04u;
            if ((st->hero_flags28 & 0x08u) != 0u) {
                mask |= 0x02u;
            }
        } else if (st->npc_found) {
            mask = st->npc_contract ? 0x01u : 0x06u;
        } else {
            mask = 0u;
        }
        break;
    case 8u:
        break;
    case 9u:
        break;
    case 10u:
        break;
    case 11u:  /* Fortune `0x2DF44`..: no crew (0x12C01 == 0) → 8 (Mates);
                * hero #1 (Catalina) → 4 (Love) */
        if (!st->have_crew) {
            mask |= 0x08u;
        }
        if (st->hero == 1u) {
            mask |= 0x04u;
        }
        break;
    default:
        break;
    }
    return mask;
}

unsigned uw2_bld_greeting(unsigned building, const uw2_bld_state *st)
{
    if (st == NULL) {
        return 0u;
    }
    switch (building) {
    case 0u:   /* `0x25A15`: `cmp word [bx],0x3E8` — word +0 of fame (trade) */
        return (st->trade_fame >= 1000u) ? UW2_BLD_MSG_MARKET_1
                                         : UW2_BLD_MSG_MARKET_0;
    case 1u:   /* `0x27E43`: Carlotta (`0x27D32` != 0) → 17, otherwise 18 */
        return (st->pub_carlotta && !st->hero_female)
                   ? UW2_BLD_MSG_PUB_CARLOTTA : UW2_BLD_MSG_PUB_0;
    case 2u:
        return UW2_BLD_MSG_SHIPYARD;
    case 3u:   /* `0x291C8`..: story flag and own nation → 410+nation, otherwise 56 */
        if (st->story && st->hero_nation == st->port_nation) {
            return UW2_BLD_MSG_HARBOR_NATION + st->hero_nation;
        }
        return UW2_BLD_MSG_HARBOR;
    case 4u:
        return UW2_BLD_MSG_LODGE;
    case 5u:   /* `0x2B478`: rank != 0 → 444 with title, otherwise 576 */
        return (st->rank != 0u) ? UW2_BLD_MSG_PALACE_TITLED
                                : UW2_BLD_MSG_PALACE_UNTITLED;
    case 6u:
        return UW2_BLD_MSG_GUILD;
    case 7u:   /* `0x2E3EE`/`0x2E3E0` (Collector 477/478),
                * `0x2E976`/`0x2E972` (Cartographer 493/494) */
        if (!st->npc_found) {
            return UW2_BLD_MSG_NPC_LOCKED;
        }
        if (st->npc_type == 0u) {
            return st->npc_contract ? UW2_BLD_MSG_NPC_COLLECTOR_CONTRACT
                                    : UW2_BLD_MSG_NPC_COLLECTOR;
        }
        if (st->npc_type == 1u) {
            return st->npc_contract ? UW2_BLD_MSG_NPC_CARTO_CONTRACT
                                    : UW2_BLD_MSG_NPC_CARTO;
        }
        if (st->npc_type == 2u) {
            return UW2_BLD_MSG_NPC_TEACHER;
        }
        return UW2_BLD_MSG_NPC_RESIDENCE;
    case 8u:   /* `0x29B5B`: Venice (0x0D) → 97, otherwise 98 */
        return (st->port == 13u) ? UW2_BLD_MSG_BANK_VENICE : UW2_BLD_MSG_BANK;
    case 9u:   /* `0x2A6AF`: tick 12..17 → 764, otherwise 235 */
        return (st->tick >= 0x0Cu && st->tick < 0x12u)
                   ? UW2_BLD_MSG_ITEMSHOP_SECRET : UW2_BLD_MSG_ITEMSHOP;
    case 10u:  /* `0x2D660`: 91 + 712 × mosque */
        return st->mosque ? UW2_BLD_MSG_MOSQUE : UW2_BLD_MSG_CHURCH;
    case 11u:
        return UW2_BLD_MSG_FORTUNE;
    default:
        return 0u;
    }
}

unsigned uw2_bld_reject(unsigned building, const uw2_bld_state *st)
{
    if (st == NULL) {
        return 0u;
    }
    switch (building) {
    case 2u:   /* `0x2D3C6`: [0xE34] & 2 → 249 «Get out!» */
        return st->ban ? UW2_BLD_MSG_SHIPYARD_BAN : 0u;
    case 5u:   /* `0x2B428`..: rank == 0 and nation is not pirate → 84; branch 443
                * (reputation/PRNG) is not modeled [G] */
        if (st->rank == 0u && st->hero_nation != 6u) {
            return UW2_BLD_MSG_PALACE_COMMONER;
        }
        return 0u;
    case 7u:
        return st->npc_found ? 0u : UW2_BLD_MSG_NPC_LOCKED;
    case 10u:  /* `0x2D6CF`..: a Muslim at church → 90, a non-Muslim in a mosque → 802 */
        if (st->mosque) {
            return (st->hero_nation != 2u) ? UW2_BLD_MSG_MOSQUE_REJECT : 0u;
        }
        return (st->hero_nation == 2u) ? UW2_BLD_MSG_CHURCH_REJECT : 0u;
    default:
        return 0u;
    }
}

/* Remove the speaker tag `|Name|\n` at the start of the record. */
static const char *skip_speaker(const char *s)
{
    if (s != NULL && s[0] == '|') {
        const char *close = strchr(s + 1, '|');

        if (close != NULL) {
            close++;
            if (*close == '\n') {
                close++;
            }
            return close;
        }
    }
    return s;
}

char *uw2_bld_greet_text(const uw2_text_bank *msg, unsigned building,
                         const uw2_bld_state *st, char *out, size_t cap)
{
    unsigned n;
    const char *tpl;
    const char *args[4];
    unsigned nargs = 0;
    size_t o = 0;
    const char *p;

    if (out == NULL || cap == 0u) {
        return out;
    }
    out[0] = '\0';
    if (msg == NULL || st == NULL) {
        return out;
    }
    n = uw2_bld_greeting(building, st);
    tpl = uw2_text_at(msg, n, 0);
    if (tpl == NULL) {
        return out;
    }
    switch (building) {
    case 0u:   /* «Hello, %s %s!» */
        if (n == UW2_BLD_MSG_MARKET_1) {
            args[nargs++] = (st->first_name != NULL) ? st->first_name : "";
            args[nargs++] = (st->last_name != NULL) ? st->last_name : "";
        }
        break;
    case 1u:   /* Pub: «Hello %s, would you like some %s?» / «…our %s!» */
        if (n == UW2_BLD_MSG_PUB_CARLOTTA) {
            args[nargs++] = (st->first_name != NULL) ? st->first_name : "";
            args[nargs++] = (st->pub_specialty != NULL) ? st->pub_specialty : "";
        } else {
            args[nargs++] = (st->pub_specialty != NULL) ? st->pub_specialty : "";
        }
        break;
    case 5u:   /* Palace: "Welcome %s %s. …" (title + surname) */
        if (n == UW2_BLD_MSG_PALACE_TITLED) {
            args[nargs++] = (st->title != NULL) ? st->title : "";
            args[nargs++] = (st->last_name != NULL) ? st->last_name : "";
        }
        break;
    case 7u:   /* Collector/Cartographer under contract: "Oh, %s %s. …" */
        if (n == UW2_BLD_MSG_NPC_COLLECTOR_CONTRACT ||
            n == UW2_BLD_MSG_NPC_CARTO_CONTRACT) {
            args[nargs++] = (st->hero == 1u) ? "Ms." : "Sir";
            args[nargs++] = (st->last_name != NULL) ? st->last_name : "";
        }
        break;
    default:
        break;
    }
    p = skip_speaker(tpl);
    while (*p != '\0' && o + 1u < cap) {
        if (p[0] == '%' && p[1] == 's') {
            const char *a = (nargs > 0u) ? args[0] : "";

            if (nargs > 1u) {
                args[0] = args[1];
            }
            nargs = (nargs > 0u) ? nargs - 1u : 0u;
            while (*a != '\0' && o + 1u < cap) {
                out[o++] = *a++;
            }
            p += 2;
            continue;
        }
        out[o++] = *p++;
    }
    out[o] = '\0';
    return out;
}

int uw2_bld_is_capital(const uint8_t *slot, unsigned port)
{
    unsigned n;

    if (slot == NULL) {
        return 0;
    }
    /* `0x5938(nation)` = country record; `0x1B08C`: `+0x0A == [0x0E32]` */
    for (n = 0u; n < 6u; n++) {
        const uint8_t *rec = slot + 0x04D6u + (size_t)n * 0x20u;

        if (rec[0x0Au] == (uint8_t)(port & 0xFFu)) {
            return 1;
        }
    }
    return 0;
}

int uw2_bld_npc_record(const uint8_t *image, size_t image_size, unsigned port,
                       unsigned *type, int *contract)
{
    unsigned i;
    const size_t base = 0x36570u + 0x27EAu;   /* DS:0x27EA (`0x5962(0)`) */

    if (type != NULL) {
        *type = 0u;
    }
    if (contract != NULL) {
        *contract = 0;
    }
    if (image == NULL || base + (size_t)UW2_BLD_NPC_COUNT * UW2_BLD_NPC_SIZE >
                             image_size) {
        return 0;
    }
    for (i = 0u; i < UW2_BLD_NPC_COUNT; i++) {
        const uint8_t *rec = image + base + (size_t)i * UW2_BLD_NPC_SIZE;

        if (rec[UW2_BLD_NPC_PORT] == (uint8_t)(port & 0xFFu)) {
            if (type != NULL) {
                *type = (unsigned)rec[UW2_BLD_NPC_TYPE];
            }
            if (contract != NULL) {
                *contract = ((rec[UW2_BLD_NPC_FLAGS] & UW2_BLD_NPC_CONTRACT) != 0)
                                ? 1 : 0;
            }
            return 1;
        }
    }
    return 0;
}

const char *uw2_bld_pub_specialty(const uint8_t *image, size_t image_size,
                                  unsigned index)
{
    /* DS:0x9A4: 14 pointer words to DS strings (rum, wine, … sake) */
    const size_t base = 0x36570u + 0x09A4u;
    unsigned ptr;

    if (image == NULL || index >= UW2_BLD_PUB_TABLE ||
        base + (size_t)index * 2u + 2u > image_size) {
        return NULL;
    }
    ptr = (unsigned)image[base + (size_t)index * 2u] |
          ((unsigned)image[base + (size_t)index * 2u + 1u] << 8);
    if (0x36570u + (size_t)ptr + 1u >= image_size) {
        return NULL;
    }
    return (const char *)(image + 0x36570u + ptr);
}

const char *uw2_bld_title(const uint8_t *image, size_t image_size,
                          unsigned rank, char *out, size_t cap)
{
    /* `DS:0xC710 + 9·rank` — BSS: zeros in the image (filled by the game somewhere
     * at runtime; the port does not yet know the source [G]) */
    const size_t base = 0x36570u + 0xC710u + (size_t)rank * 9u;

    if (out == NULL || cap == 0u) {
        return NULL;
    }
    out[0] = '\0';
    if (image == NULL || base + 9u > image_size) {
        return out;
    }
    {
        size_t k = 0;
        const size_t lim = (cap - 1u < 9u) ? (cap - 1u) : 9u;

        while (k < lim && image[base + k] != 0u) {
            out[k] = (char)image[base + k];
            ++k;
        }
        out[k] = '\0';
    }
    return out;
}

int uw2_bld_waitress(const uint8_t *image, size_t image_size, unsigned port,
                     int *carlotta, int *other)
{
    /* `0x5972(0)` = DS:0x29CA, 30 × 0x10; `0x27D32`/`0x27D72` */
    const size_t base = 0x36570u + 0x29CAu;
    unsigned i;
    int cl = 0;
    int ot = 0;

    if (carlotta != NULL) {
        *carlotta = 0;
    }
    if (other != NULL) {
        *other = 0;
    }
    if (image == NULL || base + (size_t)UW2_BLD_WAITRESS_N * UW2_BLD_WAITRESS_SIZE >
                             image_size) {
        return 0;
    }
    for (i = 0u; i < UW2_BLD_WAITRESS_N; i++) {
        const uint8_t *rec = image + base + (size_t)i * UW2_BLD_WAITRESS_SIZE;
        const unsigned flags = (unsigned)rec[UW2_BLD_WAITRESS_FLAGS];

        if ((unsigned)rec[UW2_BLD_WAITRESS_PORT] != (port & 0xFFu)) {
            continue;
        }
        if ((flags & 0x08u) == 0u) {
            continue;
        }
        if ((flags & 0x40u) != 0u) {
            cl++;
        } else {
            ot++;
        }
    }
    if (carlotta != NULL) {
        *carlotta = cl;
    }
    if (other != NULL) {
        *other = ot;
    }
    return (cl + ot > 0) ? 1 : 0;
}

/* uw2_citizen.c - citizens: state `DS:0x0E40 + 3i`, spawn, step, frames.
 *
 * See the `uw2_citizen.h` header and the `notes/findings/citizens.md` report.
 * All numbers are from the code: `& $PY tools\vmdump.py --exe uw2_orig\MAIN.EXE --start 0x89E2`.
 */
#include "uw2_citizen.h"

#include <stdio.h>
#include <string.h>

void uw2_cit_reset(uw2_citizens *c)
{
    if (c == NULL) {
        return;
    }
    /* like BSS at game start: PRNG state 0, actions not assigned */
    memset(c, 0, sizeof *c);
}

/* `0x4B66`: state = state * 0x41C64E6D + 0x3039; number = (>>16) & 0x7FFF.
 * `0x4B98`: `random(n)` = number % n, but when n == 0 the number is NOT taken at all. */
uint16_t uw2_cit_random(uw2_citizens *c, uint16_t bound)
{
    uint32_t seed;
    uint16_t value;

    if (c == NULL) {
        return 0;
    }
    if (bound == 0u) {
        return 0;
    }
    seed = c->rng * UW2_CIT_RNG_MUL + UW2_CIT_RNG_ADD;
    c->rng = seed;
    c->rng_draws++;
    value = (uint16_t)((seed >> 16) & UW2_CIT_RNG_MASK);
    return (uint16_t)(value % bound);
}

int uw2_cit_daytime(unsigned tick)
{
    /* `0x5E9A`: `cmp [737h],0xC` (jb — night), `cmp [737h],0x3C` (jae — night) */
    const unsigned t = tick & 0x7Fu;

    return (t >= UW2_CIT_DAY_FROM && t < UW2_CIT_DAY_TO) ? 1 : 0;
}

int uw2_cit_offscreen(unsigned x, unsigned y, unsigned left, unsigned top)
{
    /* `0x5F7E`: 23x23 window from (left, top) */
    if ((int)left > (int)x) {
        return 1;
    }
    if ((int)left + (int)UW2_CIT_VIEW_TILES <= (int)x) {
        return 1;
    }
    if ((int)top > (int)y) {
        return 1;
    }
    if ((int)top + (int)UW2_CIT_VIEW_TILES <= (int)y) {
        return 1;
    }
    return 0;
}

unsigned uw2_cit_walker_frame(unsigned slot, unsigned dir, unsigned x, unsigned y)
{
    /* `0x612A`: `4*(slot&1) + side + 4` — this is the number in the game BUFFER (in steps
 * of 0x500 = 2 frames); record 6 starts there at 0x1400 = 8 frames, so
 * the frame number of the record = `2*(4*(slot&1) + side) + parity`:
 *   +0x280 is added by the code (`0x6147`) when (x + y) is EVEN. */
    const unsigned base = 2u * (4u * (slot & 1u) + (dir & 3u));

    return base + ((((x + y) & 1u) == 0u) ? 1u : 0u);
}

unsigned uw2_cit_fixed_frame(unsigned type, unsigned r)
{
    /* `0x6016`: `random(2) + 2*(frame + 12)` in BUFFER numbers, minus 8 frames
 * of record 6 -> `16 + 2*type + r` */
    return 16u + 2u * (type & 3u) + (r & 1u);
}

unsigned uw2_cit_near(const uw2_citizens *c, const uw2_pm_player *player, int self,
                      unsigned x, unsigned y, unsigned tick)
{
    unsigned px = 0;
    unsigned py = 0;

    /* `0x5EB7`: at night citizens "aren't there" — nobody nearby */
    if (c == NULL || !uw2_cit_daytime(tick)) {
        return 0;
    }
    for (unsigned b = 0; b < UW2_CIT_COUNT; b++) {
        const int ox = (int)c->actor[b].x;
        const int oy = (int)c->actor[b].y;

        if ((int)b == self) {
            continue;                       /* `0x5ECF`: we don't count ourselves */
        }
        if (ox - 1 > (int)x) {              /* `0x5EE0` */
            continue;
        }
        if (ox + 1 < (int)x) {              /* `0x5EF1` */
            continue;
        }
        if (oy - 1 > (int)y) {              /* `0x5F02` */
            continue;
        }
        if (oy + 1 < (int)y) {              /* `0x5F13` */
            continue;
        }
        /* `0x5F1B`: found — who exactly */
        if (b < UW2_CIT_WALKERS) {
            return b + 1u;
        }
        if (c->actor[b].frame == 2u) {      /* `0x5F26`: type 2 — guard */
            return 7u;
        }
        return b + 1u;
    }
    /* `0x5F36`: the player is nearby (only when self is set: the building dispatcher calls
 * with -1 and does not check the player) */
    if (self < 0 || player == NULL) {
        return 0;
    }
    uw2_pm_player_map(player, &px, &py);
    if ((int)px < (int)x - 1) {
        return 0;
    }
    if ((int)px > (int)x + 1) {
        return 0;
    }
    if ((int)py < (int)y - 1) {
        return 0;
    }
    if ((int)py > (int)y + 1) {
        return 0;
    }
    return 1u;                              /* `0x5F72`: the PLAYER gets in the way */
}

void uw2_cit_spawn(uw2_citizens *c, const uw2_portmap_za *za, unsigned za_port,
                   const uw2_pm_player *player, unsigned tick,
                   const uw2_cit_guard *guard)
{
    if (c == NULL) {
        return;
    }
    /* `0x89E4`: `si = 0`, `di = 0`; `0x89EA`: when `si == 3` the counter `di`
 * increases — therefore the pairs go 0,1,2,4 (3 — HARBOR — is skipped) */
    for (unsigned si = 0; si < UW2_CIT_WALKERS; si++) {
        const unsigned di = (si >= 3u) ? 1u : 0u;
        unsigned zx = 0;
        unsigned zy = 0;

        (void)uw2_portmap_za_point(za, za_port, si + di, &zx, &zy);
        /* `0x8A06`: walking — (entrance − 2, entrance + 1), facing down (2) */
        c->actor[si].x = (uint8_t)(zx - 2u);
        c->actor[si].y = (uint8_t)(zy + 1u);
        c->actor[si].frame = 2u;
        /* `0x8A22`: stationary — (entrance + 2, entrance + 1), type = si */
        c->actor[si + UW2_CIT_FIXED_AT].x = (uint8_t)(zx + 2u);
        c->actor[si + UW2_CIT_FIXED_AT].y = (uint8_t)(zy + 1u);
        c->actor[si + UW2_CIT_FIXED_AT].frame = (uint8_t)si;
        if (si == 2u) {
            /* `0x8A35`: Shipyard — the walker stands ON the entrance, and the guard slot (6)
 * is disabled by x */
            c->actor[2].x = (uint8_t)zx;
            c->actor[2].y = (uint8_t)zy;
            c->actor[6].x = UW2_CIT_INACTIVE;
        }
    }
    /* `0x8A70`: blockade guard (only by day and only when the player stands exactly
 * below the Harbor entrance — which is where he ends up after entering the city) */
    if (guard != NULL && guard->have && uw2_cit_daytime(tick) &&
        guard->port_nation < 6u && guard->blockade != 0u && player != NULL) {
        unsigned hx = 0;
        unsigned hy = 0;

        if (uw2_portmap_za_point(za, za_port, UW2_PM_ZA_HARBOR, &hx, &hy)) {
            unsigned px = 0;
            unsigned py = 0;

            uw2_pm_player_map(player, &px, &py);
            /* `0x8AAA`: player x == harbor.x; `0x8AC2`: y == harbor.y + 1 */
            if (px == hx && (int)py == (int)hy + 1) {
                for (unsigned si = 0; si < 3u; si++) {
                    /* `0x8AD0`: (si − 1)*2 + harbor.x; `0x8AEB`: +2 (+1 every
 * other); type 2 */
                    c->actor[UW2_CIT_FIXED_AT + si].x =
                        (uint8_t)((int)hx + 2 * (int)si - 2);
                    c->actor[UW2_CIT_FIXED_AT + si].y =
                        (uint8_t)((unsigned)hy + (si & 1u) + 2u);
                    c->actor[UW2_CIT_FIXED_AT + si].frame = 2u;
                }
            }
        }
    }
}

/* Put the sprite into the list for drawing. */
static void cit_emit(uw2_citizens *c, unsigned slot, unsigned frame, unsigned x,
                     unsigned y)
{
    uw2_cit_sprite *s;

    if (c->drawn >= UW2_CIT_COUNT) {
        return;
    }
    s = &c->draw[c->drawn++];
    s->slot = slot;
    s->frame = frame;
    s->x = x;
    s->y = y;
}

/* Shift of advice families: `0x6209` — `[0x734] != 0` (year is not the first) AND port < 42. */
static unsigned cit_tips_shift(const uw2_cit_talk_ctx *ctx)
{
    if (ctx == NULL) {
        return 0u;
    }
    if (ctx->year != UW2_CIT_TIPS_YEAR && ctx->port < UW2_CIT_TIPS_PORT_MAX) {
        return UW2_CIT_TIPS_SHIFT;
    }
    return 0u;
}

unsigned uw2_cit_talk_message(const uw2_cit_talk_ctx *ctx, unsigned who)
{
    unsigned day = (ctx != NULL) ? (ctx->day % 10u) : 0u;
    unsigned port = (ctx != NULL) ? ctx->port : 0u;
    unsigned shift = cit_tips_shift(ctx);

    switch (who) {
    case 1u:            /* `0x6270`: woman at the Market — 642 + port number */
        return UW2_CIT_MSG_MARKET + port;
    case 2u:            /* `0x627C`: man at the Pub — 1274 + day%10 (+30) */
        return UW2_CIT_MSG_PUB + day + shift;
    case 3u:            /* `0x6292`: woman at the Shipyard — 640 (model) or 641 */
        if (ctx != NULL && ctx->ship != 0xFFu) {
            return UW2_CIT_MSG_SHIPYARD;
        }
        return UW2_CIT_MSG_SHIPYARD + 1u;
    case 4u:            /* `0x62E1`: man at the Lodge — 1264 + day%10 (+30) */
        return UW2_CIT_MSG_LODGE + day + shift;
    case 5u:            /* `0x62F7`: waiting person — 578 at a supply port, otherwise 1284 */
        if (port >= UW2_PM_SUPPLY_FIRST) {
            return UW2_CIT_MSG_SUPPLY;
        }
        return UW2_CIT_MSG_TIPS + day + shift;
    case 6u:            /* `0x631E`: dog — 619 + port % 3 */
        return UW2_CIT_MSG_DOG + (port % 3u);
    case 7u:            /* `0x6332`: guard — 622 */
        return UW2_CIT_MSG_GUARD;
    case 8u: {          /* `0x634E`: old man — 616, then 617 (or 618) */
        return UW2_CIT_MSG_OLDMAN;
    }
    default:
        return 0u;
    }
}

/* String from the image by DS offset (up to NUL or 63 characters). */
static void cit_ds_str(const uint8_t *image, size_t image_size, unsigned ds_off,
                       char *out, size_t out_n)
{
    size_t o = 0;

    if (out == NULL || out_n == 0u) {
        return;
    }
    out[0] = '\0';
    if (image == NULL) {
        return;
    }
    for (unsigned i = 0; i < 63u; i++) {
        const size_t at = (size_t)UW2_CIT_DS_OFFSET + ds_off + i;

        if (at >= image_size) {
            break;
        }
        if (image[at] == 0u) {
            break;
        }
        if (o + 1u < out_n) {
            out[o++] = (char)image[at];
        }
    }
    out[o] = '\0';
}

int uw2_cit_good_name(const uint8_t *image, size_t image_size, unsigned good,
                      char *out, size_t out_n)
{
    const size_t at = (size_t)UW2_CIT_DS_OFFSET + UW2_CIT_GOODS_DS + 2u * good;

    if (out == NULL || out_n == 0u) {
        return 0;
    }
    out[0] = '\0';
    if (image == NULL || at + 1u >= image_size) {
        return 0;
    }
    {
        const unsigned name_off = (unsigned)image[at] |
                                  ((unsigned)image[at + 1u] << 8);

        if (name_off == 0u) {
            return 0;
        }
        cit_ds_str(image, image_size, name_off, out, out_n);
    }
    return (out[0] != '\0') ? 1 : 0;
}

const char *uw2_cit_good_is_are(const uint8_t *image, size_t image_size,
                                unsigned good)
{
    static const char *are = "are";
    static const char *is = "is";
    const size_t at = (size_t)UW2_CIT_DS_OFFSET + UW2_CIT_PLURAL_DS;

    if (image == NULL || at + 1u >= image_size) {
        return is;
    }
    /* `0x636D`: two bytes of the list; if matched — "are" (`0x8EEE`), otherwise "is" */
    if (good == (unsigned)image[at] || good == (unsigned)image[at + 1u]) {
        return are;
    }
    return is;
}

int uw2_cit_talk_args(const uint8_t *image, size_t image_size,
                      const uw2_cit_talk_ctx *ctx, unsigned who, char *a1,
                      size_t a1n, char *a2, size_t a2n)
{
    int args = 0;

    if (a1 != NULL && a1n > 0u) {
        a1[0] = '\0';
    }
    if (a2 != NULL && a2n > 0u) {
        a2[0] = '\0';
    }
    if (ctx == NULL) {
        return 0;
    }
    if (who == 5u && ctx->port >= UW2_PM_SUPPLY_FIRST) {
        /* `0x62FE`: `lea ax,[si+4]` — the port NAME (`+0x04` of the 20 B record) */
        if (a1 != NULL && a1n > 0u && ctx->port_name != NULL) {
            (void)snprintf(a1, a1n, "%s", ctx->port_name);
            args = 1;
        }
        return args;
    }
    if (who == 3u && ctx->ship != 0xFFu) {
        /* `0x62CA`: SHIP name from the instance record (`0x59CE`) */
        if (a1 != NULL && a1n > 0u && ctx->ship_name != NULL) {
            (void)snprintf(a1, a1n, "%s", ctx->ship_name);
            args = 1;
        }
        return args;
    }
    if (who == 8u && ctx->specialty != 0xFFu) {
        /* `0x634E`: "%s %s the specialty of this port." — the goods and "are/is" */
        if (uw2_cit_good_name(image, image_size, ctx->specialty, a1, a1n)) {
            args = 1;
            if (a2 != NULL && a2n > 0u) {
                (void)snprintf(a2, a2n, "%s",
                               uw2_cit_good_is_are(image, image_size,
                                                   ctx->specialty));
                args = 2;
            }
        }
    }
    return args;
}

/* Text of the old man's second line: 617 (has a specialty) or 618 (none). */
unsigned uw2_cit_talk_followup(const uw2_cit_talk_ctx *ctx)
{
    if (ctx != NULL && ctx->specialty != 0xFFu) {
        return UW2_CIT_MSG_OLDMAN + 1u;    /* 617 */
    }
    return UW2_CIT_MSG_OLDMAN + 2u;        /* 618 */
}

unsigned uw2_cit_step(uw2_citizens *c, const uw2_portmap *pm, const uw2_portmap_za *za,
                      unsigned za_port, const uw2_pm_player *player, unsigned tick,
                      const uw2_cit_guard *guard)
{
    unsigned left = 0;
    unsigned top = 0;

    if (c == NULL) {
        return 0;
    }
    c->drawn = 0;
    c->rng_draws = 0;
    /* `0x5FAF`: night — NO drawing, NO movement, NO random numbers: only
 * respawn (this is the "night frames" — there are none) */
    if (!uw2_cit_daytime(tick)) {
        uw2_cit_spawn(c, za, za_port, player, tick, guard);
        return 0;
    }
    if (player != NULL) {
        left = player->left;
        top = player->top;
    }
    /* --- phase 1 (`0x5FDF`): stationary 4..7 ------------------------------ */
    for (unsigned slot = UW2_CIT_FIXED_AT; slot < UW2_CIT_COUNT; slot++) {
        const unsigned x = c->actor[slot].x;
        const unsigned y = c->actor[slot].y;

        if (uw2_cit_offscreen(x, y, left, top)) {
            continue;               /* off-window: random(2) is NOT taken */
        }
        cit_emit(c, slot,
                 uw2_cit_fixed_frame(c->actor[slot].frame, uw2_cit_random(c, 2u)), x,
                 y);
    }
    /* --- phase 2 (`0x604D`): walking 0..3 ---------------------------------- */
    for (unsigned slot = 0; slot < UW2_CIT_WALKERS; slot++) {
        const unsigned x = c->actor[slot].x;
        const unsigned y = c->actor[slot].y;
        unsigned dir;
        int nx;
        int ny;
        int blocked = 0;

        /* `0x607C`: random(10) == 0 -> new side random(4) */
        if (uw2_cit_random(c, 10u) == 0u) {
            dir = uw2_cit_random(c, 4u);
        } else {
            dir = c->actor[slot].frame;
        }
        nx = (int)x;
        ny = (int)y;
        /* `0x60A1`: random(3) == 0 -> attempt a one-cell step */
        if (uw2_cit_random(c, 3u) == 0u) {
            switch (dir & 3u) {
            case 0u: ny--; break;
            case 1u: nx++; break;
            case 2u: ny++; break;
            default: nx--; break;
            }
        }
        /* `0x60F2`: someone (or the player) is nearby */
        if (uw2_cit_near(c, player, (int)slot, (unsigned)(uint16_t)nx,
                         (unsigned)(uint16_t)ny, tick) != 0u) {
            blocked = 1;
        }
        /* `0x60FA`/`0x6100`: edge of the area (0x5E; −1 and 255 too) */
        if ((uint16_t)nx >= (uint16_t)UW2_CIT_EDGE ||
            (uint16_t)ny >= (uint16_t)UW2_CIT_EDGE) {
            blocked = 1;
        }
        /* `0x6113`: cell walkability — the same `0x5DE0` rule as for the player */
        if (!blocked && !uw2_portmap_walkable(pm, (unsigned)nx, (unsigned)ny)) {
            blocked = 1;
        }
        if (blocked) {
            /* `0x6178`: stay, draw at the old place, turn
 * `0x61DD`: (random(3) + side − 1) & 3 */
            if (!uw2_cit_offscreen(x, y, left, top)) {
                cit_emit(c, slot, uw2_cit_walker_frame(slot, dir, x, y), x, y);
            }
            c->actor[slot].frame =
                (uint8_t)((uw2_cit_random(c, 3u) + dir - 1u) & 3u);
        } else {
            if (!uw2_cit_offscreen((unsigned)nx, (unsigned)ny, left, top)) {
                cit_emit(c, slot, uw2_cit_walker_frame(slot, dir, (unsigned)nx,
                                                       (unsigned)ny),
                         (unsigned)nx, (unsigned)ny);
            }
            c->actor[slot].x = (uint8_t)nx;
            c->actor[slot].y = (uint8_t)ny;
            c->actor[slot].frame = (uint8_t)(dir & 3u);
        }
    }
    return c->drawn;
}

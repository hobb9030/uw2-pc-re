/* uw2_portmap.c - port map data (PORTCHIP, PORTMAP, CHIP_NO, ZA_DAT).
 *
 * Porting: city loader `0x8796` (file 0xDD96), tile blitter `0x2111`,
 * walkability test `0x5DE0`, city entry `0x8B01`. Addresses and rationale —
 * in the uw2_portmap.h header and notes/findings/port-screen.md.
 */
#include "uw2_portmap.h"

#include <stdio.h>
#include <string.h>

#include "uw2_arch.h"

/* --- small helpers -------------------------------------------------- */

static void pm_path(char *out, size_t cap, const char *dir, const char *name)
{
    (void)snprintf(out, cap, "%s/%s", dir, name);
}

/* Unpack archive record `name` number `record` into a buffer. */
static int pm_extract(const char *dir, const char *name, int record, uw2_buf *out,
                      uw2_err *err)
{
    char path[512];
    uw2_buf file;
    uw2_archive arch;
    int ok = 0;

    memset(&file, 0, sizeof file);
    memset(&arch, 0, sizeof arch);
    pm_path(path, sizeof path, dir, name);
    if (!uw2_read_file(path, &file, err)) {
        return 0;
    }
    if (!uw2_archive_open(file.data, file.size, &arch, err)) {
        uw2_buf_free(&file);
        return 0;
    }
    if ((size_t)record >= arch.count) {
        uw2_err_set(err, "%s: no record %d (total %lu)", path, record,
                    (unsigned long)arch.count);
    } else {
        ok = uw2_archive_extract(file.data, file.size, &arch, record, out, err);
    }
    uw2_archive_free(&arch);
    uw2_buf_free(&file);
    return ok;
}

int uw2_portmap_tileset_of(const char *dir, unsigned port, unsigned *tileset,
                           uw2_err *err)
{
    char path[512];
    uw2_buf file;
    unsigned set;

    if (tileset == NULL) {
        uw2_err_set(err, "tile set: no output");
        return 0;
    }
    /* Supply ports (>= 100) always use set 3 (`0x88E7`: records 6 and 7) */
    if (port >= UW2_PM_SUPPLY_FIRST) {
        *tileset = UW2_PM_SUPPLY_SET;
        return 1;
    }
    memset(&file, 0, sizeof file);
    pm_path(path, sizeof path, dir, "CHIP_NO.DAT");
    if (!uw2_read_file(path, &file, err)) {
        return 0;
    }
    if (port >= file.size) {
        uw2_err_set(err, "CHIP_NO.DAT: %lu B, port %u outside table",
                    (unsigned long)file.size, port);
        uw2_buf_free(&file);
        return 0;
    }
    set = file.data[port];
    uw2_buf_free(&file);
    if (set >= UW2_PM_TILESETS) {
        uw2_err_set(err, "CHIP_NO.DAT[%u] = %u, but %u sets exist", port, set,
                    UW2_PM_TILESETS);
        return 0;
    }
    *tileset = set;
    return 1;
}

int uw2_portmap_load(const char *dir, unsigned port, uw2_portmap *out, uw2_err *err)
{
    uw2_buf rec;
    unsigned set = 0;
    unsigned map_rec;

    if (out == NULL || dir == NULL) {
        uw2_err_set(err, "port map: empty arguments");
        return 0;
    }
    memset(out, 0, sizeof(*out));
    memset(&rec, 0, sizeof rec);
    if (!uw2_portmap_tileset_of(dir, port, &set, err)) {
        return 0;
    }
    map_rec = (port >= UW2_PM_SUPPLY_FIRST) ? (unsigned)UW2_PM_MAP_SUPPLY : port;

    /* tile sheet: PORTCHIP[2 * set] (`0x87CC`) */
    if (!pm_extract(dir, "PORTCHIP.LZW", (int)(2u * set), &rec, err)) {
        return 0;
    }
    if (rec.size < UW2_PM_SHEET_BYTES) {
        uw2_err_set(err, "PORTCHIP[%u]: %lu B, need %u", 2u * set,
                    (unsigned long)rec.size, UW2_PM_SHEET_BYTES);
        uw2_buf_free(&rec);
        return 0;
    }
    memcpy(out->sheet, rec.data, UW2_PM_SHEET_BYTES);
    uw2_buf_free(&rec);

    /* thresholds: PORTCHIP[2 * set + 1] (`0x87E0`) */
    if (!pm_extract(dir, "PORTCHIP.LZW", (int)(2u * set + 1u), &rec, err)) {
        return 0;
    }
    if (rec.size < 4u) {
        uw2_err_set(err, "PORTCHIP[%u]: %lu B, need 4 (thresholds)", 2u * set + 1u,
                    (unsigned long)rec.size);
        uw2_buf_free(&rec);
        return 0;
    }
    memcpy(out->thresholds, rec.data, 4u);
    uw2_buf_free(&rec);

    /* map: PORTMAP[port] (`0x88B3`) or PORTMAP[100] (`0x89A7`) */
    if (!pm_extract(dir, "PORTMAP.LZW", (int)map_rec, &rec, err)) {
        return 0;
    }
    if (rec.size != UW2_PM_MAP_BYTES) {
        uw2_err_set(err, "PORTMAP[%u]: %lu B, expected %u", map_rec,
                    (unsigned long)rec.size, UW2_PM_MAP_BYTES);
        uw2_buf_free(&rec);
        return 0;
    }
    memcpy(out->map, rec.data, UW2_PM_MAP_BYTES);
    uw2_buf_free(&rec);

    out->port = (uint16_t)port;
    out->tileset = set;
    out->map_record = map_rec;
    return 1;
}

/* --- tiles ------------------------------------------------------------- */

uint8_t uw2_portmap_tile(const uw2_portmap *pm, unsigned col, unsigned row)
{
    if (pm == NULL || col >= UW2_PM_MAP_STRIDE || row >= UW2_PM_MAP_STRIDE) {
        return 0u;
    }
    return pm->map[(size_t)row * UW2_PM_MAP_STRIDE + (size_t)col];
}

uint8_t uw2_portmap_tile_pixel(const uw2_portmap *pm, unsigned tile, unsigned px,
                               unsigned py)
{
    const uint8_t *t;
    uint8_t color = 0u;

    if (pm == NULL || tile >= UW2_PM_TILES || px >= UW2_PM_TILE_W ||
        py >= UW2_PM_TILE_H) {
        return 0u;
    }
    /* blitter `0x2111` reads 32 B per plane, row = 2 bytes */
    t = pm->sheet + (size_t)tile * UW2_PM_TILE_BYTES;
    for (unsigned plane = 0u; plane < 4u; plane++) {
        const uint8_t byte = t[plane * UW2_PM_TILE_PLANE + py * 2u + (px >> 3)];

        if ((byte & (uint8_t)(0x80u >> (px & 7u))) != 0u) {
            color = (uint8_t)(color | (uint8_t)(1u << plane));
        }
    }
    return color;
}

unsigned uw2_portmap_tile_ink(const uw2_portmap *pm, unsigned tile)
{
    unsigned ink = 0;

    for (unsigned py = 0; py < UW2_PM_TILE_H; py++) {
        for (unsigned px = 0; px < UW2_PM_TILE_W; px++) {
            if (uw2_portmap_tile_pixel(pm, tile, px, py) != 0u) {
                ink++;
            }
        }
    }
    return ink;
}

/* --- walkability (`0x5DE0`) ------------------------------------------- */

int uw2_portmap_walkable(const uw2_portmap *pm, unsigned x, unsigned y)
{
    unsigned left;
    unsigned right;

    if (pm == NULL) {
        return 0;
    }
    /* two tiles UNDER the sprite's feet: (x, y+1) and (x+1, y+1).
 * Bounds follow the row STRIDE (96): the right tile may be column 95,
 * while position coordinates are 0..94 (as in `0x5DE0` and the research). */
    if (x + 1u >= UW2_PM_MAP_STRIDE || y + 1u >= UW2_PM_MAP_STRIDE) {
        return 0;
    }
    left = pm->map[(size_t)(y + 1u) * UW2_PM_MAP_STRIDE + (size_t)x];
    right = pm->map[(size_t)(y + 1u) * UW2_PM_MAP_STRIDE + (size_t)x + 1u];
    /* `0x5DF5`: left >= c -> not allowed */
    if (left >= pm->thresholds[2]) {
        return 0;
    }
    /* `0x5DFD`: right < b -> allowed */
    if (right < pm->thresholds[1]) {
        return 1;
    }
    /* `0x5E05`: right < c -> not allowed; otherwise `0x5E0D`: right < d */
    if (right < pm->thresholds[2]) {
        return 0;
    }
    return (right < pm->thresholds[3]) ? 1 : 0;
}

unsigned uw2_portmap_walkable_count(const uw2_portmap *pm)
{
    unsigned count = 0;

    for (unsigned y = 0; y < UW2_PM_MAP_VALID; y++) {
        for (unsigned x = 0; x < UW2_PM_MAP_VALID; x++) {
            if (uw2_portmap_walkable(pm, x, y)) {
                count++;
            }
        }
    }
    return count;
}

/* Breadth-first traversal over walkable positions (4 sides, no diagonals). */
unsigned uw2_portmap_walkable_area(const uw2_portmap *pm, unsigned x, unsigned y)
{
    static uint8_t seen[UW2_PM_MAP_VALID * UW2_PM_MAP_VALID];
    static uint16_t queue[UW2_PM_MAP_VALID * UW2_PM_MAP_VALID];
    unsigned head = 0;
    unsigned tail = 0;
    unsigned count = 0;

    if (pm == NULL || !uw2_portmap_walkable(pm, x, y)) {
        return 0;
    }
    memset(seen, 0, sizeof seen);
    queue[tail++] = (uint16_t)(y * UW2_PM_MAP_VALID + x);
    seen[y * UW2_PM_MAP_VALID + x] = 1u;
    while (head < tail) {
        const unsigned idx = queue[head++];
        const unsigned cx = idx % UW2_PM_MAP_VALID;
        const unsigned cy = idx / UW2_PM_MAP_VALID;
        static const int dx[4] = { 0, 1, 0, -1 };
        static const int dy[4] = { -1, 0, 1, 0 };

        count++;
        for (unsigned k = 0; k < 4u; k++) {
            const int nx = (int)cx + dx[k];
            const int ny = (int)cy + dy[k];

            if (nx < 0 || ny < 0 || nx >= (int)UW2_PM_MAP_VALID ||
                ny >= (int)UW2_PM_MAP_VALID) {
                continue;
            }
            if (seen[(unsigned)ny * UW2_PM_MAP_VALID + (unsigned)nx] != 0u) {
                continue;
            }
            if (!uw2_portmap_walkable(pm, (unsigned)nx, (unsigned)ny)) {
                continue;
            }
            seen[(unsigned)ny * UW2_PM_MAP_VALID + (unsigned)nx] = 1u;
            queue[tail++] = (uint16_t)((unsigned)ny * UW2_PM_MAP_VALID + (unsigned)nx);
        }
    }
    return count;
}

/* --- city entry (`0x8B01`) ------------------------------------------- */

void uw2_portmap_view_origin(unsigned harbor_x, unsigned harbor_y, unsigned *left,
                             unsigned *top)
{
    int lx = (int)harbor_x - (int)UW2_PM_VIEW_DX;   /* `0x8B37`: -0x0C */
    int ty = (int)harbor_y - (int)UW2_PM_VIEW_DY;   /* `0x8B2C`: -0x0D */

    if (lx < 0) {
        lx = 0;                                     /* `0x8B46` */
    } else if (lx >= (int)UW2_PM_VIEW_MAX) {
        lx = (int)UW2_PM_VIEW_MAX;                  /* `0x8B53` */
    }
    if (ty < 0) {
        ty = 0;                                     /* `0x8B60` */
    } else if (ty >= (int)UW2_PM_VIEW_MAX) {
        ty = (int)UW2_PM_VIEW_MAX;                  /* `0x8B6F` */
    }
    if (left != NULL) {
        *left = (unsigned)lx;
    }
    if (top != NULL) {
        *top = (unsigned)ty;
    }
}

/* --- view drawing (`0x5CBE`) ---------------------------------------- */

unsigned uw2_portmap_draw_view(uint8_t *canvas, int canvas_w, int canvas_h,
                               const uw2_portmap *pm, unsigned left, unsigned top)
{
    unsigned drawn = 0;

    if (canvas == NULL || pm == NULL) {
        return 0;
    }
    if (canvas_w < UW2_PM_VIEW_X + (int)UW2_PM_VIEW_PX ||
        canvas_h < UW2_PM_VIEW_Y + (int)UW2_PM_VIEW_PX) {
        return 0;
    }
    for (unsigned row = 0; row < UW2_PM_VIEW_TILES; row++) {
        for (unsigned col = 0; col < UW2_PM_VIEW_TILES; col++) {
            const unsigned mx = left + col;
            const unsigned my = top + row;
            unsigned tile;

            if (mx >= UW2_PM_MAP_STRIDE || my >= UW2_PM_MAP_STRIDE) {
                continue;
            }
            tile = pm->map[(size_t)my * UW2_PM_MAP_STRIDE + (size_t)mx];
            if (tile >= UW2_PM_TILES) {
                continue;
            }
            for (unsigned py = 0; py < UW2_PM_TILE_H; py++) {
                const int dy = (int)UW2_PM_VIEW_Y + (int)(row * UW2_PM_TILE_H) + (int)py;

                for (unsigned px = 0; px < UW2_PM_TILE_W; px++) {
                    const int dx = (int)UW2_PM_VIEW_X +
                                   (int)(col * UW2_PM_TILE_W) + (int)px;

                    if (dx < 0 || dy < 0 || dx >= canvas_w || dy >= canvas_h) {
                        continue;
                    }
                    canvas[(size_t)dy * (size_t)canvas_w + (size_t)dx] =
                        uw2_portmap_tile_pixel(pm, tile, px, py);
                }
            }
            drawn++;
        }
    }
    return drawn;
}

/* --- player and walking (`0xB9E8`, scrolling `0xBC82`) --------------------- */

void uw2_pm_player_init(uw2_pm_player *p, unsigned harbor_x, unsigned harbor_y)
{
    unsigned left = 0;
    unsigned top = 0;

    uw2_portmap_view_origin(harbor_x, harbor_y, &left, &top);
    p->left = left;
    p->top = top;
    p->x = harbor_x - left;                 /* `0x8B75`: player x = harbor − left */
    p->y = harbor_y - top + 1u;             /* `0x8B81`: +1 */
    p->facing = 0u;
}

void uw2_pm_player_map(const uw2_pm_player *p, unsigned *mx, unsigned *my)
{
    if (mx != NULL) {
        *mx = p->left + p->x;
    }
    if (my != NULL) {
        *my = p->top + p->y;
    }
}

/* Window scroll: `0xBC82` keeps the player in 4..18 while the window edge is not 0/72. */
static void pm_scroll(uw2_pm_player *p)
{
    if (p->x < 4u && p->left > 0u) {
        p->left--;
        p->x++;
    } else if (p->x > 18u && p->left < UW2_PM_VIEW_MAX) {
        p->left++;
        p->x--;
    }
    if (p->y < 4u && p->top > 0u) {
        p->top--;
        p->y++;
    } else if (p->y > 18u && p->top < UW2_PM_VIEW_MAX) {
        p->top++;
        p->y--;
    }
}

/* Obstacle detour (`0xBABF`): return 1 if there is a passage along side
 * (sdx,sdy), and its distance in *dist. */
static int pm_side_open(const uw2_portmap *pm, unsigned mx, unsigned my, int dx, int dy,
                        int sdx, int sdy, unsigned *dist)
{
    for (int k = 1; k <= 19; k++) {
        const int sx = (int)mx + k * sdx;
        const int sy = (int)my + k * sdy;

        if (sx < 0 || sy < 0 || sx >= (int)UW2_PM_MAP_VALID ||
            sy >= (int)UW2_PM_MAP_VALID) {
            return 0;                       /* off the map — the side ends */
        }
        if (!uw2_portmap_walkable(pm, (unsigned)sx, (unsigned)sy)) {
            return 0;                       /* cannot stand there — the side ends */
        }
        {
            const int fx = sx + dx;         /* step further in the original direction */
            const int fy = sy + dy;

            if (fx < 0 || fy < 0 || fx >= (int)UW2_PM_MAP_VALID ||
                fy >= (int)UW2_PM_MAP_VALID) {
                return 0;                   /* `0xBABF`: and that is the end of the side */
            }
            if (uw2_portmap_walkable(pm, (unsigned)fx, (unsigned)fy)) {
                *dist = (unsigned)k;
                return 1;                   /* passage found at distance k */
            }
        }
    }
    return 0;
}

int uw2_portmap_step(const uw2_portmap *pm, uw2_pm_player *p, unsigned dir)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    unsigned mx = 0;
    unsigned my = 0;
    int nx;
    int ny;

    if (pm == NULL || p == NULL || dir > 3u) {
        return 0;
    }
    uw2_pm_player_map(p, &mx, &my);
    /* 1. `0xBA17`: the new position must be inside window 0..22 */
    nx = (int)p->x + dx[dir];
    ny = (int)p->y + dy[dir];
    if (nx < 0 || ny < 0 || nx >= (int)UW2_PM_VIEW_TILES ||
        ny >= (int)UW2_PM_VIEW_TILES) {
        p->facing = dir;
        return 0;
    }
    /* 4. `0xBA91`: step if the cell underfoot is walkable */
    if ((int)mx + dx[dir] >= 0 && (int)my + dy[dir] >= 0 &&
        (unsigned)((int)mx + dx[dir]) < UW2_PM_MAP_VALID &&
        (unsigned)((int)my + dy[dir]) < UW2_PM_MAP_VALID &&
        uw2_portmap_walkable(pm, (unsigned)((int)mx + dx[dir]),
                             (unsigned)((int)my + dy[dir]))) {
        p->x = (unsigned)nx;
        p->y = (unsigned)ny;
        p->facing = dir;
        pm_scroll(p);
        return 1;
    }
    /* 5. `0xBABF`: sideways detour — sides (dy,dx) and (-dy,-dx) */
    {
        const int s1dx = dy[dir];
        const int s1dy = dx[dir];
        unsigned d1 = 0;
        unsigned d2 = 0;
        const int ok1 = pm_side_open(pm, mx, my, dx[dir], dy[dir], s1dx, s1dy, &d1);
        const int ok2 = pm_side_open(pm, mx, my, dx[dir], dy[dir], -s1dx, -s1dy, &d2);
        int use_second = 0;
        int sdx = 0;
        int sdy = 0;

        if (ok1 && ok2) {
            /* nearer side; on a tie — the second one (`(−dy,−dx)`) */
            use_second = (d2 <= d1) ? 1 : 0;
        } else if (ok2) {
            use_second = 1;
        } else if (!ok1) {
            p->facing = dir;                /* no passage — only turn */
            return 0;
        }
        sdx = use_second ? -s1dx : s1dx;
        sdy = use_second ? -s1dy : s1dy;
        nx = (int)p->x + sdx;
        ny = (int)p->y + sdy;
        if (nx < 0 || ny < 0 || nx >= (int)UW2_PM_VIEW_TILES ||
            ny >= (int)UW2_PM_VIEW_TILES) {
            p->facing = dir;
            return 0;
        }
        p->x = (unsigned)nx;
        p->y = (unsigned)ny;
        /* 6. `0xBD00`: the player faces the direction stepped (sideways) */
        p->facing = (sdx > 0) ? 1u : (sdx < 0) ? 3u : (sdy > 0) ? 2u : 0u;
        pm_scroll(p);
        return 1;
    }
}

/* --- citizens in the player's path (`0xB9E8`) -------------------------------- */

/* `0x5EAF` with self = -1 via callback (the port does not depend on uw2_citizen). */
static unsigned pm_near(const uw2_pm_people *people, unsigned x, unsigned y)
{
    if (people == NULL || people->near == NULL) {
        return 0u;
    }
    return people->near(people->ctx, x, y);
}

/* Cell is "free": walkable and nobody nearby (`0xB9E8`, step 4). */
static int pm_cell_free(const uw2_portmap *pm, const uw2_pm_people *people,
                        int x, int y)
{
    if (x < 0 || y < 0 || x >= (int)UW2_PM_MAP_VALID || y >= (int)UW2_PM_MAP_VALID) {
        return 0;
    }
    if (!uw2_portmap_walkable(pm, (unsigned)x, (unsigned)y)) {
        return 0;
    }
    return (pm_near(people, (unsigned)x, (unsigned)y) == 0u) ? 1 : 0;
}

/* Obstacle detour with citizens (`0xBABF`): the side also ends when
 * someone stands next to the cell; the "next cell" must also be free. */
static int pm_side_open_people(const uw2_portmap *pm, const uw2_pm_people *people,
                               int mx, int my, int dx, int dy, int sdx, int sdy,
                               int *dist)
{
    for (int k = 1; k <= 19; k++) {
        const int sx = mx + k * sdx;
        const int sy = my + k * sdy;
        const int fx = sx + dx;
        const int fy = sy + dy;

        if (!pm_cell_free(pm, people, sx, sy)) {
            return 0;                       /* off-map / not walkable / someone nearby */
        }
        if (fx < 0 || fy < 0 || fx >= (int)UW2_PM_MAP_VALID ||
            fy >= (int)UW2_PM_MAP_VALID) {
            return 0;
        }
        if (pm_cell_free(pm, people, fx, fy)) {
            *dist = k;
            return 1;
        }
    }
    return 0;
}

int uw2_portmap_step_people(const uw2_portmap *pm, uw2_pm_player *p, unsigned dir,
                            uw2_pm_people *people)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    unsigned mx = 0;
    unsigned my = 0;
    int nx;
    int ny;
    unsigned who;

    if (pm == NULL || p == NULL || dir > 3u) {
        return 0;
    }
    uw2_pm_player_map(p, &mx, &my);
    nx = (int)p->x + dx[dir];
    ny = (int)p->y + dy[dir];
    /* 1. `0x6424`: new position outside window 0..22 — only turn */
    if (nx < 0 || ny < 0 || nx >= (int)UW2_PM_VIEW_TILES ||
        ny >= (int)UW2_PM_VIEW_TILES) {
        p->facing = dir;
        return 0;
    }
    /* 2. `0x6461`: `0x5EAF`(-1, absolute coordinates of the new cell) and a counter */
    who = pm_near(people, mx + (unsigned)dx[dir], my + (unsigned)dy[dir]);
    if (people != NULL) {
        people->talked_who = 0u;
    }
    if (who != 0u && people != NULL && people->talk_counter >= UW2_PM_TALK_MAX) {
        /* `0x6478`: show the line, counter = 0, NO step and NO turn */
        people->talked_who = who;
        people->talk_counter = 0u;
        return 2;
    }
    /* 3. `0x6486`: counter grows to 10 */
    if (people != NULL && people->talk_counter < UW2_PM_TALK_MAX) {
        people->talk_counter++;
    }
    /* 4. `0x6491`: step if the cell is walkable AND nobody is nearby */
    if (pm_cell_free(pm, people, (int)mx + dx[dir], (int)my + dy[dir])) {
        p->x = (unsigned)nx;
        p->y = (unsigned)ny;
        p->facing = dir;
        pm_scroll(p);
        return 1;
    }
    /* 5. `0x64BF`: sideways detour — the same pair of conditions for each k */
    {
        const int s1dx = dy[dir];
        const int s1dy = dx[dir];
        int d1 = 0;
        int d2 = 0;
        const int ok1 = pm_side_open_people(pm, people, (int)mx, (int)my, dx[dir],
                                            dy[dir], s1dx, s1dy, &d1);
        const int ok2 = pm_side_open_people(pm, people, (int)mx, (int)my, dx[dir],
                                            dy[dir], -s1dx, -s1dy, &d2);
        int use_second = 0;
        int sdx;
        int sdy;

        if (ok1 && ok2) {
            use_second = (d2 <= d1) ? 1 : 0;
        } else if (ok2) {
            use_second = 1;
        } else if (!ok1) {
            p->facing = dir;                /* no passage — only turn */
            return 0;
        }
        sdx = use_second ? -s1dx : s1dx;
        sdy = use_second ? -s1dy : s1dy;
        nx = (int)p->x + sdx;
        ny = (int)p->y + sdy;
        if (nx < 0 || ny < 0 || nx >= (int)UW2_PM_VIEW_TILES ||
            ny >= (int)UW2_PM_VIEW_TILES) {
            p->facing = dir;
            return 0;
        }
        p->x = (unsigned)nx;
        p->y = (unsigned)ny;
        /* 6. `0xBD00`: the player faces the direction stepped (sideways) */
        p->facing = (sdx > 0) ? 1u : (sdx < 0) ? 3u : (sdy > 0) ? 2u : 0u;
        pm_scroll(p);
        return 1;
    }
}

/* --- ZA_DAT.DAT ------------------------------------------------------- */

int uw2_portmap_za_load(const char *dir, uw2_portmap_za *out, uw2_err *err)
{
    char path[512];
    uw2_buf file;

    if (out == NULL || dir == NULL) {
        uw2_err_set(err, "ZA_DAT: empty arguments");
        return 0;
    }
    memset(out, 0, sizeof(*out));
    memset(&file, 0, sizeof file);
    pm_path(path, sizeof path, dir, "ZA_DAT.DAT");
    if (!uw2_read_file(path, &file, err)) {
        return 0;
    }
    if (file.size < (size_t)UW2_PM_ZA_COUNT * UW2_PM_ZA_BYTES) {
        uw2_err_set(err, "ZA_DAT.DAT: %lu B, need %u", (unsigned long)file.size,
                    UW2_PM_ZA_COUNT * UW2_PM_ZA_BYTES);
        uw2_buf_free(&file);
        return 0;
    }
    memcpy(out->rec, file.data, (size_t)UW2_PM_ZA_COUNT * UW2_PM_ZA_BYTES);
    uw2_buf_free(&file);
    return 1;
}

int uw2_portmap_za_point(const uw2_portmap_za *za, unsigned port, unsigned index,
                         unsigned *x, unsigned *y)
{
    if (za == NULL || port >= UW2_PM_ZA_COUNT || index >= UW2_PM_ZA_PAIRS) {
        return 0;
    }
    if (x != NULL) {
        *x = za->rec[port][index * 2u];
    }
    if (y != NULL) {
        *y = za->rec[port][index * 2u + 1u];
    }
    return 1;
}

/* ---------------------------------------------- building entry (session 12) */

/* `0x5D7E`: number of the building the player is STANDING on, or -1. Comparison, as in the code,
 * is BYTE-WISE (`cmp byte`).
 * `& $PY tools\vmdump.py --exe uw2_orig\MAIN.EXE --start 0x5D7E --end 0x5DC9` */
int uw2_portmap_building_at(const uw2_portmap_za *za, unsigned port,
                            unsigned map_x, unsigned map_y)
{
    unsigned i;

    if (za == NULL || port >= UW2_PM_ZA_COUNT) {
        return -1;
    }
    for (i = 0; i < UW2_PM_BUILDINGS; i++) {
        if ((unsigned)za->rec[port][i * 2u] == (map_x & 0xFFu) &&
            (unsigned)za->rec[port][i * 2u + 1u] == (map_y & 0xFFu)) {
            return (int)i;
        }
    }
    return -1;
}

const char *uw2_portmap_building_name(unsigned building)
{
    static const char *const names[UW2_PM_BUILDINGS] = {
        "Market", "Pub", "Shipyard", "Harbor", "Lodge", "Palace",
        "Guild", "Collector", "Bank", "Item Shop", "Church", "House of Fortune"
    };

    return (building < UW2_PM_BUILDINGS) ? names[building] : "?";
}

/* Schedule from the dispatcher's stubs `0x1B330` (table `0x1B372`, see
 * `notes/findings/port-screen.md` §13). All 12 rows matched the research. */
int uw2_portmap_building_open(unsigned building, unsigned tick)
{
    tick &= 0x7Fu;
    switch (building) {
    case 3u:
    case 4u:
    case 7u:
        return 1;                                        /* 24 hours */
    case 1u:
        return (tick < 0x0Cu || tick >= 0x18u) ? 1 : 0;   /* 8:00-4:00 */
    case 9u:
        return ((tick >= 0x06u && tick < 0x09u) ||
                (tick >= 0x18u && tick < 0x3Cu)) ? 1 : 0;
    case 10u:
        return (tick >= 0x0Cu) ? 1 : 0;                   /* 4:00-24:00 */
    case 11u:
        return (tick >= 0x30u) ? 1 : 0;                   /* 16:00-24:00 */
    default:
        return (tick >= 0x0Cu && tick < 0x3Cu) ? 1 : 0;   /* 4:00-20:00 */
    }
}

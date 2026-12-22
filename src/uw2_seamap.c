/* uw2_seamap.c - world map (3×3 block window builder) and Chart. No SDL.
 * Report — notes/findings/port-screen.md §40. */
#include "uw2_seamap.h"

#include <string.h>

static unsigned sm_rd16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

unsigned uw2_sm_climate(unsigned block_row)
{
    /* `0x221E0`..`0x22201` and `0x22F6D`..`0x22F8A`: blocks 0 and 44 → 0x10,
     * 14..30 → 0, otherwise 8. */
    if (block_row == 0u || block_row == UW2_SM_PART_ROWS - 1u) {
        return 0x10u;
    }
    if (block_row >= 14u && block_row <= 30u) {
        return 0u;
    }
    return 8u;
}

int uw2_sm_template(const uint8_t *tmpl_ds, size_t tmpl_size, unsigned n,
                    uint8_t out[UW2_SM_TEMPLATE_BYTES])
{
    const size_t off = (size_t)n * UW2_SM_TEMPLATE_BYTES;

    if (tmpl_ds == NULL || out == NULL || n >= UW2_SM_TEMPLATES ||
        off + UW2_SM_TEMPLATE_BYTES > tmpl_size) {
        return 0;
    }
    memcpy(out, tmpl_ds + off, UW2_SM_TEMPLATE_BYTES);
    return 1;
}

int uw2_sm_block(const uint8_t *part, size_t part_size, unsigned block_index,
                 const uint8_t *tmpl_ds, size_t tmpl_size,
                 uint8_t out[UW2_SM_TEMPLATE_BYTES])
{
    size_t cur;
    unsigned header;
    unsigned value;
    unsigned n;

    if (part == NULL || out == NULL || block_index >= UW2_SM_BLOCK_RECS) {
        return 0;
    }
    if ((size_t)block_index * 2u + 2u > part_size ||
        (size_t)block_index * 2u + 2u > UW2_SM_BLOCK_TABLE) {
        return 0;
    }
    cur = (size_t)UW2_SM_BLOCK_TABLE +
          sm_rd16(part + (size_t)block_index * 2u);
    if (cur >= part_size) {
        return 0;
    }
    header = part[cur++];
    value = header & 0x7fu;
    if (value < UW2_SM_TEMPLATE_BASE) {
        return 0;                 /* `0x22D0A`: header < 0x78 — block skipped */
    }
    n = value - UW2_SM_TEMPLATE_BASE;
    if (n >= UW2_SM_TEMPLATES ||
        !uw2_sm_template(tmpl_ds, tmpl_size, n, out)) {
        return 0;
    }
    if ((header & 0x80u) == 0u) {
        const uint8_t *mask;

        /* `0x22D3C`..`0x22D5C`: mask 18 B, then replacement bytes (high bit —
         * first big tile). */
        if (cur + 18u > part_size) {
            return 0;
        }
        mask = part + cur;
        cur += 18u;
        for (unsigned idx = 0; idx < UW2_SM_TEMPLATE_BYTES; idx++) {
            if ((mask[idx >> 3] & (unsigned)(0x80u >> (idx & 7u))) != 0u) {
                if (cur >= part_size) {
                    return 0;
                }
                out[idx] = part[cur++];
            }
        }
    }
    return 1;
}

int uw2_sm_read_large(const uint8_t *part, size_t part_size, unsigned top_row,
                      unsigned top_col, const uint8_t *tmpl_ds,
                      size_t tmpl_size, uint8_t out[UW2_SM_LARGE_N])
{
    uint8_t block[UW2_SM_TEMPLATE_BYTES];

    if (part == NULL || tmpl_ds == NULL || out == NULL ||
        top_row + 2u >= UW2_SM_PART_ROWS || top_col + 2u >= UW2_SM_PART_COLS) {
        return 0;
    }
    memset(out, 0, UW2_SM_LARGE_N);
    for (unsigned br = 0; br < 3u; br++) {
        for (unsigned bc = 0; bc < 3u; bc++) {
            const unsigned index =
                (top_row + br) * UW2_SM_PART_COLS + (top_col + bc);

            if (!uw2_sm_block(part, part_size, index, tmpl_ds, tmpl_size,
                              block)) {
                continue;         /* skip: cells remain zero */
            }
            for (unsigned r = 0; r < UW2_SM_LARGE_TILES; r++) {
                uint8_t *dst = out + (size_t)(br * UW2_SM_LARGE_TILES + r) *
                                         UW2_SM_LARGE_STRIDE +
                               (size_t)bc * UW2_SM_LARGE_TILES;

                memcpy(dst, block + r * UW2_SM_LARGE_TILES,
                       UW2_SM_LARGE_TILES);
            }
        }
    }
    return 1;
}

void uw2_sm_place(const uint8_t *large, const uint8_t *tiles,
                  size_t tiles_size, uint8_t view[UW2_SM_VIEW_SIZE])
{
    static const unsigned bits[4] = { 8u, 4u, 2u, 1u };

    if (large == NULL || view == NULL) {
        return;
    }
    memset(view, 0, UW2_SM_VIEW_SIZE);
    for (unsigned lr = 0; lr < UW2_SM_LARGE_STRIDE; lr++) {
        for (unsigned lc = 0; lc < UW2_SM_LARGE_STRIDE; lc++) {
            const unsigned t = large[(size_t)lr * UW2_SM_LARGE_STRIDE + lc];

            for (unsigned q = 0; q < 4u; q++) {
                const unsigned tr = q >> 1;
                const unsigned tc = q & 1u;
                uint8_t v = 0;

                if (t < 0x10u) {
                    /* `0x22E83`..`0x22ECD`: bits 8/4/2/1 = TL/TR/BL/BR. */
                    v = (t & bits[q]) != 0u ? 0x41u : 0u;
                } else if (tiles != NULL) {
                    const size_t o = (size_t)t * 4u + q;

                    /* `0x22E2D`: only tiles ≥ 0x34, otherwise 0. */
                    if (o < tiles_size) {
                        v = tiles[o];
                        /* In DATA1.018, 136/138/254/255 occur — these are not
                         * indices of the 16x16 sheet but "no tile" (research:
                         * readLargeTiles -> 0). Without this, holes/foreign numbers
                         * remain in the window. */
                        if (v < 0x34u || v > 0x80u) {
                            v = 0;
                        }
                    }
                }
                view[(size_t)(lr * 2u + tr) * UW2_SM_VIEW_STRIDE +
                     (size_t)(lc * 2u + tc)] = v;
            }
        }
    }
}

void uw2_sm_coast(uint8_t view[UW2_SM_VIEW_SIZE], const uint8_t *coast,
                  size_t coast_size, unsigned top_block_row)
{
    static const unsigned bit[3][3] = {
        /* dr = row−1, row, row+1; dc = column−1, column, column+1.
         * Layout 0x222C1..0x22317 (and research): UL 0x80, L 0x40, DL 0x20,
         * D 0x10, DR 0x08, R 0x04, UR 0x02, U 0x01. */
        { 0x80u, 0x01u, 0x02u },
        { 0x40u, 0x00u, 0x04u },
        { 0x20u, 0x10u, 0x08u }
    };
    uint8_t land[UW2_SM_WINDOW_TILES * UW2_SM_WINDOW_TILES];
    const unsigned n = UW2_SM_WINDOW_TILES;

    if (view == NULL) {
        return;
    }
    if (coast == NULL) {
        coast_size = 0;
    }
    /* Land bits — from the DECOMPOSED map (tile ≥ 0x29), before coast edits. */
    for (unsigned r = 0; r < n; r++) {
        for (unsigned c = 0; c < n; c++) {
            land[(size_t)r * n + c] =
                (view[(size_t)r * UW2_SM_VIEW_STRIDE + c] >= 0x29u) ? 1u : 0u;
        }
    }
    for (unsigned r = 0; r < n; r++) {
        const unsigned climate = uw2_sm_climate(top_block_row + r / 24u);

        for (unsigned c = 0; c < n; c++) {
            const size_t at = (size_t)r * UW2_SM_VIEW_STRIDE + c;
            unsigned sig = 0;
            unsigned v;
            unsigned idx;
            int beside;

            if (view[at] >= 0x59u) {
                continue;         /* `0x2231E`: desert and above — do not touch */
            }
            for (unsigned dr = 0; dr < 3u; dr++) {
                for (unsigned dc = 0; dc < 3u; dc++) {
                    unsigned rr;
                    unsigned cc;

                    if (dr == 1u && dc == 1u) {
                        continue;
                    }
                    /* window edge — by repeating the nearest cell inside the window */
                    rr = (r + dr == 0u) ? 0u
                                        : ((r + dr - 1u >= n) ? n - 1u : r + dr - 1u);
                    cc = (c + dc == 0u) ? 0u
                                        : ((c + dc - 1u >= n) ? n - 1u : c + dc - 1u);
                    if (land[(size_t)rr * n + cc] != 0u) {
                        sig |= bit[dr][dc];
                    }
                }
            }
            /* +0x100 — for sea (`0x22337`: cmp [bx],1; sbb; and 0x100). */
            idx = sig | (land[(size_t)r * n + c] != 0u ? 0u : 0x100u);
            v = (size_t)idx < coast_size ? coast[idx] : 0u;
            beside = (r > 0u && view[at - UW2_SM_VIEW_STRIDE] == 0x59u) ||
                     (c > 0u && view[at - 1u] == 0x59u) ||
                     (c + 1u < n && view[at + 1u] == 0x59u) ||
                     (r + 1u < n && view[at + UW2_SM_VIEW_STRIDE] == 0x59u);
            view[at] = (v == 0u) ? 0u
                                 : (uint8_t)(v + (beside ? 0x18u : climate));
        }
    }
}

int uw2_sm_lookup(const uint8_t *hash, size_t hash_size, unsigned table_off,
                  unsigned x, unsigned y, const uint8_t *recs,
                  size_t recs_size, unsigned rec_size, unsigned n)
{
    unsigned s;

    if (hash == NULL || recs == NULL || rec_size < 4u || n == 0u) {
        return -1;
    }
    /* `0x22BE0`: (X + Y) % 255; `0x22C32`: +0x13 modulo 255 up to 0xFF. */
    s = (x + y) % UW2_SM_HASH_MOD;
    for (unsigned k = 0; k < UW2_SM_HASH_MOD; k++) {
        unsigned id;

        if ((size_t)table_off + s >= hash_size) {
            return -1;
        }
        id = hash[table_off + s];
        if (id == 0xFFu) {
            return -1;
        }
        if (id < n) {
            const size_t ro = (size_t)id * rec_size;

            if (ro + 4u <= recs_size && sm_rd16(recs + ro) == x &&
                sm_rd16(recs + ro + 2u) == y) {
                return (int)id;
            }
        }
        s = (s + UW2_SM_HASH_STEP) % UW2_SM_HASH_MOD;
    }
    return -1;
}

void uw2_sm_fixed(uint8_t view[UW2_SM_VIEW_SIZE], const uint8_t *large,
                  const uint8_t *tiles, size_t tiles_size, const uint8_t *hash,
                  size_t hash_size, const uint8_t *ports, size_t ports_size,
                  const uint8_t *disc, size_t disc_size, unsigned part_no,
                  unsigned top_row, unsigned top_col)
{
    const unsigned wx = 24u * (30u * part_no + top_col);
    const unsigned wy = 24u * top_row;

    if (view == NULL || large == NULL || tiles == NULL) {
        return;
    }
    for (unsigned lr = 0; lr < UW2_SM_LARGE_STRIDE; lr++) {
        const unsigned block_row = top_row + lr / UW2_SM_LARGE_TILES;

        for (unsigned lc = 0; lc < UW2_SM_LARGE_STRIDE; lc++) {
            const unsigned t = large[(size_t)lr * UW2_SM_LARGE_STRIDE + lc];
            const size_t at = (size_t)(lr * 2u) * UW2_SM_VIEW_STRIDE +
                              (size_t)(lc * 2u);
            const unsigned x = 2u * lc + wx;
            const unsigned y = 2u * lr + wy;

            if (t < 0x10u) {
                continue;         /* 0x22FAB: small ones — already decomposed/coast */
            }
            if (t == 0x11u) {
                /* village: 0x2302A; noticed (+6 & 0x40) — leave as is */
                const int id = uw2_sm_lookup(hash, hash_size, UW2_SM_HASH_DISC,
                                             x, y, disc, disc_size,
                                             UW2_SM_DISC_SIZE, UW2_SM_DISC_RECS);
                const int sighted =
                    id >= 0 && (size_t)id * UW2_SM_DISC_SIZE + 7u <= disc_size &&
                    (disc[(size_t)id * UW2_SM_DISC_SIZE + UW2_SM_DISC_FLAGS] &
                     UW2_SM_DISC_SIGHTED) != 0u;

                if (sighted) {
                    continue;
                }
                {
                    uint8_t v = (lc > 0u && view[at - 1u] == 0x59u)
                                    ? 0x59u
                                    : (uint8_t)(0x41u +
                                                uw2_sm_climate(block_row));

                    view[at] = v;
                    view[at + 1u] = v;
                    view[at + UW2_SM_VIEW_STRIDE] = v;
                    view[at + UW2_SM_VIEW_STRIDE + 1u] = v;
                }
            } else if (t == 0x10u || t == 0x12u) {
                /* port: 0x23001..0x23028; known (+0x13 & 0x10) — leave */
                const int id = uw2_sm_lookup(hash, hash_size, 0u, x, y, ports,
                                             ports_size, UW2_SM_PORT_SIZE,
                                             UW2_SM_PORT_RECS);
                const int known =
                    id >= 0 && (size_t)id * UW2_SM_PORT_SIZE + 0x14u <= ports_size &&
                    (ports[(size_t)id * UW2_SM_PORT_SIZE + UW2_SM_PORT_FLAGS] &
                     UW2_SM_PORT_KNOWN) != 0u;

                if (known) {
                    continue;
                }
                {
                    uint8_t v = (lc > 0u && view[at - 1u] == 0x59u)
                                    ? 0x59u
                                    : (uint8_t)(0x41u +
                                                uw2_sm_climate(block_row));

                    view[at] = v;
                    view[at + 1u] = v;
                    view[at + UW2_SM_VIEW_STRIDE] = v;
                    view[at + UW2_SM_VIEW_STRIDE + 1u] = v;
                }
            } else {
                /* big ≥ 0x13: 4 tiles as in the table (`0x22FB9`..) */
                const size_t o = (size_t)t * 4u;

                if (o + 4u <= tiles_size) {
                    uint8_t v0 = tiles[o];
                    uint8_t v1 = tiles[o + 1u];
                    uint8_t v2 = tiles[o + 2u];
                    uint8_t v3 = tiles[o + 3u];

                    if (v0 > 0x80u) { v0 = 0u; }
                    if (v1 > 0x80u) { v1 = 0u; }
                    if (v2 > 0x80u) { v2 = 0u; }
                    if (v3 > 0x80u) { v3 = 0u; }
                    view[at] = v0;
                    view[at + 1u] = v1;
                    view[at + UW2_SM_VIEW_STRIDE] = v2;
                    view[at + UW2_SM_VIEW_STRIDE + 1u] = v3;
                }
            }
        }
    }
}

int uw2_sm_build_window(const uint8_t *part, size_t part_size, unsigned part_no,
                        unsigned top_row, unsigned top_col,
                        const uint8_t *tmpl_ds, size_t tmpl_size,
                        const uint8_t *tiles, size_t tiles_size,
                        const uint8_t *coast, size_t coast_size,
                        const uint8_t *hash, size_t hash_size,
                        const uint8_t *ports, size_t ports_size,
                        const uint8_t *disc, size_t disc_size,
                        uint8_t view[UW2_SM_VIEW_SIZE])
{
    uint8_t large[UW2_SM_LARGE_N];

    if (!uw2_sm_read_large(part, part_size, top_row, top_col, tmpl_ds,
                           tmpl_size, large)) {
        return 0;
    }
    uw2_sm_place(large, tiles, tiles_size, view);
    uw2_sm_coast(view, coast, coast_size, top_row);
    uw2_sm_fixed(view, large, tiles, tiles_size, hash, hash_size, ports,
                 ports_size, disc, disc_size, part_no, top_row, top_col);
    return 1;
}

int uw2_sm_bit(const uint8_t *seen, size_t seen_size, unsigned row,
               unsigned col)
{
    const size_t at = (size_t)row * UW2_SM_CHART_ROW_BYTES + (size_t)(col >> 3);
    const uint8_t mask = (uint8_t)(0x80u >> (col & 7u));

    if (seen == NULL || at >= seen_size) {
        return 0;
    }
    return (seen[at] & mask) != 0u ? 1 : 0;
}

int uw2_sm_chart_open(const uint8_t *seen, size_t seen_size, unsigned row,
                      unsigned bm_col)
{
    for (unsigned dr = 0; dr < 2u; dr++) {
        for (unsigned dc = 0; dc < 2u; dc++) {
            if (uw2_sm_bit(seen, seen_size, row + dr, bm_col + dc)) {
                return 1;
            }
        }
    }
    return 0;
}

int uw2_sm_chart_cell(const uint8_t *seen, size_t seen_size, unsigned row,
                      unsigned col_raw, uw2_sm_cell_info *out)
{
    uw2_sm_cell_info ci;
    const unsigned col = col_raw % UW2_SM_CHART_COLS;

    memset(&ci, 0, sizeof ci);
    ci.row = row;
    ci.col = col;
    ci.part = 3u * (row / UW2_SM_PART_ROWS) + col / UW2_SM_PART_COLS;
    ci.block_row = row % UW2_SM_PART_ROWS;
    ci.block_col = col % UW2_SM_PART_COLS;
    ci.top_row = (ci.block_row == 0u)
                     ? 0u
                     : ((ci.block_row > UW2_SM_PART_ROWS - 2u)
                            ? UW2_SM_PART_ROWS - 3u
                            : ci.block_row - 1u);
    ci.top_col = (ci.block_col == 0u)
                     ? 0u
                     : ((ci.block_col > UW2_SM_PART_COLS - 2u)
                            ? UW2_SM_PART_COLS - 3u
                            : ci.block_col - 1u);
    ci.start_row = (ci.block_row == 0u)
                       ? 0u
                       : ((ci.block_row == UW2_SM_PART_ROWS - 1u) ? 48u : 24u);
    ci.start_col = (ci.block_col == 0u)
                       ? 0u
                       : ((ci.block_col == UW2_SM_PART_COLS - 1u) ? 48u : 24u);
    ci.charted = uw2_sm_bit(seen, seen_size, row, col);
    ci.drawable = (ci.part < UW2_SM_PARTS && row < UW2_SM_PART_ROWS) ? 1 : 0;
    if (out != NULL) {
        *out = ci;
    }
    return ci.charted;
}

unsigned uw2_sm_pick_step(unsigned cell, unsigned key, unsigned cols,
                          unsigned rows)
{
    unsigned col;
    unsigned row;

    if (cols == 0u || rows < 2u) {
        return cell;
    }
    col = cell % cols;
    row = cell / cols;
    switch (key) {
    case UW2_SM_PICK_KEY_RIGHT:
    case 0x36u:                   /* '6' */
        col = (col + 1u < cols) ? col + 1u : 0u;
        break;
    case UW2_SM_PICK_KEY_LEFT:
    case 0x34u:                   /* '4' */
        col = (col > 0u) ? col - 1u : cols - 1u;
        break;
    case UW2_SM_PICK_KEY_UP:
    case 0x38u:                   /* '8' */
        row = (row > 0u) ? row - 1u : rows - 2u;
        break;
    case UW2_SM_PICK_KEY_DOWN:
    case 0x32u:                   /* '2' */
        row = (row + 2u < rows) ? row + 1u : row - (rows - 2u);
        break;
    default:
        return cell;
    }
    return row * cols + col;
}

int uw2_sm_pick_mouse(int mx, int my, unsigned cols, unsigned rows,
                      unsigned *cell)
{
    int col;
    int row;

    if (cols == 0u || rows < 2u) {
        return 0;
    }
    /* `0x15787`: (mx − x0 − w) / w, x0 = 50, w = 6; division truncated toward 0. */
    col = (mx - (int)UW2_SM_CHART_X0 - (int)UW2_SM_CHART_CELL) /
          (int)UW2_SM_CHART_CELL;
    row = (my - (int)UW2_SM_CHART_Y0 - (int)UW2_SM_CHART_CELL) /
          (int)UW2_SM_CHART_CELL;
    if (col == -1) {
        col = (int)cols - 1;
    }
    /* valid: 0..cols-1 and 0..rows-2 (row 44 cannot be picked with the mouse) */
    if (col < 0 || (unsigned)col >= cols || row < 0 ||
        row >= (int)rows - 1) {
        return 0;
    }
    if (cell != NULL) {
        *cell = (unsigned)row * cols + (unsigned)col;
    }
    return 1;
}

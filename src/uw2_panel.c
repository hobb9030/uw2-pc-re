/* uw2_panel.c - dialog panel frame from DATA1.LZW tiles (f_0707B).
 *
 * Port of SEG0 f_0707B (image 0x707B) and tile readers 0x3D2/0x8A6 -> 0x2A7
 * (mode 0: byte by byte into four planes via 3C4h/3C5h). Tile source -
 * record 14 of file DATA1.LZW (buffer DS:0xE0A, load in SEG1 f_16D42).
 * Addresses, quotes, and evidence - notes/findings/dialog-layer.md §9.
 *
 * The original screen is a flat byte array of 640x400 palette indices: byte
 * (bx, by) is addressed as by*80 + bx (loc_0012E: `di = 80*(y+40) + x`, a line
 * of 640 pixels = 80 bytes). Here it is the same, except the byte is expanded to 8 pixels:
 * pixel (bx*8 + i, by) = bit (7 - i) of the plane.
 */
#include "uw2_panel.h"

#include <string.h>

/* ------------------------------------------------------------------ tiles */

uint8_t uw2_panel_tile_pixel(const uint8_t tile[UW2_PANEL_TILE],
                             unsigned px, unsigned py)
{
    uint8_t color = 0u;
    unsigned plane;

    if (px >= UW2_PANEL_TILE_W || py >= UW2_PANEL_TILE_H) {
        return 0u;
    }
    /* Planes are consecutive: row py occupies bytes py*4 .. py*4+3. */
    for (plane = 0u; plane < 4u; plane++) {
        const uint8_t bits = tile[py * 4u + plane];

        if ((bits & (uint8_t)(0x80u >> px)) != 0u) {
            color = (uint8_t)(color | (uint8_t)(1u << plane));
        }
    }
    return color;
}

int uw2_panel_load(const uint8_t *record, size_t size, unsigned style,
                   uw2_panel_tiles *out, uw2_err *err)
{
    size_t base;
    size_t need;
    unsigned i;

    if (record == NULL || out == NULL) {
        uw2_err_set(err, "panel tiles: no buffer");
        return 0;
    }
    if (style > UW2_PANEL_STYLE_MAX) {
        uw2_err_set(err, "panel tiles: style %u not parsed (0 and 1 exist)", style);
        return 0;
    }
    /* Style edges are read from 0x2CA0 + style*0x80; the farthest bytes are the bottom
     * of the last edge: 0x2CA0 + style*0x80 + 0x60 + 0x20. */
    base = (size_t)UW2_PANEL_OFS_EDGE + (size_t)style * UW2_PANEL_STYLE_STRIDE;
    need = base + 4u * UW2_PANEL_EDGE_STRIDE;
    if (size < need) {
        uw2_err_set(err, "panel tiles: record %lu B, need %lu B (style %u)",
                    (unsigned long)size, (unsigned long)need, style);
        return 0;
    }
    memset(out, 0, sizeof(*out));
    out->style = (uint8_t)style;
    memcpy(out->corner[0], record + UW2_PANEL_OFS_TL, UW2_PANEL_TILE);
    memcpy(out->corner[1], record + UW2_PANEL_OFS_TR, UW2_PANEL_TILE);
    memcpy(out->corner[2], record + UW2_PANEL_OFS_BL, UW2_PANEL_TILE);
    memcpy(out->corner[3], record + UW2_PANEL_OFS_BR, UW2_PANEL_TILE);
    for (i = 0u; i < 4u; i++) {
        memcpy(out->edge[i], record + base + (size_t)i * UW2_PANEL_EDGE_STRIDE,
               UW2_PANEL_TILE);
    }
    return 1;
}

/* --------------------------------------------------------------- drawing */

int uw2_panel_fits(const uw2_dlg_rect *box)
{
    if (box == NULL) {
        return 0;
    }
    /* loc_0012E: x <= 4Fh, w != 0, x + w <= 50h (no overflow),
     *            y <= 18Fh, h != 0, y + h <= 190h. */
    if (box->x > 0x4Fu || box->w == 0u) {
        return 0;
    }
    if ((unsigned)box->x + (unsigned)box->w > (unsigned)UW2_PANEL_COLS) {
        return 0;
    }
    if (box->y > 0x18Fu || box->h == 0u) {
        return 0;
    }
    if ((unsigned)box->y + (unsigned)box->h > (unsigned)UW2_PANEL_ROWS) {
        return 0;
    }
    return 1;
}

static void put_pixel(uint8_t *canvas, int cw, int ch, int x, int y, uint8_t color)
{
    if (x < 0 || y < 0 || x >= cw || y >= ch) {
        return;
    }
    canvas[(size_t)y * (size_t)cw + (size_t)x] = color;
}

/* Steps 1,3,7,9: one 8x8 tile in byte column bx, row by. */
static void draw_corner(uint8_t *canvas, int cw, int ch,
                        const uint8_t tile[UW2_PANEL_TILE], unsigned bx, unsigned by)
{
    unsigned i;
    unsigned j;

    for (j = 0u; j < UW2_PANEL_TILE_H; j++) {
        for (i = 0u; i < UW2_PANEL_TILE_W; i++) {
            put_pixel(canvas, cw, ch, (int)(bx * 8u + i), (int)(by + j),
                      uw2_panel_tile_pixel(tile, i, j));
        }
    }
}

/* Steps 2,4,6,8: edge-"wallpaper". Source - 32 B (8 rows x 8 px), repeated
 * across the width (loc_008A6: `pop si` inside the column loop) and every 8 rows
 * (`add si,4` per row, `mov si,[bp+0Eh]` at the boundary); the start is shifted by
 * (by & 7) rows - exactly `mov si, base + 4*(by & 7)`. */
static void draw_edge(uint8_t *canvas, int cw, int ch,
                      const uint8_t tile[UW2_PANEL_TILE],
                      unsigned bx, unsigned by, unsigned cols, unsigned rows)
{
    unsigned i;
    unsigned j;
    unsigned k;

    for (j = 0u; j < rows; j++) {
        const unsigned src_row = (by + j) & 7u;

        for (i = 0u; i < cols; i++) {
            for (k = 0u; k < UW2_PANEL_TILE_W; k++) {
                put_pixel(canvas, cw, ch, (int)((bx + i) * 8u + k), (int)(by + j),
                          uw2_panel_tile_pixel(tile, k, src_row));
            }
        }
    }
}

/* Step 5: fill the field with color 7 - SEG0 0x00906 (x, y, w, h, color). */
static void fill_box(uint8_t *canvas, int cw, int ch,
                     unsigned bx, unsigned by, unsigned cols, unsigned rows)
{
    unsigned i;
    unsigned j;

    for (j = 0u; j < rows; j++) {
        for (i = 0u; i < cols; i++) {
            unsigned k;

            for (k = 0u; k < UW2_PANEL_TILE_W; k++) {
                put_pixel(canvas, cw, ch, (int)((bx + i) * 8u + k), (int)(by + j),
                          (uint8_t)UW2_PANEL_FILL_COLOR);
            }
        }
    }
}

int uw2_panel_draw(uint8_t *canvas, int canvas_w, int canvas_h,
                   const uw2_panel_tiles *tiles, const uw2_dlg_rect *box)
{
    unsigned x;
    unsigned y;
    unsigned w;
    unsigned h;

    if (canvas == NULL || tiles == NULL || !uw2_panel_fits(box)) {
        return 0;
    }
    if (box->w < 2u || box->h < 16u) {
        return 0;   /* degenerate rectangle: see uw2_panel.h header */
    }
    x = box->x;
    y = box->y;
    w = box->w;
    h = box->h;

    draw_corner(canvas, canvas_w, canvas_h, tiles->corner[0], x, y);            /* 1 */
    draw_edge(canvas, canvas_w, canvas_h, tiles->edge[UW2_PANEL_EDGE_TOP],      /* 2 */
              x + 1u, y, w - 2u, 8u);
    draw_corner(canvas, canvas_w, canvas_h, tiles->corner[1], x + w - 1u, y);   /* 3 */
    draw_edge(canvas, canvas_w, canvas_h, tiles->edge[UW2_PANEL_EDGE_LEFT],     /* 4 */
              x, y + 8u, 1u, h - 16u);
    fill_box(canvas, canvas_w, canvas_h, x + 1u, y + 8u, w - 2u, h - 16u);      /* 5 */
    draw_edge(canvas, canvas_w, canvas_h, tiles->edge[UW2_PANEL_EDGE_RIGHT],    /* 6 */
              x + w - 1u, y + 8u, 1u, h - 16u);
    draw_corner(canvas, canvas_w, canvas_h, tiles->corner[2], x, y + h - 8u);   /* 7 */
    draw_edge(canvas, canvas_w, canvas_h, tiles->edge[UW2_PANEL_EDGE_BOTTOM],   /* 8 */
              x + 1u, y + h - 8u, w - 2u, 8u);
    draw_corner(canvas, canvas_w, canvas_h, tiles->corner[3],                   /* 9 */
                x + w - 1u, y + h - 8u);
    return 1;
}

void uw2_panel_text_bounds(const uw2_dlg_rect *box, uint16_t *left,
                           uint16_t *right, uint16_t *top)
{
    if (box == NULL) {
        return;
    }
    /* f_0707B: mov [87F8h], bx (=x+1); ax = x+w; mov [87FAh], ax-2;
     *          dx = di+8 (=y+8), ax = [87F8h] -> loc_044CE(ax, dx). */
    if (left != NULL) {
        *left = (uint16_t)(box->x + 1u);
    }
    if (right != NULL) {
        *right = (uint16_t)(box->x + box->w - 2u);
    }
    if (top != NULL) {
        *top = (uint16_t)(box->y + 8u);
    }
}

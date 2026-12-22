/* uw2_duelart.c — duel pictures (see uw2_duelart.h). */
#include "uw2_duelart.h"

static uint32_t duelart_be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

int uw2_duelart_frame_at(const uint8_t *member, size_t member_size,
                         unsigned index, uw2_duelart_frame *out)
{
    uint32_t first;
    uint32_t offset;
    uint32_t bytes;
    unsigned count;

    if (member == NULL || out == NULL || member_size < 8u) {
        return 0;
    }
    first = duelart_be32(member + 4u);
    if (first < 8u || (first % 8u) != 0u) {
        return 0;
    }
    count = first / 8u;
    if (index >= count) {
        return 0;
    }
    {
        const uint8_t *e = member + (size_t)index * 8u;

        out->x = e[0];
        out->y = e[1];
        out->w = e[2];
        out->h = e[3];
        offset = duelart_be32(e + 4u);
    }
    if (out->w <= 0 || out->h <= 0) {
        return 0;
    }
    bytes = (uint32_t)out->w * (uint32_t)out->h * 4u;
    if (offset > member_size || member_size - offset < bytes) {
        return 0;
    }
    out->pixels = member + offset;
    out->size = bytes;
    return 1;
}

void uw2_duelart_blit_cells(uint8_t *canvas, int canvas_w, int canvas_h,
                            const uint8_t *src, int src_cells, int rows,
                            int src_first_cell, int cell_count,
                            int dst_x, int dst_y,
                            int clip_x, int clip_y, int clip_w, int clip_h)
{
    int x0 = clip_x;
    int y0 = clip_y;
    int x1 = clip_x + clip_w;
    int y1 = clip_y + clip_h;

    if (canvas == NULL || src == NULL || canvas_w <= 0 || canvas_h <= 0 ||
        src_cells <= 0 || rows <= 0 || cell_count <= 0 ||
        src_first_cell < 0 || src_first_cell + cell_count > src_cells) {
        return;
    }
    if (x0 < 0) {
        x0 = 0;
    }
    if (y0 < 0) {
        y0 = 0;
    }
    if (x1 > canvas_w) {
        x1 = canvas_w;
    }
    if (y1 > canvas_h) {
        y1 = canvas_h;
    }
    if (x0 >= x1 || y0 >= y1) {
        return;
    }
    for (int row = 0; row < rows; row++) {
        const int py = dst_y + row;

        if (py < y0 || py >= y1) {
            continue;
        }
        for (int ci = 0; ci < cell_count; ci++) {
            const uint8_t *cell = src +
                ((size_t)row * (size_t)src_cells +
                 (size_t)(src_first_cell + ci)) * 4u;
            const int px0 = dst_x + ci * 8;

            if (px0 + 8 <= x0 || px0 >= x1) {
                continue;
            }
            for (int bit = 0; bit < 8; bit++) {
                const int px = px0 + bit;
                const uint8_t mask_bit = (uint8_t)(0x80u >> bit);
                uint8_t color;

                if (px < x0 || px >= x1) {
                    continue;
                }
                color = (uint8_t)(((cell[0] & mask_bit) != 0u ? 1u : 0u) |
                                  ((cell[1] & mask_bit) != 0u ? 2u : 0u) |
                                  ((cell[2] & mask_bit) != 0u ? 4u : 0u));
                if ((cell[3] & mask_bit) != 0u) {
                    canvas[(size_t)py * (size_t)canvas_w + (size_t)px] |= color;
                } else {
                    canvas[(size_t)py * (size_t)canvas_w + (size_t)px] = color;
                }
            }
        }
    }
}

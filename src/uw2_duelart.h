/* uw2_duelart.h — duel graphics: 4-byte 8×8 cells and fencer frames.
 *
 * Format from `dueling.md` §The fight: each 8-pixel-wide cell
 * occupies 4 bytes — three color planes (bits 0,1,2) and a mask. If the mask
 * bit is set, the color is OR-ed with the background, otherwise the color replaces it.
 * Archive member IAP<N>.LZW / IAE1.LZW — a table of 8-byte records: x (in cells),
 * y (in rows), width (in cells), height (in rows), big-endian
 * data offset; frame count = first offset / 8.
 */
#ifndef UW2_DUELART_H_INCLUDED
#define UW2_DUELART_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

typedef struct {
    int x;
    int y;
    int w;
    int h;
    const uint8_t *pixels;
    size_t size;
} uw2_duelart_frame;

/* Parse a frame record from the fencer archive member. */
int uw2_duelart_frame_at(const uint8_t *member, size_t member_size,
                         unsigned index, uw2_duelart_frame *out);

/* Draw a rectangle of cells into the indexed canvas with OR/replace masking.
 * src_cells — width of the source strip in cells, rows — height in rows;
 * cell_count cells are taken starting at src_first_cell. */
void uw2_duelart_blit_cells(uint8_t *canvas, int canvas_w, int canvas_h,
                            const uint8_t *src, int src_cells, int rows,
                            int src_first_cell, int cell_count,
                            int dst_x, int dst_y,
                            int clip_x, int clip_y, int clip_w, int clip_h);

#endif /* UW2_DUELART_H_INCLUDED */

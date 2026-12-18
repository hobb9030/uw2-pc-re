/* uw2_img.h - UW2 frames: image sets GRAPH.DAT / GRAPH2.DAT (C11).
 *
 * The format is taken from the reference SomeFormats2/.../resource_tools/images.py and verified
 * against uw2_orig/GRAPH*.DAT (65 + 2 frames):
 *   * big-endian table of 4-byte offsets, its first value = the table length;
 *   * frame: le16 width (high bit is a flag), le16 height, 8 le16 of the word dictionary,
 *     then per-scanline commands packing 4 planes, 4 pixels per byte.
 * Port vs. reference check - tools/imgcheck.py.
 */
#ifndef UW2_IMG_H
#define UW2_IMG_H

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"

typedef struct {
    int width;
    int height;
    uint8_t *pixels;    /* indices 0..15, width*height */
} uw2_frame;

typedef struct {
    uint32_t begin;
    uint32_t end;
} uw2_slice;

void uw2_frame_free(uw2_frame *frame);

/* Frame bounds in the set (the array is allocated; free with free()). */
int uw2_image_slices(const uint8_t *data, size_t size, uw2_slice **out, size_t *count,
                     uw2_err *err);

int uw2_decode_frame(const uint8_t *data, size_t size, uw2_frame *out, uw2_err *err);
int uw2_export_frame(const uint8_t *data, size_t size, int index, uw2_frame *out,
                     uw2_err *err);

#endif /* UW2_IMG_H */

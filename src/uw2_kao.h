/* uw2_kao.h - portraits from KAO.LZW in C11, without SDL.
 *
 * The format was analyzed in session 5 (notes/findings/kao-format.md §6-7). Archive
 * records are ready-made pictures at 3 bits per pixel (8 colors):
 *
 *   records in the archive  270: 128 of 1920 B and 142 of 864 B
 *   1920 B = 64 x 80       (in code: `call 0x55E` with CX=8, row 0x50 -> 80 rows)
 *   864 B  = 48 x 48       (in code: `call 0x55E` with CX=6, row 0x30 -> 48 rows)
 *
 * The layout is THREE PLANES, INTERLEAVED BY BYTE, not by row:
 * the output routine `0x44D` does three `movsb` for EACH screen byte,
 * setting the plane mask before each (`out 3C4h/2` = 1, 2, 4) and rolling back `di`
 * (`dec di`) between the first two; after the third `di` stays advanced.
 * So three consecutive source bytes are planes 0,1,2 of the same screen
 * location, the high bit of a byte = left pixel (as in EGA/VGA planar).
 *
 * Evidence — with commands (all in notes/findings/kao-format.md §6):
 *   & $PY tools/vmdump.py --start 0x44d --end 0x55e     # output: 3 movsb per byte
 *   & $PY tools/vmdump.py --start 0x79fe --end 0x7b20   # read record + CX/rows
 *   & work\port\kaodump.exe --file uw2_orig\KAO.LZW --list
 *
 * The portrait palette is not stored in the archive itself (indices 0..7); the port shows them
 * on a grayscale ramp until the palette is found — see kao-format.md §7.
 */
#ifndef UW2_KAO_H
#define UW2_KAO_H

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"

#define UW2_KAO_WIDE_BYTES 1920     /* "large" portrait record */
#define UW2_KAO_WIDE_W 64
#define UW2_KAO_WIDE_H 80
#define UW2_KAO_SMALL_BYTES 864     /* "small" portrait record  */
#define UW2_KAO_SMALL_W 48
#define UW2_KAO_SMALL_H 48
#define UW2_KAO_COLORS 8            /* 3 bits per pixel */

/* Record size -> image dimensions. 0 - size is not from this format. */
int uw2_kao_geometry(size_t bytes, int *w, int *h);

/* Parse the record into indices 0..7 (w*h bytes, one per pixel).
 * out must be at least w*h bytes; w/h - from uw2_kao_geometry. */
int uw2_kao_decode(const uint8_t *record, size_t bytes, uint8_t *out,
                   int *out_w, int *out_h, uw2_err *err);

/* ------------------------------------------------------------------ */
/* Archive tail: composite portraits.                                   */
/* ------------------------------------------------------------------ */
/* After the last archive record (file 0x49F01) come 7 blocks of 0x60C0 —
 * one per nation. The portrait is assembled from FIVE parts of the block; the part number in
 * each zone is selected by field bits (notes/findings/kao-format.md §6.3, §8):
 *
 *   part  dest  size  field bits  zone   how
 *     1      0    792  (f>>0)&7   6336  read
 *     2    792   1128  (f>>3)&7   9024  read
 *     3    504    432  (f>>8)&7   3456  OR into buffer
 *     4    696    576  (f>>6)&3   2304  OR into buffer
 *     5   1080    456  (f>>11)&7  3648  OR into buffer
 *   Σ zones = 24768 = 0x60C0 (matches exactly).
 *
 * The result is 1920 B, that is, the same format as an archive record (64x80):
 * it must be parsed through uw2_kao_decode. */
#define UW2_KAO_TAIL_OFFSET 0x49F01u    /* file offset of the tail */
#define UW2_KAO_NATION_BYTES 0x60C0u
#define UW2_KAO_NATION_COUNT 7
#define UW2_KAO_FIELD_MASK 0x3FFFu      /* 14 bits of the field are used */

/* Assemble the portrait from the nation block (UW2_KAO_NATION_BYTES bytes) into the buffer
 * UW2_KAO_WIDE_BYTES. field — that same part-selection field. */
void uw2_kao_compose(const uint8_t *nation_block, unsigned field,
                     uint8_t out[UW2_KAO_WIDE_BYTES]);

#endif /* UW2_KAO_H */

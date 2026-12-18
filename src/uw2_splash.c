/* uw2_splash.c - UW2 intro screens (OPGRAPH.LZW). See uw2_splash.h. */

#include "uw2_splash.h"

#include <stdlib.h>
#include <string.h>

#include "uw2_arch.h"
#include "uw2_img.h"

static void item_free(uw2_splash_item *it)
{
    free(it->index);
    it->index = NULL;
    it->width = 0;
    it->height = 0;
}

void uw2_splash_free(uw2_splash_playlist *pl)
{
    if (pl == NULL) {
        return;
    }
    for (size_t i = 0; i < pl->count; ++i) {
        item_free(&pl->items[i]);
    }
    pl->count = 0;
}

int uw2_splash_load(const uint8_t *data, size_t size, uw2_splash_playlist *out,
                    uw2_err *err)
{
    uw2_archive archive;
    uw2_buf record;
    int rc = 0;

    if (data == NULL || out == NULL) {
        uw2_err_set(err, "uw2_splash_load: empty arguments");
        return 0;
    }
    memset(out, 0, sizeof(*out));
    memset(&archive, 0, sizeof(archive));
    memset(&record, 0, sizeof(record));

    if (!uw2_archive_open(data, size, &archive, err)) {
        return 0;
    }
    for (size_t r = 0; r < archive.count && out->count < UW2_SPLASH_MAX_ITEMS; ++r) {
        uw2_slice *slices = NULL;
        size_t slice_count = 0;

        record.size = 0;
        if (!uw2_archive_extract(data, size, &archive, (int)r, &record, err)) {
            rc = 0;
            goto done;
        }
        if (!uw2_image_slices(record.data, record.size, &slices, &slice_count, err)) {
            /* Not every record is a set of frames (OPGRAPH also has utility ones). */
            uw2_err_set(err, "");
            continue;
        }
        for (size_t f = 0; f < slice_count && out->count < UW2_SPLASH_MAX_ITEMS; ++f) {
            uw2_frame frame;
            const uint32_t begin = slices[f].begin;
            const uint32_t end = slices[f].end;

            memset(&frame, 0, sizeof(frame));
            if (begin >= end || end > record.size) {
                continue;
            }
            if (!uw2_decode_frame(record.data + begin, end - begin, &frame, err)) {
                rc = 0;
                free(slices);
                goto done;
            }
            if (frame.width <= 0 || frame.height <= 0 || frame.pixels == NULL) {
                uw2_frame_free(&frame);
                continue;
            }
            out->items[out->count].width = frame.width;
            out->items[out->count].height = frame.height;
            out->items[out->count].record = (int)r;
            out->items[out->count].frame = (int)f;
            out->items[out->count].index = frame.pixels;   /* ownership transfers */
            frame.pixels = NULL;
            uw2_frame_free(&frame);
            out->count++;
        }
        free(slices);
    }
    rc = 1;

done:
    uw2_buf_free(&record);
    uw2_archive_free(&archive);
    if (!rc) {
        uw2_splash_free(out);
    }
    return rc;
}

size_t uw2_splash_filter(uw2_splash_playlist *pl, int record, int frame)
{
    size_t keep = 0;

    if (pl == NULL) {
        return 0;
    }
    for (size_t i = 0; i < pl->count; ++i) {
        const int ok_rec = (record < 0) || (pl->items[i].record == record);
        const int ok_frame = (frame < 0) || (pl->items[i].frame == frame);
        if (ok_rec && ok_frame) {
            if (keep != i) {
                item_free(&pl->items[keep]);
                pl->items[keep] = pl->items[i];
                pl->items[i].index = NULL;
            }
            keep++;
        } else {
            item_free(&pl->items[i]);
        }
    }
    pl->count = keep;
    return keep;
}

void uw2_splash_palette_intro(uint8_t out[UW2_PALETTE_BYTES])
{
    /* Title screen color table: record 13 of the palette array in OPEN.EXE
     * (DS:0x0368, image 0xA748). 16 triples B,R,G, nibbles 0..15.
     *
     * Evidence (session 5, notes/findings/splash-intro.md §3):
     *  — an array of 14 tables of 0x30 B lies at DS:0x00F8 (image 0xA4D8);
     *    immediately after it comes the variable DS:0x0398, which the display
     *    loop itself increments (`inc word ptr [0x398]`, image 0x4B50) — so there are exactly 14 records;
     *  — in scene 12 (title) there is `lea bx,[0x368]; call 0x4BE8` (image 0x7D0F)
     *    = "smoothly switch to record 13", and this pair occurs in the whole OPEN.EXE
     *    EXACTLY ONCE;
     *  — the same 14 tables were independently dumped by the third-party `UWNHTools.jar`
     *    (`tools3/pals/OPEN_00..13.PAL`), OPEN_13 matches this table
     *    byte-for-byte (tools/palxref.py, check in work\port\splashtest.exe).
     * Load any of the 14: `--splash-palette open:N` / `splashdump --palette
     * open:N` (uw2_splash_palette_from_open). */
    static const uint8_t table[UW2_PALETTE_BYTES] = {
        0x00, 0x00, 0x00,  0x05, 0x0F, 0x0C,  0x05, 0x0F, 0x08,  0x05, 0x0F, 0x0A,
        0x0A, 0x0E, 0x02,  0x0D, 0x0C, 0x0D,  0x00, 0x0A, 0x0B,  0x09, 0x09, 0x08,
        0x0C, 0x0B, 0x03,  0x0C, 0x09, 0x03,  0x0A, 0x07, 0x02,  0x08, 0x05, 0x01,
        0x0B, 0x08, 0x03,  0x07, 0x0F, 0x06,  0x05, 0x01, 0x01,  0x0F, 0x0F, 0x0F,
    };
    memcpy(out, table, UW2_PALETTE_BYTES);
}

int uw2_splash_palette_from_image(const uint8_t *image, size_t image_size,
                                  size_t ds_offset, uint16_t ds_addr,
                                  uint8_t out[UW2_PALETTE_BYTES], uw2_err *err)
{
    return uw2_palette_load_table(image, image_size,
                                  ds_offset + (size_t)ds_addr, out,
                                  "intro palette", err);
}

int uw2_splash_palette_from_open(const uint8_t *image, size_t image_size, int entry,
                                 uint8_t out[UW2_PALETTE_BYTES], uw2_err *err)
{
    size_t off;

    if (entry < 0 || entry >= UW2_OPEN_PALETTE_COUNT) {
        uw2_err_set(err, "OPEN.EXE palette: number %d outside 0..%d", entry,
                    UW2_OPEN_PALETTE_COUNT - 1);
        return 0;
    }
    off = (size_t)UW2_OPEN_DS_OFFSET + (size_t)UW2_OPEN_PALETTE_DS
          + (size_t)entry * (size_t)UW2_PALETTE_BYTES;
    return uw2_palette_load_table(image, image_size, off, out,
                                  "OPEN.EXE palette", err);
}

void uw2_splash_compose(const uw2_splash_item *item, uint8_t *canvas, int cw, int ch)
{
    int x0;
    int y0;

    if (item == NULL || canvas == NULL || cw <= 0 || ch <= 0) {
        return;
    }
    memset(canvas, 0, (size_t)cw * (size_t)ch);     /* background = index 0 (black) */
    if (item->index == NULL || item->width <= 0 || item->height <= 0) {
        return;
    }
    x0 = (cw - item->width) / 2;
    y0 = (ch - item->height) / 2;
    if (x0 < 0) {
        x0 = 0;
    }
    if (y0 < 0) {
        y0 = 0;
    }
    for (int y = 0; y < item->height; ++y) {
        const int dy = y0 + y;
        if (dy >= ch) {
            break;
        }
        for (int x = 0; x < item->width; ++x) {
            const int dx = x0 + x;
            if (dx >= cw) {
                break;
            }
            canvas[(size_t)dy * (size_t)cw + (size_t)dx] =
                item->index[(size_t)y * (size_t)item->width + (size_t)x];
        }
    }
}

void uw2_splash_render(const uint8_t *canvas, int w, int h,
                       const uint8_t brg[UW2_PALETTE_BYTES], uint8_t *rgb)
{
    if (canvas == NULL || brg == NULL || rgb == NULL || w <= 0 || h <= 0) {
        return;
    }
    for (int i = 0; i < w * h; ++i) {
        const uint8_t idx = (uint8_t)(canvas[i] & 0x0F);
        uint8_t dac[3];
        uint8_t out[3];
        /* the order of the triple in the table is B,R,G; the DAC gets nibbles x 4 (0..60) */
        dac[0] = (uint8_t)(brg[idx * 3 + 1] * 4u);   /* R */
        dac[1] = (uint8_t)(brg[idx * 3 + 2] * 4u);   /* G */
        dac[2] = (uint8_t)(brg[idx * 3 + 0] * 4u);   /* B */
        uw2_palette_dac_to_rgb(dac, out);
        rgb[i * 3 + 0] = out[0];
        rgb[i * 3 + 1] = out[1];
        rgb[i * 3 + 2] = out[2];
    }
}

/* ------------------------------------------------------------------ */
/* Storyboard: 13 scenes from the DS:0x0774 table (OPEN.EXE).               */
/* ------------------------------------------------------------------ */
/* Sources for each row:
 *  * scene parts and explicit (part, record) pairs — from the code, tools/openscenes.py
 *    (loading a part: three push + `call 0x852B`; a record: `mov ax,K` +
 *    `call 0x4F08`; drawing a frame: 7 push + `call 0x3CE`);
 *  * enumerations of records that the code draws in a loop (counter in SI) — from
 *    the external analysis by JohanLi (leftovers.md); our data do not contradict it
 *    (all explicit pairs are included in these enumerations);
 *  * frame coordinates — from the arguments of the DRAW CALL (session 8): there is not
 *    one path, but six; the semantics of each is derived from the body of the procedure:
 *      0x3CE(seg,off,mode,h,w8,y,x8)        4 planes in full;
 *      0x273D(mask,seg,off,h,w8,y,x8)       by mask — overlays of part 15;
 *      0x28BB(token,seg,off,h,w8,y,x8)      one plane (sprite animation);
 *      0x5063(seg,h) + ax=x8,dx=y,bx=w8     output by planes (4 passes);
 *      0x2A26/0x2A77(h,w8,y,x8)             fill a rectangle with zeros;
 *      0x2B26(pitch,seg,off,h,w8,y,x8)      "curtain": shift the area by 8 pixels.
 *    Position `x = x8*8` (x8 — 8-pixel columns), `y` — scanline rows;
 *    the check is common to all paths: `tools/openscenes.py --check-port`.
 *  * -1 = there is NO fixed position in the code (it comes from the scene's local tables:
 *    32x32 "revolver", 168x168 portrait, 64x64 in scene 9) — the port takes the
 *    point by size from blits[] (uw2_splash_blit_place).
 *  * -2 (UW2_SPLASH_NO_DRAW) = the frame never reaches the screen: scenes 2 and 11
 *    pass it only to the "curtain" 0x2B26, and its insert is overwritten
 *    (splash-intro.md §13).
 * Records that the game never draws (0:5, 1:4..8, 3:1, 13:1) are not in the table.
 * Checks: work/port/splashtest.exe and tools/openscenes.py --check-port. */
static const uw2_splash_cell cells[] = {
    /* scene 0: part 0, records 0..4 (frames 208x112, 208x24, 400x24, 144x56,
     * 384x40). All five positions — from the code. */
    {0, 0, 0, 0, 216, 96},
    {0, 1, 0, 1, 216, 224},
    {0, 2, 0, 2, 120, 188},
    {0, 3, 0, 3, 248, 120},
    {0, 4, 0, 4, 128, 192},
    /* scene 1: part 1, records 0..3 (400x224 x3, 424x232) */
    {1, 0, 1, 0, 120, 88},
    {1, 1, 1, 1, -1, -1},
    {1, 2, 1, 2, 120, 88},
    {1, 3, 1, 3, 104, 80},
    /* scene 2: parts 3 and 4 + overlay 15:0 (440x40 at point 96,330 from the code) */
    {2, 0, 3, 0, 0, 100},
    {2, 1, 4, 0, -2, -2},
    {2, 2, 4, 1, -2, -2},
    {2, 3, 15, 0, 96, 330},
    /* scene 3: part 5 records 0..4, part 12 records 1,2,3,0,4 (in exactly this
     * order), overlay 15:8 */
    {3, 0, 5, 0, -1, -1},
    {3, 1, 5, 1, -1, -1},
    {3, 2, 5, 2, -1, -1},
    {3, 3, 5, 3, -1, -1},
    {3, 4, 5, 4, -1, -1},
    {3, 5, 12, 1, -1, -1},
    {3, 6, 12, 2, -1, -1},
    {3, 7, 12, 3, -1, -1},
    {3, 8, 12, 0, 88, 48},
    {3, 9, 12, 4, 304, 72},
    {3, 10, 15, 8, 48, 64},
    /* scene 4: part 6 records 0..7, overlay 15:2 */
    {4, 0, 6, 0, -1, -1},
    {4, 1, 6, 1, -1, -1},
    {4, 2, 6, 2, -1, -1},
    {4, 3, 6, 3, 88, 48},
    {4, 4, 6, 4, 192, 48},
    {4, 5, 6, 5, -1, -1},
    {4, 6, 6, 6, -1, -1},
    {4, 7, 6, 7, -1, -1},
    {4, 8, 15, 2, 48, 64},
    /* scene 5: part 5 records 0..10, overlay 15:1 */
    {5, 0, 5, 0, -1, -1},
    {5, 1, 5, 1, -1, -1},
    {5, 2, 5, 2, -1, -1},
    {5, 3, 5, 3, -1, -1},
    {5, 4, 5, 4, -1, -1},
    {5, 5, 5, 5, 88, 48},
    {5, 6, 5, 6, 88, 48},
    {5, 7, 5, 7, 152, 64},
    {5, 8, 5, 8, -1, -1},
    {5, 9, 5, 9, -1, -1},
    {5, 10, 5, 10, -1, -1},
    {5, 11, 15, 1, 288, 64},
    /* scene 6: part 7 records 0..7, overlay 15:3 */
    {6, 0, 7, 0, -1, -1},
    {6, 1, 7, 1, -1, -1},
    {6, 2, 7, 2, -1, -1},
    {6, 3, 7, 3, 88, 48},
    {6, 4, 7, 4, 184, 64},
    {6, 5, 7, 5, -1, -1},
    {6, 6, 7, 6, -1, -1},
    {6, 7, 7, 7, -1, -1},
    {6, 8, 15, 3, 336, 80},
    /* scene 7: part 8 records 0..7, overlay 15:4 */
    {7, 0, 8, 0, -1, -1},
    {7, 1, 8, 1, -1, -1},
    {7, 2, 8, 2, -1, -1},
    {7, 3, 8, 3, 88, 48},
    {7, 4, 8, 4, 360, 80},
    {7, 5, 8, 5, -1, -1},
    {7, 6, 8, 6, -1, -1},
    {7, 7, 8, 7, -1, -1},
    {7, 8, 15, 4, 48, 64},
    /* scene 8: part 9 records 0..7, overlay 15:5 */
    {8, 0, 9, 0, -1, -1},
    {8, 1, 9, 1, -1, -1},
    {8, 2, 9, 2, -1, -1},
    {8, 3, 9, 3, 88, 48},
    {8, 4, 9, 4, 160, 48},
    {8, 5, 9, 5, -1, -1},
    {8, 6, 9, 6, -1, -1},
    {8, 7, 9, 7, -1, -1},
    {8, 8, 15, 5, 368, 64},
    /* scene 9: part 10 records 0..14, overlay 15:6 */
    {9, 0, 10, 0, -1, -1},
    {9, 1, 10, 1, -1, -1},
    {9, 2, 10, 2, -1, -1},
    {9, 3, 10, 3, -1, -1},
    {9, 4, 10, 4, -1, -1},
    {9, 5, 10, 5, 88, 48},
    {9, 6, 10, 6, -1, -1},
    {9, 7, 10, 7, -1, -1},
    {9, 8, 10, 8, -1, -1},
    {9, 9, 10, 9, -1, -1},
    {9, 10, 10, 10, -1, -1},
    {9, 11, 10, 11, -1, -1},
    {9, 12, 10, 12, -1, -1},
    {9, 13, 10, 13, -1, -1},
    {9, 14, 10, 14, -1, -1},
    {9, 15, 15, 6, 80, 176},
    /* scene 10: part 11 records 0..10, overlay 15:7 */
    {10, 0, 11, 0, -1, -1},
    {10, 1, 11, 1, -1, -1},
    {10, 2, 11, 2, -1, -1},
    {10, 3, 11, 3, -1, -1},
    {10, 4, 11, 4, -1, -1},
    {10, 5, 11, 5, -1, -1},
    {10, 6, 11, 6, -1, -1},
    {10, 7, 11, 7, -1, -1},
    {10, 8, 11, 8, -1, -1},
    {10, 9, 11, 9, -1, -1},
    {10, 10, 11, 10, 88, 48},
    {10, 11, 15, 7, 352, 144},
    /* scene 11: part 13 record 0 (640x200 at point 0,100 — from the code), part 14
     * records 0,1, overlay 15:9 (496x24 at point 72,330 — from the code) */
    {11, 0, 13, 0, 0, 100},
    {11, 1, 14, 0, -2, -2},
    {11, 2, 14, 1, -2, -2},
    {11, 3, 15, 9, 72, 330},
    /* scene 12 — TITLE: one picture of three layers, all positions from the code:
     * 2:0 504x256 at (64,54); 2:2 320x40 at (168,310); 2:1 320x40 at (160,350).
     * After it the game waits for a key ("Hit Any Button"). */
    {12, 0, 2, 0, 64, 54},
    {12, 0, 2, 2, 168, 310},
    {12, 0, 2, 1, 160, 350},
};

/* Frame rectangles FROM THE CODE — an independent check of the positions.
 *
 * The frame position is in `cells[]`, and here is its size FROM THE ARGUMENTS OF THE
 * DRAW CALL. These are two independent quantities: the code constant (`w8*8` and `h` from
 * `push`) and the frame header in `OPGRAPH.LZW`. The test `uw2_splashtest.exe`
 * compares them — that is, it checks that we correctly understood WHICH frame goes where,
 * not just where it stands.
 *
 * Source: `& $PY tools\openscenes.py` (lines "frame of part N record M …"),
 * the call address is in the comment. Frames that the code draws "by planes"
 * (0x5063) are here too: they have the same pair of constants. */
static const uw2_splash_rect rects[] = {
    {0, 0, 0, 208, 112},    /* 0x3CE @0x05277 */
    {0, 0, 1, 208, 24},     /* 0x3CE @0x052CC */
    {0, 0, 2, 400, 24},     /* 0x3CE @0x0533A */
    {0, 0, 3, 144, 56},     /* 0x3CE @0x053A3 */
    {0, 0, 4, 384, 40},     /* 0x3CE @0x053F6 */
    {1, 1, 0, 400, 224},    /* 0x3CE @0x05499 */
    {1, 1, 2, 400, 224},    /* 0x3CE @0x055A7 */
    {1, 1, 3, 424, 232},    /* 0x3CE @0x05637 */
    {2, 3, 0, 640, 200},    /* 0x5063 @0x0576C */
    {2, 15, 0, 440, 40},    /* 0x3CE @0x05811 */
    {3, 12, 0, 464, 280},   /* 0x5063 @0x05B84 */
    {3, 15, 8, 240, 208},   /* 0x273D @0x05C47 */
    {3, 12, 4, 160, 144},   /* 0x5063 @0x05D1D */
    {4, 6, 3, 464, 280},    /* 0x5063 @0x060A6 */
    {4, 6, 4, 336, 232},    /* 0x5063 @0x06168 */
    {4, 15, 2, 288, 168},   /* 0x273D @0x061A3 */
    {5, 5, 5, 464, 280},    /* 0x28BB @0x0631C and 0x3CE @0x064DC */
    {5, 5, 6, 464, 280},    /* 0x5063 @0x0653B */
    {5, 5, 7, 96, 120},     /* 0x5063 @0x06613 */
    {5, 15, 1, 320, 168},   /* 0x273D @0x0664E */
    {6, 7, 3, 464, 280},    /* 0x5063 @0x0692D */
    {6, 7, 4, 120, 120},    /* 0x5063 @0x069EF */
    {6, 15, 3, 272, 192},   /* 0x273D @0x06A2A */
    {7, 8, 3, 464, 280},    /* 0x5063 @0x06D95 */
    {7, 8, 4, 96, 120},     /* 0x5063 @0x06E57 */
    {7, 15, 4, 320, 168},   /* 0x273D @0x06E92 */
    {8, 9, 3, 464, 296},    /* 0x5063 @0x07204 */
    {8, 9, 4, 104, 128},    /* 0x5063 @0x072C6 */
    {8, 15, 5, 264, 192},   /* 0x273D @0x07301 */
    {9, 10, 5, 464, 280},   /* 0x5063 @0x075AD */
    {9, 15, 6, 160, 40},    /* 0x273D @0x076A3 */
    {10, 11, 10, 464, 280}, /* 0x5063 @0x07970 */
    {10, 15, 7, 184, 64},   /* 0x273D @0x079A8 */
    {11, 13, 0, 640, 200},  /* 0x3CE @0x07AE8 */
    {11, 15, 9, 496, 24},   /* 0x3CE @0x07B83 */
    {12, 2, 0, 504, 256},   /* 0x3CE @0x07C87 */
    {12, 2, 1, 320, 40},    /* 0x3CE @0x07D09 */
    {12, 2, 2, 320, 40},    /* 0x3CE @0x07D55 */
};

/* "Curtain" 0x2B26: scenes 2 and 11. The area is the same — (0,100) 640x200
 * (call arguments: x/8=0, y=0x64, w/8=0x50, h=0xC8), source row pitch
 * 160 (scene 2, picture 320 px = 40 bytes x 4 planes) and 128 (scene 11,
 * picture 256 px). The number of shifts — from the scene loop bounds (see uw2_splash.h).
 * The palette of scene 2 fades the screen from step 32 (si=0x40), of scene 11 — from step 24
 * (si=0x30); in both cases these are the last 8 shifts. */
static const uw2_splash_scroll scrolls[] = {
    /* scene, after the pictures, shifts, from step, palette, x, y, w, h */
    {2, 1, 40, 32, 11, 0, 100, 640, 200},   /* 0x2B26 @0x05857, si = 1,3,..,79 */
    {11, 1, 32, 24, 12, 0, 100, 640, 200},  /* 0x2B26 @0x07BC9, si = 1,3,..,63 */
};

const uw2_splash_rect *uw2_splash_rects(size_t *count)
{
    if (count != NULL) {
        *count = sizeof(rects) / sizeof(rects[0]);
    }
    return rects;
}

const uw2_splash_scroll *uw2_splash_scrolls(size_t *count)
{
    if (count != NULL) {
        *count = sizeof(scrolls) / sizeof(scrolls[0]);
    }
    return scrolls;
}

void uw2_splash_scroll_left(uint8_t *canvas, int cw, int ch,
                           int x, int y, int w, int h)
{
    /* `0x2B26` moves by 8 pixels (in VRAM — by one byte per plane).
     * The area row coincides with the canvas row, so we move
     * (w - 8) pixels of each row to the left; the right 8 pixels stay as
     * they were — in the game the new column also does not enter the visible part. */
    if (canvas == NULL || w <= 8 || h <= 0 || x < 0 || y < 0) {
        return;
    }
    if (x + w > cw || y + h > ch) {
        return;
    }
    for (int row = 0; row < h; ++row) {
        uint8_t *p = canvas + (size_t)(y + row) * (size_t)cw + (size_t)x;

        memmove(p, p + 8, (size_t)(w - 8));
    }
}

/* ------------------------------------------------------------------ */
/* Scene script and output paths (session 8, part 2)                     */
/* ------------------------------------------------------------------ */
/* The screen in the game is FOUR PLANES: one screen byte of a plane = 8
 * pixels of one color bit. The port stores the canvas "index per pixel", so the
 * planes are reconstructed on the fly for a group of 8 pixels: byte k
 * of plane p = bit (0x80 >> k) of the pixels' values in the group. Thus the primitives below
 * repeat the byte operations of the original one-to-one.
 *
 * See notes/findings/splash-sprites.md §1 (modes) and §2 (partial paths). */

#define UW2_GROUP 8

static void group_from_item(const uw2_splash_item *it, int mx, int my, uint8_t p[4])
{
    p[0] = 0;
    p[1] = 0;
    p[2] = 0;
    p[3] = 0;
    if (it == NULL || it->index == NULL) {
        return;
    }
    for (int k = 0; k < UW2_GROUP; ++k) {
        const int sx = mx + k;
        uint8_t c = 0;

        if (sx >= 0 && sx < it->width && my >= 0 && my < it->height) {
            c = (uint8_t)(it->index[(size_t)my * (size_t)it->width + (size_t)sx] & 0x0Fu);
        }
        for (int b = 0; b < 4; ++b) {
            if ((c & (1u << b)) != 0u) {
                p[b] = (uint8_t)(p[b] | (0x80u >> k));
            }
        }
    }
}

static void group_from_canvas(const uint8_t *canvas, int cw, int ch,
                              int x, int y, uint8_t p[4])
{
    p[0] = 0;
    p[1] = 0;
    p[2] = 0;
    p[3] = 0;
    for (int k = 0; k < UW2_GROUP; ++k) {
        const int dx = x + k;
        uint8_t c = 0;

        if (canvas != NULL && dx >= 0 && dx < cw && y >= 0 && y < ch) {
            c = (uint8_t)(canvas[(size_t)y * (size_t)cw + (size_t)dx] & 0x0Fu);
        }
        for (int b = 0; b < 4; ++b) {
            if ((c & (1u << b)) != 0u) {
                p[b] = (uint8_t)(p[b] | (0x80u >> k));
            }
        }
    }
}

static void group_to_canvas(uint8_t *canvas, int cw, int ch,
                            int x, int y, const uint8_t p[4])
{
    if (canvas == NULL) {
        return;
    }
    for (int k = 0; k < UW2_GROUP; ++k) {
        const int dx = x + k;
        uint8_t c = 0;

        if (dx < 0 || dx >= cw || y < 0 || y >= ch) {
            continue;
        }
        for (int b = 0; b < 4; ++b) {
            if ((p[b] & (0x80u >> k)) != 0u) {
                c = (uint8_t)(c | (1u << b));
            }
        }
        canvas[(size_t)y * (size_t)cw + (size_t)dx] = c;
    }
}

int uw2_splash_blit4(uint8_t *canvas, int cw, int ch,
                     const uw2_splash_item *it, int x, int y, int w, int h,
                     int mode)
{
    const int doublerow = (mode & 0x8000) != 0;
    const int op = mode & 0x7FFF;

    if (canvas == NULL || it == NULL || w <= 0 || h <= 0) {
        return 0;
    }
    for (int row = 0; row < h; ++row) {
        const int dy = doublerow ? (y + row * 2) : (y + row);

        if (dy < 0 || dy >= ch) {
            continue;
        }
        for (int col = 0; col * UW2_GROUP < w; ++col) {
            const int dx = x + col * UW2_GROUP;
            uint8_t s[4];
            uint8_t d[4];

            group_from_item(it, col * UW2_GROUP, row, s);
            group_from_canvas(canvas, cw, ch, dx, dy, d);
            switch (op) {
            case 0:                       /* replacement */
                d[0] = s[0];
                d[1] = s[1];
                d[2] = s[2];
                d[3] = s[3];
                break;
            case 1:                       /* 3CE[3]=0x18 -> XOR */
                for (int b = 0; b < 4; ++b) {
                    d[b] = (uint8_t)(d[b] ^ s[b]);
                }
                break;
            case 2:                       /* 3CE[3]=0x08 -> AND */
                for (int b = 0; b < 4; ++b) {
                    d[b] = (uint8_t)(d[b] & s[b]);
                }
                break;
            case 3:                       /* 3CE[3]=0x10 -> OR */
                for (int b = 0; b < 4; ++b) {
                    d[b] = (uint8_t)(d[b] | s[b]);
                }
                break;
            case 4: {                     /* 3CE[8] = OR of the source planes */
                const uint8_t m = (uint8_t)(s[0] | s[1] | s[2] | s[3]);

                for (int b = 0; b < 4; ++b) {
                    d[b] = (uint8_t)((d[b] & (uint8_t)~m) | (s[b] & m));
                }
                break;
            }
            default:
                break;
            }
            group_to_canvas(canvas, cw, ch, dx, dy, d);
            if (doublerow) {
                group_to_canvas(canvas, cw, ch, dx, dy + 1, d);
            }
        }
    }
    return 1;
}

int uw2_splash_blit_plane(uint8_t *canvas, int cw, int ch,
                          const uw2_splash_item *it, int x, int y, int w, int h,
                          int src_plane, int dest_plane)
{
    /* 0x28BB: ONE plane is read from the source, and it is written to one
     * plane of the screen; the other planes are not touched — so the sprite
     * lies on the background instead of painting it over.
     *
     * The source plane number is the low two bits of the OFFSET (code of scene 4:
     * `mov ax,si; and al,7; cmp al,4; ax=1|2; mul 0x3720; mov cx,si; and cx,3;
     * add ax,cx`) — the body of 0x28BB reads bytes `k, k+4, k+8`, that is, plane
     * k of the record. The destination number is the token of the first argument (0xE000 = plane 3). */
    if (canvas == NULL || it == NULL || w <= 0 || h <= 0
        || src_plane < 0 || src_plane > 3
        || dest_plane < 0 || dest_plane > 3) {
        return 0;
    }
    for (int row = 0; row < h; ++row) {
        const int dy = y + row;

        if (dy < 0 || dy >= ch) {
            continue;
        }
        for (int col = 0; col * UW2_GROUP < w; ++col) {
            const int dx = x + col * UW2_GROUP;
            uint8_t s[4];
            uint8_t d[4];

            group_from_item(it, col * UW2_GROUP, row, s);
            group_from_canvas(canvas, cw, ch, dx, dy, d);
            d[dest_plane] = s[src_plane];
            group_to_canvas(canvas, cw, ch, dx, dy, d);
        }
    }
    return 1;
}

/* Screen area snapshot (0x29C6) and its return (output from the snapshot).
 * In the game the snapshot buffer is one (DS:0xE0C, 58 368 B), scene 3 snapshots 240x208,
 * puts the overlay on top and returns the snapshotted area. The port stores the snapshot the same way. */
#define UW2_SPLASH_GRAB_MAX ((size_t)640 * (size_t)400)
static uint8_t grab_screen[UW2_SPLASH_GRAB_MAX];
static int grab_valid;
static int grab_x;
static int grab_y;
static int grab_w;
static int grab_h;

int uw2_splash_grab(uint8_t *canvas, int cw, int ch,
                    int x, int y, int w, int h)
{
    if (canvas == NULL || w <= 0 || h <= 0
        || (size_t)w * (size_t)h > UW2_SPLASH_GRAB_MAX) {
        return 0;
    }
    for (int row = 0; row < h; ++row) {
        for (int col = 0; col < w; ++col) {
            const int sx = x + col;
            const int sy = y + row;
            uint8_t v = 0;

            if (sx >= 0 && sx < cw && sy >= 0 && sy < ch) {
                v = canvas[(size_t)sy * (size_t)cw + (size_t)sx];
            }
            grab_screen[(size_t)row * (size_t)w + (size_t)col] = v;
        }
    }
    grab_x = x;
    grab_y = y;
    grab_w = w;
    grab_h = h;
    grab_valid = 1;
    return 1;
}

int uw2_splash_restore(uint8_t *canvas, int cw, int ch,
                       int x, int y, int w, int h)
{
    if (canvas == NULL || !grab_valid) {
        return 0;
    }
    for (int row = 0; row < h && row < grab_h; ++row) {
        for (int col = 0; col < w && col < grab_w; ++col) {
            const int dx = x + col;
            const int dy = y + row;
            /* the snapshot was taken from the same place (scene 3), so we take its
             * own coordinates, not the output coordinates */
            const int gx = col;
            const int gy = row;

            if (dx < 0 || dx >= cw || dy < 0 || dy >= ch) {
                continue;
            }
            (void)grab_x;
            (void)grab_y;
            canvas[(size_t)dy * (size_t)cw + (size_t)dx] =
                grab_screen[(size_t)gy * (size_t)grab_w + (size_t)gx];
        }
    }
    return 1;
}

int uw2_splash_blit_masked(uint8_t *canvas, int cw, int ch,
                           const uw2_splash_item *it, int x, int y, int w, int h)
{
    /* 0x273D: `dest = (dest & ~(mask & srcOR)) | (src & mask)`, where srcOR is
     * the bitwise OR of the four source planes. Zero pixels of the source
     * do NOT touch the background (this is transparency). Mask 0x80 is rotated by
     * (h & 3) + 1 bits after each row — diagonal "dissolve". */
    uint8_t mask = 0x80;
    const unsigned rot = (unsigned)((h & 3) + 1);

    if (canvas == NULL || it == NULL || w <= 0 || h <= 0) {
        return 0;
    }
    for (int row = 0; row < h; ++row) {
        const int dy = y + row;

        for (int col = 0; col * UW2_GROUP < w; ++col) {
            const int dx = x + col * UW2_GROUP;
            uint8_t s[4];
            uint8_t d[4];
            uint8_t srcor;

            if (dy < 0 || dy >= ch) {
                continue;
            }
            group_from_item(it, col * UW2_GROUP, row, s);
            group_from_canvas(canvas, cw, ch, dx, dy, d);
            srcor = (uint8_t)(s[0] | s[1] | s[2] | s[3]);
            for (int b = 0; b < 4; ++b) {
                d[b] = (uint8_t)((d[b] & (uint8_t)~(uint8_t)(mask & srcor))
                                 | (uint8_t)(s[b] & mask));
            }
            group_to_canvas(canvas, cw, ch, dx, dy, d);
        }
        mask = (uint8_t)((mask >> rot) | (mask << (8 - (int)rot)));
    }
    return 1;
}

void uw2_splash_clear_rect(uint8_t *canvas, int cw, int ch,
                           int x, int y, int w, int h, int planes)
{
    /* 0x2A26 fills planes 0..2 with zeros (planes = 0x7), 0x2A77 — only
     * the 3rd (planes = 0x8). This is ERASURE: a pixel's color bits are zeroed. */
    if (canvas == NULL || planes == 0) {
        return;
    }
    for (int row = 0; row < h; ++row) {
        const int dy = y + row;

        if (dy < 0 || dy >= ch) {
            continue;
        }
        for (int col = 0; col < w; ++col) {
            const int dx = x + col;
            size_t off;

            if (dx < 0 || dx >= cw) {
                continue;
            }
            off = (size_t)dy * (size_t)cw + (size_t)dx;
            canvas[off] = (uint8_t)(canvas[off] & (uint8_t)~planes & 0x0Fu);
        }
    }
}

const uw2_splash_item *uw2_splash_find_size(const uw2_splash_playlist *pl,
                                            int w, int h)
{
    if (pl == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < pl->count; ++i) {
        if (pl->items[i].width == w && pl->items[i].height == h) {
            return &pl->items[i];
        }
    }
    return NULL;
}

int uw2_splash_draw_event(uint8_t *canvas, int cw, int ch,
                          const uw2_splash_event *ev,
                          const uw2_splash_playlist *pl)
{
    const uw2_splash_item *it = NULL;

    if (canvas == NULL || ev == NULL) {
        return 0;
    }
    if (ev->kind == UW2_SPLASH_EV_CLEAR) {
        uw2_splash_clear_rect(canvas, cw, ch, ev->x, ev->y, ev->w, ev->h,
                              (int)ev->mode);
        return 1;
    }
    /* Pause and wait — not drawing, but TIME: `mov ax,N; call 0x4608`
     * sets the timer target, `call 0x4DC7` waits for it (and polls a key).
     * The port uses this as animation pacing (see play_splash in main.c). */
    if (ev->kind == UW2_SPLASH_EV_PAUSE || ev->kind == UW2_SPLASH_EV_WAIT) {
        return 1;
    }
    if (ev->kind == UW2_SPLASH_EV_GRAB) {
        return uw2_splash_grab(canvas, cw, ch, ev->x, ev->y, ev->w, ev->h);
    }
    if (ev->kind == UW2_SPLASH_EV_RESTORE) {
        return uw2_splash_restore(canvas, cw, ch, ev->x, ev->y, ev->w, ev->h);
    }
    if (ev->kind == UW2_SPLASH_EV_CLEAR_SCREEN
        || ev->kind == UW2_SPLASH_EV_BLACK_CLEAR) {
        /* 0x808 (`rep stosw` 0x4B00 words at A000:0) and 0x51E6 ("fade to
         * black + clear") erase the WHOLE screen — in the scripts of scenes 0, 2, 5,
         * 12 and at the end of scenes 4..11 these are separate events, the port performs them. */
        if (canvas != NULL) {
            memset(canvas, 0, (size_t)cw * (size_t)ch);
        }
        return 1;
    }
    if (ev->part != 0xFFu) {
        it = uw2_splash_find(pl, (int)ev->part, (int)ev->frame);
    }
    if (it == NULL) {
        /* a frame whose number comes from the scene tables: we match by
         * size (the old cell table does the same) */
        it = uw2_splash_find_size(pl, (int)ev->w, (int)ev->h);
    }
    if (it == NULL) {
        return 0;
    }
    switch (ev->kind) {
    case UW2_SPLASH_EV_BLIT:
        return uw2_splash_blit4(canvas, cw, ch, it, ev->x, ev->y, ev->w, ev->h,
                               (int)ev->mode);
    case UW2_SPLASH_EV_OPAQUE:
        return uw2_splash_blit4(canvas, cw, ch, it, ev->x, ev->y, ev->w, ev->h, 0);
    case UW2_SPLASH_EV_PLANE:
        return uw2_splash_blit_plane(canvas, cw, ch, it, ev->x, ev->y, ev->w,
                                     ev->h, (int)(ev->mode >> 4),
                                     (int)(ev->mode & 0x0Fu));
    case UW2_SPLASH_EV_MASK:
        return uw2_splash_blit_masked(canvas, cw, ch, it, ev->x, ev->y, ev->w,
                                      ev->h);
    default:
        return 0;
    }
}

/* The order of frames within a scene — from the cell table above (it was assembled from the
 * scene code and JohanLi's recount, see open-intro.md §5 and leftovers.md §The opening):
 * background, then character and small sprites, part 15 overlay last.
 * There is no separate step table — a single source of truth. */
size_t uw2_splash_scene_steps(int scene)
{
    size_t n = sizeof(cells) / sizeof(cells[0]);
    size_t count = 0;

    for (size_t i = 0; i < n; ++i) {
        if (cells[i].scene == (uint8_t)scene) {
            count++;
        }
    }
    return count;
}

int uw2_splash_scene_step(int scene, size_t nth, int *part, int *frame)
{
    size_t n = sizeof(cells) / sizeof(cells[0]);
    size_t seen = 0;

    for (size_t i = 0; i < n; ++i) {
        if (cells[i].scene != (uint8_t)scene) {
            continue;
        }
        if (seen == nth) {
            if (part != NULL) {
                *part = cells[i].part;
            }
            if (frame != NULL) {
                *frame = cells[i].frame;
            }
            return 1;
        }
        seen++;
    }
    return 0;
}

/* The palette active at the first frame of the scene (openscenes.py --json,
 * palette_at_first_blit); 11 = all colors black — this is a transition, so
 * such a record is replaced by a working palette (13 — the title palette, proven
 * against OPEN_13.PAL 48/48, see splash-intro.md §3a). */
static const int8_t scene_palette[UW2_SPLASH_SCENES] = {
    13, 13, 13, 0, 2, 0, 2, 2, 2, 0, 3, 13, 13
};

/* Points where the game puts sprites: arguments of `call 0x3CE` blocks that
 * `tools/openscenes.py` recognizes as constants (x/8 and y from `push imm`).
 * Matching with archive frames is by size: for a scene's records of the same size
 * these are frames of one animation. If several points have the same size (scene 9 —
 * three 64x64 ones), the frames cycle through the points: that is how a moving sprite behaves.
 * The coordinates in the cell table (if given) take precedence over this table. */
typedef struct {
    uint8_t scene;
    int16_t w;
    int16_t h;
    int16_t x;
    int16_t y;
} uw2_splash_blit;

static const uw2_splash_blit blits[] = {
    {0, 208, 112, 216, 96},
    {0, 208, 24, 216, 224},
    {0, 400, 24, 120, 188},
    {0, 144, 56, 248, 120},
    {0, 384, 40, 128, 192},
    {1, 400, 224, 120, 88},
    {1, 400, 224, 120, 88},
    {1, 424, 232, 104, 80},
    {2, 440, 40, 96, 330},
    {3, 32, 32, 336, 136},
    {4, 168, 168, 168, 56},
    {4, 48, 24, 432, 120},
    {5, 464, 280, 88, 48},
    {5, 56, 24, 184, 104},
    {6, 96, 96, 56, 232},
    {6, 48, 16, 208, 112},
    {7, 56, 64, 464, 176},
    {7, 48, 16, 376, 128},
    {8, 136, 136, 144, 232},
    {8, 48, 16, 200, 88},
    {9, 64, 64, 336, 96},
    {9, 64, 64, 360, 176},
    {9, 64, 64, 424, 88},
    {10, 72, 40, 216, 72},
    {10, 80, 48, 136, 200},
    {11, 640, 200, 0, 100},
    {11, 496, 24, 72, 330},
    {12, 504, 256, 64, 54},
    {12, 320, 40, 160, 350},
    {12, 320, 40, 168, 310},
};

int uw2_splash_blit_place(int scene, int w, int h, size_t nth, int *x, int *y)
{
    /* First we look for points of this scene; if there are none, we take a point of the same size
     * from ANY scene. The rationale: the same picture (for example the 464x280 background)
     * the game places at the same point — in scene 5 the code directly gives (88,48),
     * while scenes 4, 6, 7, 8, 9, 10 draw the same background another way (0x2A26).
     * Frames for which there is no point anywhere, the port places in the center — and this is correct
     * where the code gives no position at all (for example 320x200 in scene 2). */
    for (int pass = 0; pass < 2; ++pass) {
        size_t total = 0;
        size_t seen = 0;

        for (size_t i = 0; i < sizeof(blits) / sizeof(blits[0]); ++i) {
            if (blits[i].w != w || blits[i].h != h) {
                continue;
            }
            if (pass == 0 && blits[i].scene != (uint8_t)scene) {
                continue;
            }
            total++;
        }
        if (total == 0) {
            continue;
        }
        for (size_t i = 0; i < sizeof(blits) / sizeof(blits[0]); ++i) {
            if (blits[i].w != w || blits[i].h != h) {
                continue;
            }
            if (pass == 0 && blits[i].scene != (uint8_t)scene) {
                continue;
            }
            if (seen == nth % total) {
                if (x != NULL) {
                    *x = blits[i].x;
                }
                if (y != NULL) {
                    *y = blits[i].y;
                }
                return 1;
            }
            seen++;
        }
    }
    return 0;
}

int uw2_splash_scene_palette(int scene)
{
    if (scene < 0 || scene >= UW2_SPLASH_SCENES) {
        return -1;
    }
    return scene_palette[scene];
}

/* Palette changes within scenes: (how many scene frames have been drawn, table).
 * Source — `tools/openscenes.py --json work/op/scenes7.json`, events
 * `kind="palette"` in code order (23 events, see splash-intro.md §12).
 *
 * SPECIAL CASE — scenes 2 and 11: their `call 0x4BE8` stands INSIDE the
 * "curtain" loop (`0x2B26`), so the change is not tied to the number of frames and is marked
 * `after_blits = 0xFF`: it is applied by the curtain loop using the `fade_from` field
 * (uw2_splash_scroll). Thus the scene screen stays visible while the picture
 * shifts, and fades only on the last 8 steps — as in the game code. */
static const struct {
    uint8_t count;
    uw2_splash_pal_event ev[UW2_SPLASH_MAX_PAL_EVENTS];
} scene_pal_events[UW2_SPLASH_SCENES] = {
    { 0u, { { 0u, 0 }, { 0u, 0 }, { 0u, 0 }, { 0u, 0 } } },                    /*  0 */
    { 3u, { { 1u, 5 }, { 2u, 6 }, { 2u, 11 }, { 0u, 0 } } },                   /*  1 */
    { 1u, { { 0xFFu, 11 }, { 0u, 0 }, { 0u, 0 }, { 0u, 0 } } },                /*  2 */
    { 1u, { { 0u, 0 }, { 0u, 0 }, { 0u, 0 }, { 0u, 0 } } },                    /*  3 */
    { 2u, { { 0u, 2 }, { 1u, 0 }, { 0u, 0 }, { 0u, 0 } } },                    /*  4 */
    { 3u, { { 0u, 0 }, { 1u, 2 }, { 2u, 0 }, { 0u, 0 } } },                    /*  5 */
    { 2u, { { 0u, 2 }, { 1u, 0 }, { 0u, 0 }, { 0u, 0 } } },                    /*  6 */
    { 2u, { { 0u, 2 }, { 1u, 0 }, { 0u, 0 }, { 0u, 0 } } },                    /*  7 */
    { 2u, { { 0u, 2 }, { 1u, 0 }, { 0u, 0 }, { 0u, 0 } } },                    /*  8 */
    { 1u, { { 0u, 0 }, { 0u, 0 }, { 0u, 0 }, { 0u, 0 } } },                    /*  9 */
    { 1u, { { 0u, 3 }, { 0u, 0 }, { 0u, 0 }, { 0u, 0 } } },                    /* 10 */
    { 3u, { { 0xFFu, 11 }, { 1u, 1 }, { 2u, 12 }, { 0u, 0 } } },               /* 11 */
    { 2u, { { 0u, 11 }, { 2u, 13 }, { 0u, 0 }, { 0u, 0 } } },                  /* 12 */
};

size_t uw2_splash_scene_pal_events(int scene)
{
    if (scene < 0 || scene >= UW2_SPLASH_SCENES) {
        return 0u;
    }
    return (size_t)scene_pal_events[scene].count;
}

int uw2_splash_scene_pal_event(int scene, size_t nth, uw2_splash_pal_event *out)
{
    if (scene < 0 || scene >= UW2_SPLASH_SCENES || out == NULL) {
        return 0;
    }
    if (nth >= (size_t)scene_pal_events[scene].count) {
        return 0;
    }
    *out = scene_pal_events[scene].ev[nth];
    return 1;
}

int uw2_splash_scene_ends_black(int scene)
{
    /* Helper `0x51E6` ("fade to black + clear screen") is called from eight
     * places: image 0x5DBC, 0x62F2, 0x673D, 0x6B1A, 0x6F82, 0x7410, 0x786E,
     * 0x7AA2 — these are the procedures of scenes 4..11 (0x5D32, 0x6209, 0x66B3, 0x6A90,
     * 0x6EF8, 0x7367, 0x7780, 0x79C2). Scenes 0..3 and 12 do not call it. */
    return (scene >= 4 && scene <= 11) ? 1 : 0;
}

/* Scene durations from the code: pauses are set by the pair `mov ax,N; call 0x4608`,
 * waited for by `0x4DC7`. The values are dumped by `tools/openscenes.py --timeline`
 * (events kind="pause"); "step" is the scene's smallest non-zero pause (between frames
 * of an animation), "end" the largest (holding the scene). The timer unit is a tick
 * of `INT 66h`; its exact value has not been measured (see splash-intro.md §10),
 * so the port multiplies it by the configurable factor --splash-pace. */
static const int16_t scene_step_unit[UW2_SPLASH_SCENES] = {
    0, 4, 8, 2, 2, 2, 2, 2, 2, 2, 3, 5, 4
};
static const int16_t scene_end_unit[UW2_SPLASH_SCENES] = {
    0, 5, 180, 540, 120, 540, 540, 540, 540, 540, 60, 60, 120
};

void uw2_splash_scene_timing(int scene, int *step_unit, int *end_unit)
{
    if (scene < 0 || scene >= UW2_SPLASH_SCENES) {
        if (step_unit != NULL) {
            *step_unit = 0;
        }
        if (end_unit != NULL) {
            *end_unit = 0;
        }
        return;
    }
    if (step_unit != NULL) {
        *step_unit = scene_step_unit[scene];
    }
    if (end_unit != NULL) {
        *end_unit = scene_end_unit[scene];
    }
}


/* Table cell for the (part, record) pair — frame geometry; NULL if none.
 * Needed to draw frames in code order while taking coordinates from the table. */
const uw2_splash_cell *uw2_splash_cell_for(int scene, int part, int frame)
{
    const size_t n = sizeof(cells) / sizeof(cells[0]);

    for (size_t i = 0; i < n; ++i) {
        if (cells[i].scene == (uint8_t)scene && cells[i].part == (uint8_t)part
            && cells[i].frame == (uint8_t)frame) {
            return &cells[i];
        }
    }
    return NULL;
}

const uw2_splash_cell *uw2_splash_cells(size_t *count)
{
    if (count != NULL) {
        *count = sizeof(cells) / sizeof(cells[0]);
    }
    return cells;
}

size_t uw2_splash_scene_count(void)
{
    return UW2_SPLASH_SCENES;
}

size_t uw2_splash_scene_pictures(int scene)
{
    const size_t n = sizeof(cells) / sizeof(cells[0]);
    size_t pictures = 0;

    for (size_t i = 0; i < n; ++i) {
        if (cells[i].scene == (uint8_t)scene
            && (size_t)cells[i].picture + 1u > pictures) {
            pictures = (size_t)cells[i].picture + 1u;
        }
    }
    return pictures;
}

size_t uw2_splash_picture_cells(int scene, int picture)
{
    const size_t n = sizeof(cells) / sizeof(cells[0]);
    size_t count = 0;

    for (size_t i = 0; i < n; ++i) {
        if (cells[i].scene == (uint8_t)scene && cells[i].picture == (uint8_t)picture) {
            count++;
        }
    }
    return count;
}

size_t uw2_splash_picture_cell(int scene, int picture, size_t nth)
{
    const size_t n = sizeof(cells) / sizeof(cells[0]);
    size_t seen = 0;

    for (size_t i = 0; i < n; ++i) {
        if (cells[i].scene == (uint8_t)scene && cells[i].picture == (uint8_t)picture) {
            if (seen == nth) {
                return i;
            }
            seen++;
        }
    }
    return (size_t)-1;
}

int uw2_splash_cycle_scene(size_t step)
{
    /* game: scene 0, then 1..11, then 12, then everything again (DS:0x49C) */
    return (int)(step % (size_t)UW2_SPLASH_SCENES);
}

const uw2_splash_item *uw2_splash_find(const uw2_splash_playlist *pl,
                                       int part, int frame)
{
    if (pl == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < pl->count; ++i) {
        if (pl->items[i].record == part && pl->items[i].frame == frame) {
            return &pl->items[i];
        }
    }
    return NULL;
}

size_t uw2_splash_scene_order(int scene, const uw2_splash_playlist *pl,
                              size_t *order, size_t max)
{
    uint32_t area[UW2_SPLASH_MAX_STEPS];
    size_t count = uw2_splash_scene_steps(scene);

    if (order == NULL || max == 0) {
        return 0;
    }
    if (count > max) {
        count = max;
    }
    for (size_t i = 0; i < count; ++i) {
        int part = -1;
        int frame = -1;
        const uw2_splash_item *it;

        order[i] = i;
        area[i] = 0;
        if (uw2_splash_scene_step(scene, i, &part, &frame)) {
            it = uw2_splash_find(pl, part, frame);
            if (it != NULL && it->width > 0 && it->height > 0) {
                area[i] = (uint32_t)it->width * (uint32_t)it->height;
            }
        }
    }
    /* stable sort by area: background (the largest frame) first */
    for (size_t i = 1; i < count; ++i) {
        const size_t oi = order[i];
        const uint32_t ai = area[i];
        size_t j = i;

        while (j > 0 && area[j - 1] < ai) {
            area[j] = area[j - 1];
            order[j] = order[j - 1];
            --j;
        }
        area[j] = ai;
        order[j] = oi;
    }
    return count;
}

int uw2_splash_step_cell(int scene, const uw2_splash_playlist *pl, size_t step,
                         uw2_splash_cell *out)
{
    int part = -1;
    int frame = -1;
    const uw2_splash_cell *c;

    if (out == NULL || !uw2_splash_scene_step(scene, step, &part, &frame)) {
        return 0;
    }
    c = uw2_splash_cell_for(scene, part, frame);
    if (c == NULL) {
        return 0;
    }
    *out = *c;
    if (out->x == UW2_SPLASH_NO_DRAW || out->y == UW2_SPLASH_NO_DRAW) {
        /* the frame is passed only to the "curtain" 0x2B26 — it never reaches the screen
         * (splash-intro.md §13), nothing to draw */
        return 0;
    }
    if (out->x < 0 || out->y < 0) {
        const uw2_splash_item *it = uw2_splash_find(pl, part, frame);
        int bx = 0;
        int by = 0;

        if (it == NULL) {
            return 0;
        }
        {
            size_t nth = 0;

            for (size_t k = 0; k < step; ++k) {
                int p2 = -1;
                int f2 = -1;
                const uw2_splash_item *i2;

                if (!uw2_splash_scene_step(scene, k, &p2, &f2)) {
                    continue;
                }
                i2 = uw2_splash_find(pl, p2, f2);
                if (i2 != NULL && i2->width == it->width && i2->height == it->height) {
                    nth++;
                }
            }
            if (uw2_splash_blit_place(scene, it->width, it->height, nth, &bx, &by)) {
                out->x = (int16_t)bx;
                out->y = (int16_t)by;
            }
        }
    }
    return 1;
}

int uw2_splash_draw_cell(const uw2_splash_cell *cell, const uw2_splash_playlist *pl,
                         uint8_t *canvas, int cw, int ch)
{
    const uw2_splash_item *item;

    if (cell == NULL || pl == NULL || canvas == NULL || cw <= 0 || ch <= 0) {
        return 0;
    }
    if (cell->x == UW2_SPLASH_NO_DRAW || cell->y == UW2_SPLASH_NO_DRAW) {
        return 0;
    }
    item = uw2_splash_find(pl, cell->part, cell->frame);
    if (item == NULL || item->index == NULL || item->width <= 0 || item->height <= 0) {
        return 0;
    }
    {
        int x0 = (cell->x < 0) ? (cw - item->width) / 2 : cell->x;
        int y0 = (cell->y < 0) ? (ch - item->height) / 2 : cell->y;
        if (x0 < 0) {
            x0 = 0;
        }
        if (y0 < 0) {
            y0 = 0;
        }
        for (int y = 0; y < item->height; ++y) {
            const int dy = y0 + y;
            if (dy >= ch) {
                break;
            }
            for (int x = 0; x < item->width; ++x) {
                const int dx = x0 + x;
                if (dx >= cw) {
                    break;
                }
                canvas[(size_t)dy * (size_t)cw + (size_t)dx] =
                    item->index[(size_t)y * (size_t)item->width + (size_t)x];
            }
        }
    }
    return 1;
}

size_t uw2_splash_compose_picture(int scene, int picture,
                                  const uw2_splash_playlist *pl,
                                  uint8_t *canvas, int cw, int ch)
{
    const size_t n = uw2_splash_picture_cells(scene, picture);
    size_t drawn = 0;

    if (canvas == NULL || cw <= 0 || ch <= 0) {
        return 0;
    }
    memset(canvas, 0, (size_t)cw * (size_t)ch);
    for (size_t k = 0; k < n; ++k) {
        const size_t ci = uw2_splash_picture_cell(scene, picture, k);
        if (ci == (size_t)-1) {
            continue;
        }
        drawn += (size_t)uw2_splash_draw_cell(&cells[ci], pl, canvas, cw, ch);
    }
    return drawn;
}

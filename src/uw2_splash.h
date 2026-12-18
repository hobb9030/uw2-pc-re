/* uw2_splash.h - UW2 intro screens (OPGRAPH.LZW) in C11, no SDL.
 *
 * The game shows the intro from a separate executable (`OPEN.EXE`, launched by
 * the `KOEI.COM` launcher): the A6 test-rig log catches it opening
 * `C:OPGRAPH.LZW`. The archive itself is LS11 (uw2_arch parses the same format),
 * and its records are laid out like the frame sets of `GRAPH*.DAT`: a big-endian
 * table of 4-byte offsets, a frame = width/height + compressed 4 planes.
 *
 * Verification (see tools/splashscan.py and notes/findings/splash-intro.md):
 *   & work\port\archdump.exe uw2_orig\OPGRAPH.LZW --extract 3 --out work\menu\op\r3.bin
 *   & work\port\imgdump.exe work\menu\op\r3.bin --list     -> 640x200, 640x200
 *
 * The intro palette is not stored in the frames: OPEN.EXE sets it, using the same
 * convention as the game (B,R,G triples, values 0..15, nibble x 4 in the DAC;
 * code: OPEN.EXE image 0x17B8 — one color, 0x4AEC — a loop over 16 colors from
 * the DS:0x0B30 table). In the OPEN.EXE image the only clean "black ... white"
 * table is at 0xA748 — it is what was taken as the intro palette (see
 * uw2_splash_palette_intro).
 */
#ifndef UW2_SPLASH_H
#define UW2_SPLASH_H

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_palette.h"

#define UW2_SCREEN_W 640
#define UW2_SCREEN_H 400
#define UW2_SPLASH_MAX_ITEMS 128

/* One intro frame: indices 0..15, size of the source frame (may be
 * 320x200, 640x200, 504x256 - centered on screen). */
typedef struct {
    int width;
    int height;
    int record;        /* record number in OPGRAPH.LZW */
    int frame;         /* frame number within the record */
    uint8_t *index;    /* width*height indices */
} uw2_splash_item;

typedef struct {
    uw2_splash_item items[UW2_SPLASH_MAX_ITEMS];
    size_t count;
} uw2_splash_playlist;

/* Parse the intro archive completely: each record -> frames in order. */
int uw2_splash_load(const uint8_t *data, size_t size, uw2_splash_playlist *out,
                    uw2_err *err);
void uw2_splash_free(uw2_splash_playlist *pl);

/* Keep only record record (-1 = all) and frame frame (-1 = all).
 * Returns the new number of elements. */
size_t uw2_splash_filter(uw2_splash_playlist *pl, int record, int frame);

/* Intro palette from OPEN.EXE (image 0xA748): 16 B,R,G triples. */
void uw2_splash_palette_intro(uint8_t out[UW2_PALETTE_BYTES]);

/* Intro table from an external source (e.g. the game palette for
 * comparison): read from the MAIN.EXE image at a DS address (B,R,G). */
int uw2_splash_palette_from_image(const uint8_t *image, size_t image_size,
                                  size_t ds_offset, uint16_t ds_addr,
                                  uint8_t out[UW2_PALETTE_BYTES], uw2_err *err);

/* ------------------------------------------------------------------ */
/* OPEN.EXE's own palettes: an array of 14 tables of 0x30 bytes.              */
/* ------------------------------------------------------------------ */
/* The array is at DS:0x00F8 (image 0xA4D8, DS = paragraph 0x0A3E), stride 0x30;
 * immediately after it (DS:0x0398) begins the variable that the palette display
 * loop itself increments (`inc word ptr [0x398]` at image 0x4B50) — which is
 * what confirms there are exactly 14 records. Found from the `tools3/pals/` dump
 * (third-party `UWNHTools.jar`), checked against the image: tools/palxref.py.
 *
 * Record 13 (DS:0x0368, image 0xA748) is the very table that used to be
 * hardcoded in the port (uw2_splash_palette_intro). IMPORTANT: `DS:0x0B30`, from
 * which the 0x4AEC loop takes colors, is a WORK BUFFER in BSS (image 0xAF10 is
 * beyond the image size 0xAE65), not a static table; therefore the earlier
 * statement "DS:0x0B30 = 0xA748" is wrong by construction (see
 * notes/findings/splash-intro.md §3). */
#define UW2_OPEN_DS_OFFSET 0xA3E0u      /* image = DS:0 for OPEN.EXE */
#define UW2_OPEN_PALETTE_DS 0x00F8u     /* first table of the array   */
#define UW2_OPEN_PALETTE_COUNT 14
#define UW2_OPEN_PALETTE_INTRO 13       /* the table taken in the port  */

/* Read table entry (0..13) from the OPEN.EXE image (cut from 0x200). */
int uw2_splash_palette_from_open(const uint8_t *image, size_t image_size, int entry,
                                 uint8_t out[UW2_PALETTE_BYTES], uw2_err *err);

/* Composition: canvas cw x ch, background = index 0, frame centered (as in the game -
 * screen 640x400, the intro image is smaller). */
void uw2_splash_compose(const uw2_splash_item *item, uint8_t *canvas, int cw, int ch);

/* Indices -> RGB24 via the palette (48 bytes B,R,G, nibbles x 4), like the DAC. */
void uw2_splash_render(const uint8_t *canvas, int w, int h,
                       const uint8_t brg[UW2_PALETTE_BYTES], uint8_t *rgb);

/* ------------------------------------------------------------------ */
/* Intro storyboard: 13 scenes from the DS:0x0774 table (OPEN.EXE).    */
/* ------------------------------------------------------------------ */
/* The game plays the intro not as "archive records in order" but as 13 scenes:
 * `lcall [0x774]` (scene 0), then si=1..11 via `lcall [bx+0x774]`, then
 * `lcall [0x7A4]` (scene 12 — the title), and all of this repeats until a key
 * is pressed (`DS:0x49C`). Analysis — notes/findings/open-intro.md, tool —
 * tools/openscenes.py (reads the table and geometry from the image).
 *
 * Each scene has several "pictures"; a picture is one or more layer frames.
 * A table cell below = one frame at a screen point.
 * Coordinates -1 = the frame has no fixed position in the code (it comes from
 * the scene's local tables); the port takes a point by size from blits[].
 * UW2_SPLASH_NO_DRAW = the frame does not make it to the screen (see below). */

#define UW2_SPLASH_SCENES 13

/* Maximum number of layer frames in one scene (the longest has 16): a draw-order
 * array of this size is allocated in the port. */
#define UW2_SPLASH_MAX_STEPS 24

/* Coordinate "this frame does NOT make it to the screen" (session 8).
 *
 * Four frames are marked this way: 4:0, 4:1 (scene 2) and 14:0, 14:1 (scene 11).
 * In scenes 2 and 11 the ending is drawn by helper `0x2B26` — a "curtain": it
 * SHIFTS the already drawn area 8 pixels left and inserts one new column from
 * the source picture. The insertion goes to byte `row + w8`, and the area width
 * (`w8 = 0x50`) equals the screen row pitch (0x50), so the byte lands in the
 * FIRST byte of the next row and is overwritten by that row's own shift, which
 * follows next. Verified by a simulation of the procedure itself: work/slide_sim.py
 * yields 0 source bytes in the visible part of the area. So the content of
 * 4:0/14:0 is not displayed (only the shift is visible), and 4:1/14:1 are not
 * passed to output at all: in the scene code the curtain call sits under
 * `test si,1 / je` and takes only the first picture. Details —
 * notes/findings/splash-intro.md §13. */
#define UW2_SPLASH_NO_DRAW (-2)

typedef struct {
    uint8_t scene;      /* scene number 0..12 */
    uint8_t picture;    /* picture number within the scene (layers are drawn together) */
    uint8_t part;       /* OPGRAPH archive record = part (0..15) */
    uint8_t frame;      /* frame within the part */
    int16_t x;          /* left edge on the 640x400 screen;
                         * -1 = centered (point taken from blits[]),
                         * UW2_SPLASH_NO_DRAW = frame not drawn */
    int16_t y;          /* top edge; -1 = centered */
} uw2_splash_cell;

/* Storyboard table and its size (sizeof). */
const uw2_splash_cell *uw2_splash_cells(size_t *count);

/* Frame rectangle FROM THE SCENE CODE (w, h from the draw call's arguments).
 *
 * Why a separate table: the frame position is already in `cells[]`, but the
 * size is needed as an INDEPENDENT check — a code constant against the frame
 * header in the `OPGRAPH.LZW` archive. Call addresses are printed by
 * `tools/openscenes.py`; the test compares all records against the archive
 * (`uw2_splashtest.exe`). */
typedef struct {
    uint8_t scene;
    uint8_t part;
    uint8_t frame;
    int16_t w;
    int16_t h;
} uw2_splash_rect;

const uw2_splash_rect *uw2_splash_rects(size_t *count);

/* "Curtain" `0x2B26` (scenes 2 and 11): shift the area 8 pixels left per step.
 *
 * The game code (OPEN.EXE image: scene 2 — 0x5857, scene 11 — 0x7BC9) calls
 * the helper in a loop over `si`, the call only on odd `si`:
 *   scene 2 : `sub si,si` .. `cmp si,0x50 / jae` -> 40 shifts;
 *   scene 11: `sub si,si` .. `cmp si,0x40 / jae` -> 32 shifts.
 * The call arguments give the area `(0,100) 640x200` in both scenes.
 * The new column from the picture is not visible (see UW2_SPLASH_NO_DRAW), so
 * only the shift needs to be carried over — that is what uw2_splash_scroll_left does.
 *
 * The palette fades to black INSIDE this loop, not after the frame:
 *   scene 2 : `cmp si,0x40 / jb` -> `lea bx,[0x308]` (record 11), step 32 of 40;
 *   scene 11: `cmp si,0x30 / jb` -> `lea bx,[0x338]` (record 12), step 24 of 32.
 * Therefore scenes 2 and 11 have after_blits = 0xFF in the palette-change table
 * ("the change happens in the curtain loop"), not "after the first frame".
 * Verification: work\odis.py 0x2B26 0x2BE0 and work\scenedump.py --scene 2. */
typedef struct {
    uint8_t scene;
    uint8_t after_pictures;  /* after how many scene pictures it starts */
    uint16_t steps;          /* number of 8-pixel shifts */
    uint8_t fade_from;       /* from which step the palette fades to fade_palette */
    uint8_t fade_palette;    /* OPEN.EXE palette array record (11 = black) */
    int16_t x;
    int16_t y;
    int16_t w;
    int16_t h;
} uw2_splash_scroll;

const uw2_splash_scroll *uw2_splash_scrolls(size_t *count);

/* Shift the canvas area (x,y,w,h) 8 pixels left — exactly what
 * the `movsb` loop `0x2B26` does (area row = canvas row 640). The right
 * edge keeps its previous content after the shift, as in the game. */
void uw2_splash_scroll_left(uint8_t *canvas, int cw, int ch,
                           int x, int y, int w, int h);

/* ------------------------------------------------------------------ */
/* Scene script: what the code does IN ORDER (session 8, part 2)       */
/* ------------------------------------------------------------------ */
/* Previously the port drew "layers by area" and each frame as a rectangle —
 * hence the black borders around sprites and the wrong z-order
 * (notes/findings/splash-sprites.md). Here — the order of the CODE and the
 * output PATH.
 *
 * Paths (semantics derived from the bodies of the OPEN.EXE procedures; the
 * addresses are there too):
 *   0x3CE  — all four planes; mode 0 replace, 1 XOR, 2 AND, 3 OR,
 *            4 = bitwise transparency (3CE[8] = OR of the four source bytes);
 *            bit 0x8000 — each row is written twice (vertical doubling);
 *   0x28BB — ONE plane: only plane 0 is read from the source, the other three
 *            screen planes remain (this is how the sprite lands on the background);
 *   0x273D — by mask: `dest = (dest & ~(mask & srcOR)) | (src & mask)`, mask
 *            0x80 is rotated by (h&3)+1 bits per row;
 *   0x5063 — output by planes (4 passes of "mask + full plane");
 *            for the final picture this is the usual full-frame output;
 *   0x2A26 / 0x2A77 — NOT output but erasing: fill planes 0..2 / only plane 3
 *            with zeros (sprite blinking).
 *
 * The event table is generated by:
 *   & $PY tools\openscenes.py --emit-events port\uw2_splash_events.c */

enum {
    UW2_SPLASH_EV_BLIT = 0,   /* 0x3CE: 4 planes, mode in the mode field           */
    UW2_SPLASH_EV_PLANE = 1,  /* 0x28BB: one plane; mode = (source<<4)|dest */
    UW2_SPLASH_EV_MASK = 2,   /* 0x273D: by mask (transparency by zeros)        */
    UW2_SPLASH_EV_OPAQUE = 3, /* 0x5063: by planes (result — full frame)     */
    UW2_SPLASH_EV_CLEAR = 4,  /* 0x2A26/0x2A77: fill with zeros (mode = planes) */
    UW2_SPLASH_EV_PAUSE = 5,  /* 0x4608: `mov ax,N; call 0x4608` — pause, w = N   */
    UW2_SPLASH_EV_WAIT = 6,   /* 0x4DC7: wait for pause — end of an animation STEP */
    UW2_SPLASH_EV_GRAB = 7,   /* 0x29C6: snapshot of a screen area into a buffer */
    UW2_SPLASH_EV_RESTORE = 8,/* restore a screen area from the snapshot (0x5063/0x3CE) */
    UW2_SPLASH_EV_PALETTE = 9,/* call 0x4BE8: mode = palette array record 0..13 */
    UW2_SPLASH_EV_CLEAR_SCREEN = 10, /* 0x808: fill the screen with zeros (rep stosw)   */
    UW2_SPLASH_EV_BLACK_CLEAR = 11   /* 0x51E6: fade to black + clear    */
};

/* mode of the UW2_SPLASH_EV_PLANE event: high nibble — SOURCE PLANE,
 * low nibble — destination plane. The code of scene 4 passes `off = frame*size + k`
 * (`mov ax,si; and al,7; … mul 0x3720; mov cx,si; and cx,3; add ax,cx`) —
 * the low two bits of the offset are the source plane number — and the token of
 * the first argument (0xE000) sets the destination. */
#define UW2_SPLASH_PLANE_MODE(src, dst) ((uint8_t)(((src) << 4) | (dst)))

typedef struct {
    uint8_t kind;
    uint8_t part;    /* archive part; 0xFF — frame is chosen by size */
    uint8_t frame;   /* frame; 0xFF — by size */
    uint8_t mode;    /* mode 0..4 | plane number | plane mask */
    int16_t x;
    int16_t y;
    int16_t w;
    int16_t h;
} uw2_splash_event;

/* Scene script 0..12 (generated from code); NULL/0 — no scene. */
const uw2_splash_event *uw2_splash_scene_events(int scene, size_t *count);

/* Execute an event on canvas cw x ch. The frame is taken from the playlist:
 * by (part, frame), or if part == 0xFF — by size (w, h). */
int uw2_splash_draw_event(uint8_t *canvas, int cw, int ch,
                          const uw2_splash_event *ev,
                          const uw2_splash_playlist *pl);

/* Primitives (for tests and for those who need a single path without a script). */
int uw2_splash_blit4(uint8_t *canvas, int cw, int ch,
                     const uw2_splash_item *it, int x, int y, int w, int h,
                     int mode);
int uw2_splash_blit_plane(uint8_t *canvas, int cw, int ch,
                          const uw2_splash_item *it, int x, int y, int w, int h,
                          int src_plane, int dest_plane);
int uw2_splash_blit_masked(uint8_t *canvas, int cw, int ch,
                           const uw2_splash_item *it, int x, int y, int w, int h);
void uw2_splash_clear_rect(uint8_t *canvas, int cw, int ch,
                           int x, int y, int w, int h, int planes);

/* Snapshot of a screen area and restoring it back (0x29C6 / output from the snapshot).
 * In the game scene 3 snapshots a 240x208 area, temporarily puts an overlay on it,
 * and then restores the snapshot. There is one snapshot (in the game — one buffer). */
int uw2_splash_grab(uint8_t *canvas, int cw, int ch,
                    int x, int y, int w, int h);
int uw2_splash_restore(uint8_t *canvas, int cw, int ch,
                       int x, int y, int w, int h);

/* How many pictures are in the scene and the index of the nth picture's cell in
 * the common table (SIZE_MAX if there is no such cell). */
size_t uw2_splash_scene_pictures(int scene);
size_t uw2_splash_scene_count(void);
size_t uw2_splash_picture_cells(int scene, int picture);
size_t uw2_splash_picture_cell(int scene, int picture, size_t nth);

/* Playback order: step n -> scene number (0..11, then 12, then 0 again). */
int uw2_splash_cycle_scene(size_t step);

/* ------------------------------------------------------------------ */
/* Scene script: frame order and palette — from the game code.            */
/* ------------------------------------------------------------------ */
/* In the game a scene is not "a set of screens" but ONE screen onto which
 * frames are laid one after another: first the background, then on top — the
 * character and small animated sprites (blinking, a rotating revolver). The order
 * comes from the scene code (`tools/openscenes.py --timeline`), the geometry —
 * from the cell table above. Therefore there are two queries here: how many steps
 * are in the scene and which frame (part, record) is drawn at step n.             */

/* How many step-frames are in the scene (0 — the scene is empty). */
size_t uw2_splash_scene_steps(int scene);

/* Frame of step nth: fills part/frame; 0 — no step. */
int uw2_splash_scene_step(int scene, size_t nth, int *part, int *frame);

/* Scene palette — an OPEN.EXE palette array record (DS:0x00F8 + n*0x30):
 * the palette in effect at the scene's first frame (`openscenes.py --json`,
 * field palette_at_first_blit). Record 11 (all colors black) is a transition
 * "to black", so instead of it the previous working palette is taken:
 * thus scenes 0..2 and 11 are not drawn black on black [G].
 * ATTENTION: this is a simplification; the exact model is palette changes by
 * events (uw2_splash_scene_pal_event below, session 7). */
int uw2_splash_scene_palette(int scene);

/* ------------------------------------------------------------------ */
/* Palette changes within the scene (exact model, session 7) [F]            */
/* ------------------------------------------------------------------ */
/* `call 0x4BE8` in OPEN.EXE is not "set the palette" but a FADE STEP toward
 * the table: the code calls it in a loop while AX != 0 (`or ax,ax; jne`).
 * The table is set by `lea bx,[address]`, address = DS:0x00F8 + 0x30*index.
 *
 * Fully analyzed: 31 palette-setup sites in OPEN.EXE, 23 of them inside the
 * 13 scene procedures (the rest in initialization: 9, 10, 11 — going to black
 * before the playback loop). Scenes 4..11 call helper `0x51E6` at the end
 * ("fade to black + clear the screen"); scenes 0..3 and 12 do not.
 * The playback loop (`0x7DE0`) does NOT set the palette at all, so the palette
 * of scene 0 is inherited: on the first pass it is black (11) from initialization,
 * on repeats — 13 from the title (scene 12 sets 11, then 13).
 *
 * Table source: `tools/openscenes.py --json work/op/scenes7.json`,
 * `kind="palette"` events in code order (see splash-intro.md §12). */
#define UW2_SPLASH_MAX_PAL_EVENTS 4u

typedef struct {
    uint8_t after_blits;    /* how many scene frames have been drawn */
    int8_t palette;         /* OPEN.EXE palette array record (0..13) */
} uw2_splash_pal_event;

/* How many palette changes are in the scene (0 — the scene does not set a palette, it inherits one). */
size_t uw2_splash_scene_pal_events(int scene);

/* Change nth: 1 — filled, 0 — no such change. */
int uw2_splash_scene_pal_event(int scene, size_t nth, uw2_splash_pal_event *out);

/* The scene fades the screen to black at the end (call to helper `0x51E6`): scenes 4..11. */
int uw2_splash_scene_ends_black(int scene);

/* Frame geometry (part, record) in the scene — a pointer into the cell table;
 * NULL if no such pair is in the table. */
const uw2_splash_cell *uw2_splash_cell_for(int scene, int part, int frame);

/* Point for a frame of size w x h from the arguments of `call 0x3CE`
 * blocks (tools/openscenes.py). nth — the number of the frame of this size
 * within the scene: if there are several points (a moving sprite), they are
 * cycled in order. Returns 1 if a point was found. */
int uw2_splash_blit_place(int scene, int w, int h, size_t nth, int *x, int *y);

/* ------------------------------------------------------------------ */
/* Ready-made scene storyboard: one order for the window and for the dump.       */
/* ------------------------------------------------------------------ */

/* Draw order of scene frames: the largest frame (background) first,
 * the rest in cell table order (stable sort by area).
 * Fills order[] and returns the number of steps (at most max). */
size_t uw2_splash_scene_order(int scene, const uw2_splash_playlist *pl,
                              size_t *order, size_t max);

/* Step cell with the point already substituted: from the cell table, otherwise
 * from blits[] (uw2_splash_blit_place). 0 — no step (nothing to draw). */
int uw2_splash_step_cell(int scene, const uw2_splash_playlist *pl, size_t step,
                         uw2_splash_cell *out);

/* Scene durations from the code (`mov ax,N; call 0x4608`): step_unit — pause between
 * animation frames, end_unit — holding the scene at the end. 0 — no pauses in the code. */
void uw2_splash_scene_timing(int scene, int *step_unit, int *end_unit);

/* Find the frame of part part with number frame in the parsed archive; NULL if none. */
const uw2_splash_item *uw2_splash_find(const uw2_splash_playlist *pl,
                                       int part, int frame);

/* Find the first frame of a matching size (for frames whose number comes from
 * scene tables in the code: DS:0x49E, 0x744, etc.). */
const uw2_splash_item *uw2_splash_find_size(const uw2_splash_playlist *pl,
                                            int w, int h);

/* Blit one frame at the cell point (x<0/y<0 - centered), does not clear the background. */
int uw2_splash_draw_cell(const uw2_splash_cell *cell, const uw2_splash_playlist *pl,
                         uint8_t *canvas, int cw, int ch);

/* Whole picture: the canvas is cleared, then all its layers are drawn.
 * Returns the number of blitted frames (0 — no picture). */
size_t uw2_splash_compose_picture(int scene, int picture,
                                  const uw2_splash_playlist *pl,
                                  uint8_t *canvas, int cw, int ch);

#endif /* UW2_SCREEN_H */

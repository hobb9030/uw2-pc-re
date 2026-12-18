/* uw2_select.c - character selection screen: game data and rasterization.
 *
 * Code and number analysis — in the header of uw2_select.h and notes/findings/start-menu.md §6.2.
 * Here only the port: position table, 64x80 frame hit-testing, composition.
 */
#include "uw2_select.h"

#include <string.h>

#include "uw2_font.h"      /* UW2_DS_OFFSET: image = DS + 0x36570 */

/* Table DS:0xA710 (image 0x40C80). Values are read from the image by the test. */
static const uw2_select_slot g_slots[UW2_SELECT_HEROES] = {
    { 56u, 184u },   /* 0 Joao     */
    { 104u, 280u },  /* 1 Catalina */
    { 184u, 56u },   /* 2 Otto     */
    { 280u, 80u },   /* 3 Ernst    */
    { 328u, 256u },  /* 4 Pietro   */
    { 512u, 168u },  /* 5 Ali      */
};

const uw2_select_slot *uw2_select_slots(void)
{
    return g_slots;
}

int uw2_select_read_slots(const uint8_t *image, size_t size,
                          uw2_select_slot out[UW2_SELECT_HEROES], uw2_err *err)
{
    size_t base;

    if (image == 0 || out == 0) {
        uw2_err_set(err, "position table: no buffer");
        return 0;
    }
    /* DS offset -> offset in the image: image = DS + 0x36570 (docs/02 §4.1). */
    base = (size_t)UW2_DS_OFFSET + (size_t)UW2_SELECT_SLOTS_DS;
    if (size < base + UW2_SELECT_HEROES * UW2_SELECT_SLOT_BYTES) {
        uw2_err_set(err, "position table: image %lu B, need %lu B",
                    (unsigned long)size,
                    (unsigned long)(base + UW2_SELECT_HEROES * UW2_SELECT_SLOT_BYTES));
        return 0;
    }
    for (unsigned i = 0u; i < UW2_SELECT_HEROES; i++) {
        const uint8_t *p = image + base + i * UW2_SELECT_SLOT_BYTES;

        out[i].x = (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
        out[i].y = (uint16_t)(p[2] | ((uint16_t)p[3] << 8));
    }
    return 1;
}

void uw2_select_box(unsigned hero, int *x, int *y, int *w, int *h)
{
    if (hero >= UW2_SELECT_HEROES) {
        return;
    }
    if (x != 0) {
        *x = (int)g_slots[hero].x;
    }
    if (y != 0) {
        *y = (int)g_slots[hero].y;
    }
    if (w != 0) {
        *w = UW2_SELECT_PORTRAIT_W;
    }
    if (h != 0) {
        *h = UW2_SELECT_PORTRAIT_H;
    }
}

int uw2_select_hit(int x, int y)
{
    for (unsigned i = 0u; i < UW2_SELECT_HEROES; i++) {
        const int bx = (int)g_slots[i].x;
        const int by = (int)g_slots[i].y;

        if (x >= bx && x < bx + UW2_SELECT_PORTRAIT_W &&
            y >= by && y < by + UW2_SELECT_PORTRAIT_H) {
            return (int)i;
        }
    }
    return -1;
}

static void put(uint8_t *canvas, int cw, int ch, int x, int y, uint8_t color)
{
    if (x < 0 || y < 0 || x >= cw || y >= ch) {
        return;
    }
    canvas[(size_t)y * (size_t)cw + (size_t)x] = color;
}

int uw2_select_draw(uint8_t *canvas, int canvas_w, int canvas_h,
                    const uint8_t *background,
                    const uint8_t *const portraits[UW2_SELECT_HEROES])
{
    if (canvas == 0 || canvas_w < 640 || canvas_h < 400) {
        return 0;
    }
    /* Background — record 1 of GRAPH2.DAT, drawn at (0,0) (`bx=1; ax=dx=0`). */
    if (background != 0) {
        memcpy(canvas, background, (size_t)640 * 400);
    } else {
        memset(canvas, 0, (size_t)640 * 400);
    }
    if (portraits == 0) {
        return 1;
    }
    /* Six portraits: record KAO = hero number, position from DS:0xA710. */
    for (unsigned i = 0u; i < UW2_SELECT_HEROES; i++) {
        const uint8_t *p = portraits[i];
        int bx;
        int by;

        if (p == 0) {
            continue;
        }
        bx = (int)g_slots[i].x;
        by = (int)g_slots[i].y;
        for (int row = 0; row < UW2_SELECT_PORTRAIT_H; row++) {
            for (int col = 0; col < UW2_SELECT_PORTRAIT_W; col++) {
                put(canvas, canvas_w, canvas_h, bx + col, by + row,
                    (uint8_t)(p[row * UW2_SELECT_PORTRAIT_W + col] & 0x07u));
            }
        }
    }
    return 1;
}

void uw2_select_mark(uint8_t *canvas, int canvas_w, int canvas_h, int hero)
{
    int x;
    int y;
    int w;
    int h;
    int i;

    if (canvas == 0 || hero < 0 || (unsigned)hero >= UW2_SELECT_HEROES) {
        return;
    }
    uw2_select_box((unsigned)hero, &x, &y, &w, &h);
    for (i = 0; i < w; i++) {
        put(canvas, canvas_w, canvas_h, x + i, y - 1, 15u);
        put(canvas, canvas_w, canvas_h, x + i, y + h, 15u);
    }
    for (i = 0; i < h; i++) {
        put(canvas, canvas_w, canvas_h, x - 1, y + i, 15u);
        put(canvas, canvas_w, canvas_h, x + w, y + i, 15u);
    }
}

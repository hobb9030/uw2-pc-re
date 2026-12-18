/* uw2_yesno.c - YES/NO frame: logic and rendering. Facts and addresses are in uw2_yesno.h. */
#include "uw2_yesno.h"

#include <string.h>

#define YESNO_XOR 7u     /* cursor and outline color: 7 via XOR (mode 0x107) */

static int clamp_int(int v, int lo, int hi)
{
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

static void put_xor(uint8_t *canvas, int cw, int ch, int x, int y)
{
    if (canvas == NULL || x < 0 || x >= cw || y < 0 || y >= ch) {
        return;
    }
    canvas[(size_t)y * (size_t)cw + (size_t)x] ^= YESNO_XOR;
}

void uw2_yesno_init(uw2_yesno *m, int x, int y)
{
    if (m == NULL) {
        return;
    }
    memset(m, 0, sizeof *m);
    m->x = x & ~7;                       /* x is drawn per column (`0x18F5A`) */
    m->y = clamp_int(y, 0, UW2_YESNO_MAX_Y);
    m->x = clamp_int(m->x, 0, UW2_YESNO_MAX_X);
    m->choice = UW2_YESNO_HIT_YES;       /* defaults to YES (`0x1978E`) */
    m->hold_hit = UW2_YESNO_HIT_NONE;
    m->drag_x = m->x;
    m->drag_y = m->y;
}

void uw2_yesno_place_default(uw2_yesno *m, int left, int right, int y)
{
    int x;

    if (m == NULL) {
        return;
    }
    /* `0x197A1`: x = (left + right - 10) * 4 — below the question text */
    x = (left + right - 10) * 4;
    uw2_yesno_init(m, x, y);
}

int uw2_yesno_hit(const uw2_yesno *m, int px, int py)
{
    int dx;
    int dy;
    int col;
    int row;

    if (m == NULL) {
        return UW2_YESNO_HIT_NONE;
    }
    dx = px - m->x;
    dy = py - m->y;
    col = px & ~7;                       /* cursor and hit tests are per column */
    if (col < m->x) {
        col = m->x;
    }
    dx = col - m->x;
    if (dy >= 0 && dy < UW2_YESNO_STRIP_H && dx >= 0 && dx < UW2_YESNO_W) {
        return UW2_YESNO_HIT_STRIP;       /* top 16 rows drag the window */
    }
    row = py - m->y;
    if (row >= UW2_YESNO_BTN_Y0 && row < UW2_YESNO_BTN_Y1) {
        if (dx >= UW2_YESNO_YES_X0 && dx < UW2_YESNO_YES_X1) {
            return UW2_YESNO_HIT_YES;
        }
        if (dx >= UW2_YESNO_NO_X0 && dx < UW2_YESNO_NO_X1) {
            return UW2_YESNO_HIT_NO;
        }
    }
    return UW2_YESNO_HIT_NONE;
}

int uw2_yesno_keypress(uw2_yesno *m, uw2_yesno_key key)
{
    if (m == NULL) {
        return -1;
    }
    switch (key) {
    case UW2_YESNO_KEY_LEFT:
    case UW2_YESNO_KEY_RIGHT:
        /* two buttons in a row: left/right (and 4/6) just change the selection */
        m->choice = (m->choice == UW2_YESNO_HIT_YES) ? UW2_YESNO_HIT_NO
                                                     : UW2_YESNO_HIT_YES;
        return -1;
    case UW2_YESNO_KEY_ENTER:
        return (m->choice == UW2_YESNO_HIT_YES) ? 1 : 0;
    case UW2_YESNO_KEY_ESCAPE:
    case UW2_YESNO_KEY_NO_KEY:
        return 0;                        /* Esc/0 answer NO */
    default:
        return -1;
    }
}

void uw2_yesno_press(uw2_yesno *m, int px, int py)
{
    const int hit = uw2_yesno_hit(m, px, py);

    if (m == NULL) {
        return;
    }
    m->hold_hit = hit;
    if (hit == UW2_YESNO_HIT_STRIP) {
        m->dragging = 1;
        m->drag_off_x = px - m->x;
        m->drag_off_y = py - m->y;
        m->drag_x = m->x;
        m->drag_y = m->y;
        m->outline = 0;
    } else if (hit == UW2_YESNO_HIT_YES || hit == UW2_YESNO_HIT_NO) {
        /* selection follows the pointer while the button is held (`0x1924A`) */
        m->choice = hit;
    }
}

int uw2_yesno_move(uw2_yesno *m, int px, int py)
{
    int nx;
    int ny;

    if (m == NULL || !m->dragging) {
        return 0;
    }
    /* "pointer minus offset": a part does not move if the pointer has not
     * passed it; clamp (496, 344); x is per column (`0x19015–0x1906D`) */
    nx = px - m->drag_off_x;
    ny = py - m->drag_off_y;
    if (nx < 0) {
        nx = 0;
    }
    if (ny < 0) {
        ny = 0;
    }
    nx = clamp_int(nx & ~7, 0, UW2_YESNO_MAX_X);
    ny = clamp_int(ny, 0, UW2_YESNO_MAX_Y);
    if (nx == m->drag_x && ny == m->drag_y && m->outline) {
        return 0;
    }
    m->drag_x = nx;
    m->drag_y = ny;
    m->outline = 1;
    return 1;
}

int uw2_yesno_release(uw2_yesno *m, int px, int py)
{
    int hit;

    if (m == NULL) {
        return -1;
    }
    if (m->dragging) {
        /* the window moves to a new place; releasing does NOT answer (`0x19169`) */
        m->x = clamp_int(m->drag_x & ~7, 0, UW2_YESNO_MAX_X);
        m->y = clamp_int(m->drag_y, 0, UW2_YESNO_MAX_Y);
        m->dragging = 0;
        m->outline = 0;
        m->hold_hit = UW2_YESNO_HIT_NONE;
        return -1;
    }
    hit = uw2_yesno_hit(m, px, py);
    m->hold_hit = UW2_YESNO_HIT_NONE;
    if (hit == UW2_YESNO_HIT_YES) {
        m->choice = UW2_YESNO_HIT_YES;
        return 1;
    }
    if (hit == UW2_YESNO_HIT_NO) {
        m->choice = UW2_YESNO_HIT_NO;
        return 0;
    }
    return -1;                            /* released outside — nothing */
}

static void blit_art(uint8_t *canvas, int cw, int ch, const uint8_t *art, int aw,
                     int ah, int x, int y)
{
    for (int row = 0; row < ah; ++row) {
        const int dy = y + row;

        if (dy < 0 || dy >= ch) {
            continue;
        }
        for (int col = 0; col < aw; ++col) {
            const int dx = x + col;

            if (dx < 0 || dx >= cw) {
                continue;
            }
            canvas[(size_t)dy * (size_t)cw + (size_t)dx] = art[row * aw + col];
        }
    }
}

int uw2_yesno_draw(uint8_t *canvas, int cw, int ch, const uint8_t *art, int aw,
                   int ah, const uw2_yesno *m)
{
    int bx;
    int by;
    int x0;
    int x1;
    int outline_x;
    int outline_y;

    if (canvas == NULL || art == NULL || m == NULL || aw <= 0 || ah <= 0) {
        return 0;
    }
    blit_art(canvas, cw, ch, art, aw, ah, m->x, m->y);
    /* cursor: 48x20 of the selected answer's button, color 7 via XOR (`0x18704`) */
    bx = (m->choice == UW2_YESNO_HIT_YES) ? m->x + UW2_YESNO_YES_X0
                                          : m->x + UW2_YESNO_NO_X0;
    by = m->y + UW2_YESNO_BTN_Y0;
    for (int row = 0; row < UW2_YESNO_BTN_Y1 - UW2_YESNO_BTN_Y0; ++row) {
        for (int col = 0; col < UW2_YESNO_YES_X1 - UW2_YESNO_YES_X0; ++col) {
            put_xor(canvas, cw, ch, bx + col, by + row);
        }
    }
    /* drag outline: a 144x56 frame at (drag_x, drag_y) (`0x19015`);
     * in indices this is XOR with color 7 on the rectangle border */
    if (m->dragging && m->outline) {
        outline_x = m->drag_x;
        outline_y = m->drag_y;
        x0 = outline_x;
        x1 = outline_x + UW2_YESNO_W - 1;
        for (int col = 0; col < UW2_YESNO_W; ++col) {
            put_xor(canvas, cw, ch, x0 + col, outline_y);
            put_xor(canvas, cw, ch, x0 + col, outline_y + UW2_YESNO_H - 1);
        }
        for (int row = 0; row < UW2_YESNO_H; ++row) {
            put_xor(canvas, cw, ch, x0, outline_y + row);
            put_xor(canvas, cw, ch, x1, outline_y + row);
        }
    }
    return 1;
}

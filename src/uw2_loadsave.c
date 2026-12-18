/* uw2_loadsave.c - "Load/Save Game" screen: 10 slots from the file header.
 *
 * Addresses and constants — in the `uw2_loadsave.h` header; report with commands —
 * `notes/findings/load-save.md`.
 */
#include "uw2_loadsave.h"

#include <stdio.h>
#include <string.h>

unsigned uw2_ls_read(const uw2_save *save, uw2_ls_entry out[UW2_LS_SLOTS])
{
    unsigned occupied = 0;
    unsigned i;

    if (save == NULL || out == NULL || save->data == NULL) {
        return 0;
    }
    memset(out, 0, sizeof(*out) * UW2_LS_SLOTS);
    for (i = 0; i < UW2_LS_SLOTS; i++) {
        uw2_ls_entry *e = &out[i];
        const size_t at = 1u + (size_t)i * UW2_SAVE_LABEL_STEP;

        e->index = i;
        /* header: 12 B tag, +12 port, +13 hero; free slot — zeros */
        if (at + 12u <= save->size) {
            memcpy(e->label, save->data + at, 12u);
            e->label[12] = '\0';
        }
        if (at + 15u <= save->size) {
            e->hdr_port = save->data[at + 12u];
            e->hero = save->data[at + 13u];
        }
        e->occupied = (save->data[at] != 0u) ? 1u : 0u;
        if (e->occupied) {
            uw2_save_slot_info si;

            memset(&si, 0, sizeof si);
            if (uw2_save_slot(save, i, &si)) {
                e->port = si.port;
                e->year = si.year;
                e->month = si.month;
                e->day = si.day;
                e->tick = si.tick;
                e->hour = si.hour;
                e->minute = si.minute;
                e->gold = si.gold;
            }
            ++occupied;
        }
    }
    return occupied;
}

int uw2_ls_row_at(int y)
{
    if (y < (int)(UW2_LS_ROW_TOP * UW2_LS_ROW_STEP)) {
        return -1;
    }
    {
        const int idx = (y - (int)(UW2_LS_ROW_TOP * UW2_LS_ROW_STEP)) /
                        (int)UW2_LS_ROW_STEP;

        return (idx >= 0 && idx < (int)UW2_LS_SLOTS) ? idx : -1;
    }
}

unsigned uw2_ls_message(const uw2_ls_entry *e, uw2_ls_mode mode)
{
    if (e == NULL) {
        return UW2_LS_MSG_EMPTY;
    }
    if (!e->occupied) {
        return UW2_LS_MSG_EMPTY;
    }
    return (mode == UW2_LS_MODE_SAVE) ? UW2_LS_MSG_SAVE : UW2_LS_MSG_LOAD;
}

/* One list row. */
static void draw_row(const uw2_font *font, uint8_t *canvas, int w, int h,
                     const uw2_ls_entry *e, int y, int selected)
{
    char line[40];
    int col = (int)(UW2_LS_ROW_X1 / 8u);      /* 21 */
    int x;

    /* highlight of the selected row — a color 0 bar (as in the `0x13F86` menu) */
    if (selected) {
        for (int py = y; py < y + (int)UW2_LS_ROW_STEP; py++) {
            for (int px = (int)UW2_LS_ROW_X1; px < (int)UW2_LS_ROW_X2; px++) {
                if (px >= 0 && px < w && py >= 0 && py < h) {
                    canvas[(size_t)py * (size_t)w + (size_t)px] = 0u;
                }
            }
        }
    }
    if (!e->occupied) {
        (void)snprintf(line, sizeof line, "%u. --------", e->index + 1u);
    } else {
        (void)snprintf(line, sizeof line, "%u. %s  %02u:%02u  port %u  %lu",
                       e->index + 1u, e->label, e->hour, e->minute, e->port,
                       (unsigned long)e->gold);
    }
    if (!font) {
        return;
    }
    x = col * UW2_FONT_W;
    for (const char *p = line; *p != '\0'; ++p, x += UW2_FONT_W) {
        if (x + UW2_FONT_W > (int)UW2_LS_ROW_X2) {
            break;
        }
        uw2_font_draw_char_index(font, canvas, w, h, x, y + 0, (unsigned char)*p,
                                 selected ? 7u : 0u);
    }
}

unsigned uw2_ls_draw(const uw2_font *font, const uw2_panel_tiles *tiles,
                     uint8_t *canvas, int w, int h, const uw2_ls_entry *entries,
                     int cursor, int have_font)
{
    unsigned drawn = 0;

    (void)tiles;
    if (canvas == NULL || entries == NULL) {
        return 0;
    }
    for (unsigned i = 0; i < UW2_LS_SLOTS; i++) {
        const int y = (int)((i + UW2_LS_ROW_TOP) * UW2_LS_ROW_STEP);

        draw_row(have_font ? font : NULL, canvas, w, h, &entries[i], y,
                 (int)i == cursor);
        ++drawn;
    }
    return drawn;
}

void uw2_ls_draw_confirm(const uw2_font *font, const uw2_panel_tiles *tiles,
                         uint8_t *canvas, int w, int h, const uw2_ls_entry *e,
                         uw2_ls_mode mode, const char *text)
{
    uw2_dlg_rect box;
    unsigned msg;
    int col;
    int y;

    if (canvas == NULL) {
        return;
    }
    msg = uw2_ls_message(e, mode);
    if (msg == UW2_LS_MSG_EMPTY) {
        col = (int)UW2_LS_EMPTY_COL;
        y = (int)UW2_LS_CONF_Y;
        box.x = (int16_t)UW2_LS_EMPTY_COL;
        box.y = (int16_t)UW2_LS_CONF_Y;
        box.w = (int16_t)UW2_LS_EMPTY_W;
    } else {
        col = (int)UW2_LS_CONF_COL;
        y = (int)UW2_LS_CONF_Y;
        box.x = (int16_t)UW2_LS_CONF_COL;
        box.y = (int16_t)UW2_LS_CONF_Y;
        box.w = (int16_t)UW2_LS_CONF_W;
    }
    box.h = (int16_t)UW2_LS_CONF_H;
    if (tiles != NULL) {
        (void)uw2_panel_draw(canvas, w, h, tiles, &box);
    }
    if (text != NULL && font != NULL) {
        uw2_text_cursor cur;
        const int tx = (msg == UW2_LS_MSG_EMPTY) ? (int)UW2_LS_EMPTY_TEXT_COL * 8
                                                 : (int)UW2_LS_CONF_TEXT_COL * 8;

        uw2_text_cursor_init(&cur, tx / 8, (int)(box.x + box.w) - 2,
                             UW2_TEXT_LINE_HEIGHT, tx / 8, (int)(box.y + 16));
        (void)uw2_font_draw_text_index(font, canvas, w, h, &cur, text);
    }
    (void)col;
    (void)y;
}

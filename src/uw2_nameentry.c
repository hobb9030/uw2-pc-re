/* uw2_nameentry.c - name and surname entry (keyboard window 0x30DDA).
 *
 * Ported: 0x30BD5 (geometry of 66 elements), 0x30B5A (labels and title),
 * 0x30CA0 (input line), 0x30D11 (add character), 0x30D5D (special keys),
 * 0x30F30 (hint window). Addresses and commands — notes/findings/new-game.md §4, §8.
 */
#include "uw2_nameentry.h"

#include <string.h>

/* Field prompts: DS:0xBAFA "First name?", DS:0xBB06 "Last name? " (including
 * the trailing space — it is present in the image). */
static const char *const k_prompts[4] = {
    "First name?",
    "Last name? ",
    "Ship name?",
    "Port name?"
};

void uw2_ne_item_rect(unsigned item, int *x, int *y, int *w, int *h)
{
    int rx = 0;
    int ry = 0;
    int rw = 0;
    int rh = 0;

    if (item < UW2_NE_SPECIAL) {
        /* i < 4: `x = i*0x30 + 0x10`, width 0x28, `y = 0x10`, height 0x10 */
        rx = UW2_NE_SPECIAL_X0 + UW2_NE_SPECIAL_STEP * (int)item;
        ry = UW2_NE_SPECIAL_Y;
        rw = UW2_NE_SPECIAL_W;
        rh = UW2_NE_SPECIAL_H;
    } else if (item < UW2_NE_ITEMS) {
        const unsigned k = item - UW2_NE_ITEM_FIRST_CHAR;

        /* `di = ((i-4)/12 + 2) << 4`, `x = ((i-4) % 12) << 4` + 0x10, width 8 */
        rx = UW2_NE_CHAR_X0 + UW2_NE_CHAR_STEP * (int)(k % UW2_NE_CHAR_COLS);
        ry = UW2_NE_CHAR_Y0 + UW2_NE_CHAR_STEP * (int)(k / UW2_NE_CHAR_COLS);
        rw = UW2_NE_CHAR_W;
        rh = UW2_NE_CHAR_H;
    }
    if (x != NULL) {
        *x = rx;
    }
    if (y != NULL) {
        *y = ry;
    }
    if (w != NULL) {
        *w = rw;
    }
    if (h != NULL) {
        *h = rh;
    }
}

int uw2_ne_item_for_char(int ch)
{
    /* 0x30E71…0x30EBC: '0'..'9' -> -0x2C (4..13), 'A'..'Z' -> -0x33 (14..39),
     * 'a'..'z' -> -0x39 (40..65) */
    if (ch >= '0' && ch <= '9') {
        return (int)UW2_NE_ITEM_FIRST_CHAR + (ch - '0');
    }
    if (ch >= 'A' && ch <= 'Z') {
        return (int)UW2_NE_ITEM_FIRST_CHAR + 10 + (ch - 'A');
    }
    if (ch >= 'a' && ch <= 'z') {
        return (int)UW2_NE_ITEM_FIRST_CHAR + 10 + 26 + (ch - 'a');
    }
    return -1;
}

int uw2_ne_char_for_item(unsigned item)
{
    /* 0x30DAF…0x30DD0: item + 0x2C / + 0x33 / + 0x39 */
    if (item >= UW2_NE_ITEMS) {
        return 0;
    }
    if (item >= UW2_NE_ITEM_FIRST_CHAR + 10u + 26u) {
        return 'a' + (int)(item - (UW2_NE_ITEM_FIRST_CHAR + 10u + 26u));
    }
    if (item >= UW2_NE_ITEM_FIRST_CHAR + 10u) {
        return 'A' + (int)(item - (UW2_NE_ITEM_FIRST_CHAR + 10u));
    }
    if (item >= UW2_NE_ITEM_FIRST_CHAR) {
        return '0' + (int)(item - UW2_NE_ITEM_FIRST_CHAR);
    }
    return 0;
}

void uw2_ne_init(uw2_ne_entry *e, int max_len)
{
    if (e == NULL) {
        return;
    }
    memset(e, 0, sizeof(*e));
    e->max_len = (max_len > 0 && max_len <= UW2_NG_NAME_MAX) ? max_len
                                                            : UW2_NG_NAME_MAX;
}

uw2_ne_result uw2_ne_apply(uw2_ne_entry *e, const uw2_ne_key *key)
{
    int ch = 0;

    if (e == NULL || key == NULL || e->done) {
        return UW2_NE_RESULT_NONE;
    }
    switch (key->kind) {
    case UW2_NE_KEY_ESC:
        /* 0x30D5D: choice 0 -> `mov al,2; retf` (Esc), 0x30FCE -> default name */
        e->done = 1;
        e->cancelled = 1;
        return UW2_NE_RESULT_CANCEL;
    case UW2_NE_KEY_ENTER:
        /* 0x30D5D: choice 1 -> `mov al,1; retf` */
        e->done = 1;
        return UW2_NE_RESULT_ACCEPT;
    case UW2_NE_KEY_DEL:
        /* 0x30D7C: if there is something to erase — `dec [0BF88h]`, erase and
        * `dec` once more (0x30D83…0x30D96) */
        if (e->len > 0) {
            e->len--;
            e->text[e->len] = '\0';
            return UW2_NE_RESULT_EDITED;
        }
        return UW2_NE_RESULT_NONE;
    case UW2_NE_KEY_SPACE:
        ch = ' ';
        break;
    case UW2_NE_KEY_CHAR:
        ch = key->ch;
        break;
    case UW2_NE_KEY_NONE:
    default:
        return UW2_NE_RESULT_NONE;
    }
    /* 0x30D11: `if ([0BF88h] < [0BF7Ch])` — length below the limit */
    if (e->len < e->max_len) {
        e->text[e->len] = (char)ch;
        e->len++;
        e->text[e->len] = '\0';
        return UW2_NE_RESULT_EDITED;
    }
    return UW2_NE_RESULT_NONE;
}

void uw2_ne_prompt_rect(int n, uw2_dlg_rect *box)
{
    int col;
    int w8;

    if (box == NULL) {
        return;
    }
    if (n < 0) {
        n = 0;
    }
    /* 0x30F38…0x30F40: `ax = 0x1D - di` -> [0xBF8C] (TEXT COLUMN of the prompt);
 * [0xBF8E] = 0x130 (row 304 — the input row is there too) */
    col = (int)UW2_NE_WINDOW_W8 - n;
    /* 0x30F4F…0x30F57: `ax = di+6; dx = 17; lcall 0:4B5Bh` — max(n+6, 17) */
    w8 = n + (int)UW2_NE_PROMPT_BIAS;
    if (w8 < (int)UW2_NE_PROMPT_MIN_W) {
        w8 = (int)UW2_NE_PROMPT_MIN_W;
    }
    /* 0x30F5E: the window is placed at `col - 3` (18 when n = 8), text at `col` (21) */
    box->x = (uint16_t)(col - UW2_NE_PROMPT_MARGIN);
    box->y = (uint16_t)UW2_NE_PROMPT_Y;
    box->w = (uint16_t)w8;
    box->h = (uint16_t)UW2_NE_PROMPT_H;
}

int uw2_ne_prompt_col(int n)
{
    if (n < 0) {
        n = 0;
    }
    return (int)UW2_NE_WINDOW_W8 - n;      /* [0xBF8C] */
}

const char *uw2_ne_prompt_text(unsigned field)
{
    return k_prompts[field & 3u];
}

/* Key-label row: we draw the MENU.DAT record as is (in record 31 the spaces
 * are arranged so that words land on keys with a 48 px step). */
static void draw_label_row(const uw2_font *font, uint8_t *canvas, int cw, int ch,
                           const uw2_text_bank *menu, size_t record, int col,
                           int y, int stop_at_tab)
{
    const char *raw;

    if (menu == NULL || record >= menu->rec_count) {
        return;
    }
    raw = uw2_text_at(menu, record, 0u);
    if (raw == NULL) {
        return;
    }
    for (size_t i = 0; raw[i] != '\0'; i++) {
        if (stop_at_tab && raw[i] == '\t') {
            break;
        }
        uw2_font_draw_char_index(font, canvas, cw, ch, (col + (int)i) * UW2_FONT_W, y,
                                 (unsigned char)raw[i], 0u);
    }
}

int uw2_ne_draw(uint8_t *canvas, int canvas_w, int canvas_h,
                const uw2_panel_tiles *tiles, const uw2_font *font,
                const uw2_text_bank *menu, const uw2_ne_entry *e, unsigned field)
{
    uw2_dlg_rect box;
    uw2_text_cursor cur;
    int prompt_col;
    int i;

    if (canvas == NULL || e == NULL) {
        return 0;
    }
    /* 1. keyboard window: `0x756C(0, 0, 29 columns, 160, style 1)` */
    box.x = (uint16_t)UW2_NE_WINDOW_X8;
    box.y = (uint16_t)UW2_NE_WINDOW_Y;
    box.w = (uint16_t)UW2_NE_WINDOW_W8;
    box.h = (uint16_t)UW2_NE_WINDOW_H;
    if (tiles != NULL && !uw2_panel_draw(canvas, canvas_w, canvas_h, tiles, &box)) {
        return 0;
    }
    if (font == NULL) {
        return 1;
    }
    /* 2. labels: MENU.DAT line 31 at (2, 16) — four keys with a 48 step */
    draw_label_row(font, canvas, canvas_w, canvas_h, menu, UW2_NE_MENU_SPECIAL_ROW, 2,
                   UW2_NE_SPECIAL_Y, 0);
    /* 3. six lines of MENU.DAT 32 at (2, 48 + 16*line): record = width byte,
 *    line-count byte and six lines of 12 characters («0 1 2 … B», «C … N», …) */
    if (menu != NULL && UW2_NE_MENU_CHAR_ROWS < menu->rec_count) {
        const uw2_text_record *rec = &menu->recs[UW2_NE_MENU_CHAR_ROWS];

        for (uint32_t k = 0; k < rec->count; k++) {
            const char *raw = uw2_text_at(menu, UW2_NE_MENU_CHAR_ROWS, k);

            if (raw == NULL) {
                continue;
            }
            for (size_t ci = 0; raw[ci] != '\0'; ci++) {
                uw2_font_draw_char_index(font, canvas, canvas_w, canvas_h,
                                         (2 + (int)ci) * UW2_FONT_W,
                                         UW2_NE_CHAR_Y0 + UW2_NE_CHAR_STEP * (int)k,
                                         (unsigned char)raw[ci], 0u);
            }
        }
    }
    /* 4. prompt window: `0x756C(29-n-3, 256, max(n+6,17) columns, 80, style 0)` */
    uw2_ne_prompt_rect(e->max_len, &box);
    prompt_col = uw2_ne_prompt_col(e->max_len);
    if (tiles != NULL) {
        (void)uw2_panel_draw(canvas, canvas_w, canvas_h, tiles, &box);
    }
    /* 5. prompt text at (`[0xBF8C]`, 272) — column 29-n, while the window is at 29-n-3 */
    uw2_text_cursor_init(&cur, prompt_col, prompt_col + (int)UW2_NE_WINDOW_W8, 0x10,
                         prompt_col, (int)UW2_NE_PROMPT_Y + (int)UW2_NE_PROMPT_TEXT_DY);
    (void)uw2_font_draw_text_index(font, canvas, canvas_w, canvas_h, &cur,
                                   uw2_ne_prompt_text(field));
    /* 6. input row: at (29-n-3+i, 312); the current position in color 5
 *    (`ESC C5_` from DS:0xBAEC), the rest in color 0 (DS:0xBAF4) */
    cur.step = 0;
    for (i = 0; i < e->max_len; i++) {
        const int x = (prompt_col + i) * UW2_FONT_W;
        const int y = (int)UW2_NE_PROMPT_Y + (int)UW2_NE_INPUT_DY;

        if (i < e->len) {
            uw2_font_draw_char_index(font, canvas, canvas_w, canvas_h, x, y,
                                     (unsigned char)e->text[i], 0u);
        } else {
            uw2_font_draw_char_index(font, canvas, canvas_w, canvas_h, x, y, '_',
                                     (i == e->len && !e->done) ? 5u : 0u);
        }
    }
    return 1;
}

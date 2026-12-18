/* uw2_newgame.c - hero confirmation frame (0x15DD0) and question sub-frame.
 *
 * Ported from MAIN.EXE: 0x15DD0 (frame), 0x15D79 (question), 0x15FF4 (name entry,
 * in uw2_nameentry.c), 0x15D4E (hero record), 0x16A9C (reading USERNAME.DAT).
 * Addresses, semantics, and verification commands — notes/findings/new-game.md §1–§4, §8.
 *
 * We draw into an INDEXED 640x400 canvas (color = palette index): this way palette
 * DS:0xA680 (the title palette, also the selection screen palette) applies in full —
 * the KAO portrait yields indices 0..7, frame tiles 0..15.
 */
#include "uw2_newgame.h"

#include <stdio.h>
#include <string.h>

/* DS base of the image: DS = paragraph 0x3657 (docs/02-target-binary.md §4.1). */
#define UW2_NG_DS_IMAGE 0x36570u

/* How many record bytes the profession string occupies in the DS:0x0A48 table. */
#define UW2_NG_PROF_TEXT 40u

static const uw2_ng_layout k_tables = {
    /* labels: the message and its output point are arguments of `lcall 0:44CEh` +
     * `lcall 0:5D46h` (0x15E4A, 0x15E5F, 0x15E74, 0x15E89) */
    .label = {
        { UW2_NG_MSG_LABEL1, 0x20u, 0x40u },
        { UW2_NG_MSG_LABEL2, 0x2Au, 0x50u },
        { UW2_NG_MSG_LABEL3, 0x2Au, 0x60u },
        { UW2_NG_MSG_LABEL4, 0x20u, 0x70u }
    },
    .label_count = 4u,
    /* values: attribute offset in the hero record, format address, point
     * (0x15E9E…0x15F9E). Order as in the code; "Skill" has no pair of its own. */
    .value = {
        { UW2_NG_OFS_AGE,        0xA738u, 0x24u, 0x40u },
        { UW2_NG_ATTR_LEADERSHIP, 0xA73Fu, 0x35u, 0x40u },
        { UW2_NG_ATTR_SEAMANSHIP, 0xA743u, 0x45u, 0x40u },
        { UW2_NG_ATTR_KNOWLEDGE,  0xA747u, 0x35u, 0x50u },
        { UW2_NG_ATTR_INTUITION,  0xA74Bu, 0x45u, 0x50u },
        { UW2_NG_ATTR_COURAGE,    0xA74Fu, 0x35u, 0x60u },
        { UW2_NG_ATTR_CHARM,      0xA753u, 0x45u, 0x60u },
        { UW2_NG_ATTR_SWORDPLAY,  0xA757u, 0x45u, 0x70u }
    },
    .value_count = 8u
};

const uw2_ng_layout *uw2_ng_layout_get(void)
{
    return &k_tables;
}

/* ------------------------------------------------------------ near data */

static int need(const uint8_t *image, size_t size, size_t image_off, size_t n,
                const char *what, uw2_err *err)
{
    if (image == NULL) {
        uw2_err_set(err, "%s: no image", what);
        return 0;
    }
    if (image_off > size || size - image_off < n) {
        uw2_err_set(err, "%s: image 0x%05lX requires %lu B, image is %lu B", what,
                    (unsigned long)image_off, (unsigned long)n, (unsigned long)size);
        return 0;
    }
    return 1;
}

/* DS:off string (C string, NUL-terminated) into the buffer. */
static int read_cstr(const uint8_t *image, size_t size, size_t ds_off, char *out,
                     size_t out_size, uw2_err *err)
{
    const size_t base = (size_t)UW2_NG_DS_IMAGE + ds_off;
    size_t n = 0;

    if (!need(image, size, base, 1u, "DS string", err)) {
        return 0;
    }
    while (n + 1u < out_size && base + n < size && image[base + n] != 0u) {
        out[n] = (char)image[base + n];
        ++n;
    }
    out[n] = '\0';
    return 1;
}

int uw2_ng_profession(const uint8_t *image, size_t size, unsigned index,
                      uint16_t *ds_offset, char *text, size_t text_size, uw2_err *err)
{
    const size_t tab = (size_t)UW2_NG_DS_IMAGE + UW2_NG_DS_PROF_TABLE + 2u * index;
    uint16_t off;

    if (!need(image, size, tab, 2u, "profession table DS:0x0A48", err)) {
        return 0;
    }
    off = (uint16_t)((uint16_t)image[tab] | ((uint16_t)image[tab + 1u] << 8));
    if (ds_offset != NULL) {
        *ds_offset = off;
    }
    if (text != NULL && text_size > 0u) {
        return read_cstr(image, size, off, text, text_size, err);
    }
    return 1;
}

int uw2_ng_hero_load(const uint8_t *image, size_t size, unsigned hero,
                     uw2_ng_hero *out, uw2_err *err)
{
    const size_t base = (size_t)UW2_NG_DS_IMAGE + UW2_NG_DS_HEROES +
                        (size_t)hero * UW2_NG_HERO_BYTES;
    size_t i;

    if (out == NULL) {
        uw2_err_set(err, "hero record: no output");
        return 0;
    }
    memset(out, 0, sizeof(*out));
    if (!need(image, size, base, UW2_NG_HERO_BYTES, "hero records DS:0x143A", err)) {
        return 0;
    }
    memcpy(out->rec, image + base, UW2_NG_HERO_BYTES);
    out->hero = hero;
    for (i = 0; i < UW2_NG_OFS_SURNAME; i++) {
        out->name[i] = (char)out->rec[UW2_NG_OFS_NAME + i];
    }
    out->name[UW2_NG_OFS_SURNAME] = '\0';
    for (i = 0; i + UW2_NG_OFS_SURNAME < UW2_NG_HERO_BYTES; i++) {
        out->surname[i] = (char)out->rec[UW2_NG_OFS_SURNAME + i];
    }
    out->surname[UW2_NG_HERO_BYTES - UW2_NG_OFS_SURNAME] = '\0';
    /* profession: DS:0xA762[hero] -> DS:0x0A48 + 2*i */
    {
        const size_t idx_addr = (size_t)UW2_NG_DS_IMAGE + UW2_NG_DS_PROF_INDEX + hero;
        unsigned prof_index;

        if (!need(image, size, idx_addr, 1u, "profession indices DS:0xA762", err)) {
            return 0;
        }
        prof_index = image[idx_addr];
        out->profession_index = prof_index;
        if (!uw2_ng_profession(image, size, prof_index, &out->profession_ds,
                               out->profession, sizeof(out->profession), err)) {
            return 0;
        }
    }
    /* biography: DS:0xA75C[hero] — MESSAGE.DAT record number */
    {
        const size_t bio_addr = (size_t)UW2_NG_DS_IMAGE + UW2_NG_DS_BIO_TABLE + hero;

        if (!need(image, size, bio_addr, 1u, "biographies DS:0xA75C", err)) {
            return 0;
        }
        out->bio_message = image[bio_addr];
    }
    return 1;
}

int uw2_ng_read_tables(const uint8_t *image, size_t size, uw2_ng_layout *out,
                       uw2_err *err)
{
    /* The frame tables are not image data but ARGUMENT CONSTANTS of code 0x15DD0;
     * here we reproduce them by reading from the image only where they actually
     * reside in the image (value format addresses and the profession table). */
    if (out == NULL) {
        uw2_err_set(err, "frame tables: no output");
        return 0;
    }
    memcpy(out, &k_tables, sizeof(*out));
    /* we check the formats: DS:0xA738 = `ESC C0 %3d`, the rest are `%3d` */
    for (unsigned k = 0; k < out->value_count; k++) {
        char fmt[16];
        char want[16];

        if (!read_cstr(image, size, out->value[k].fmt_ds, fmt, sizeof(fmt), err)) {
            return 0;
        }
        if (k == 0u) {
            (void)snprintf(want, sizeof(want), "\x1B" "C0%%3d");
        } else {
            (void)snprintf(want, sizeof(want), "%%3d");
        }
        if (strcmp(fmt, want) != 0) {
            uw2_err_set(err, "format DS:0x%04X = \"%s\", expected \"%s\"",
                        (unsigned)out->value[k].fmt_ds, fmt, want);
            return 0;
        }
    }
    return 1;
}

/* ---------------------------------------------------------------- drawing */

static void blit_index(uint8_t *canvas, int cw, int ch, int x0, int y0,
                       const uint8_t *src, int sw, int sh)
{
    if (canvas == NULL || src == NULL) {
        return;
    }
    for (int y = 0; y < sh; y++) {
        for (int x = 0; x < sw; x++) {
            const int px = x0 + x;
            const int py = y0 + y;

            if (px < 0 || py < 0 || px >= cw || py >= ch) {
                continue;
            }
            canvas[(size_t)py * (size_t)cw + (size_t)px] = src[(size_t)y * (size_t)sw +
                                                               (size_t)x];
        }
    }
}

int uw2_ng_draw_message(const uw2_font *font, uint8_t *canvas, int w, int h,
                        uw2_text_cursor *cur, const uw2_text_bank *bank,
                        size_t record)
{
    const uw2_text_record *rec;
    int drew = 0;

    if (cur == NULL || bank == NULL || record >= bank->rec_count) {
        return 0;
    }
    rec = &bank->recs[record];
    for (uint32_t k = 0; k < rec->count; k++) {
        const char *raw = uw2_text_at(bank, record, k);

        if (raw == NULL) {
            continue;
        }
        if (k > 0u) {
            cur->col = cur->left;
            cur->y += cur->step;
        }
        drew |= uw2_font_draw_text_index(font, canvas, w, h, cur, raw);
    }
    return drew;
}

/* Print `%3d` from the DS:0xA7xx format — what `lcall 0:4977h` does
 * with the format and one argument (`mov al,[bx+attr]; push ax`). */
static void put_3d(const uw2_font *font, uint8_t *canvas, int w, int h,
                   uw2_text_cursor *cur, unsigned value, int with_color)
{
    char buf[8];

    if (with_color) {
        /* DS:0xA738 = `ESC C0 %3d`: color 0 before the number */
        cur->color = 0;
    }
    (void)snprintf(buf, sizeof(buf), "%3u", value % 1000u);
    (void)uw2_font_draw_text_index(font, canvas, w, h, cur, buf);
}

int uw2_ng_draw(uint8_t *canvas, int canvas_w, int canvas_h,
                const uw2_panel_tiles *tiles, const uint8_t *portrait,
                const uw2_font *font, const uw2_text_bank *messages,
                const uw2_ng_hero *hero, uw2_ng_text_state *state)
{
    uw2_dlg_rect box;
    uw2_text_cursor cur;

    if (canvas == NULL || hero == NULL) {
        return 0;
    }
    /* 1. frame `(0x15,0x20,0x36,0xF0)` with style 1 (0x15DD8…0x15DE1) */
    box.x = (uint16_t)UW2_NG_FRAME_X;
    box.y = (uint16_t)UW2_NG_FRAME_Y;
    box.w = (uint16_t)UW2_NG_FRAME_W8;
    box.h = (uint16_t)UW2_NG_FRAME_H;
    if (tiles != NULL && !uw2_panel_draw(canvas, canvas_w, canvas_h, tiles, &box)) {
        return 0;
    }
    /* 2. row pitch 16 (`mov [87F6h],10h`) and text bounds 22..75
     *    (`ax=16h; dx=4Bh; lcall 0:4483h`) */
    uw2_text_cursor_init(&cur, (int)UW2_NG_TEXT_LEFT, (int)UW2_NG_TEXT_RIGHT,
                         (int)UW2_NG_LINE_STEP, (int)UW2_NG_TEXT_LEFT,
                         (int)UW2_NG_FRAME_Y + 8);
    /* 3. KAO portrait 64x80 at (184,48) (`ax=17h; dx=30h; bl=hero`) */
    blit_index(canvas, canvas_w, canvas_h, (int)UW2_NG_PORTRAIT_X8 * 8,
               (int)UW2_NG_PORTRAIT_Y, portrait, UW2_NG_PORTRAIT_W,
               UW2_NG_PORTRAIT_H);
    if (font != NULL && messages != NULL) {
        const uw2_ng_layout *t = &k_tables;

        /* 4. name: x = 32h - (len(name)+len(surname))/2, y = 30h; message 934
         *    with two arguments (`push surname; push name; lcall 0x2DFF:5D46h`) */
        {
            const int name_len = (int)strlen(hero->name);
            const int sur_len = (int)strlen(hero->surname);
            const int x8 = (int)UW2_NG_NAME_CENTER - (name_len + sur_len) / 2;
            const uw2_text_record *rec = (UW2_NG_MSG_NAME < messages->rec_count)
                ? &messages->recs[UW2_NG_MSG_NAME] : NULL;
            const char *raw = (rec != NULL) ? uw2_text_at(messages, UW2_NG_MSG_NAME, 0) : NULL;
            char line[128];

            if (raw != NULL) {
                /* `%s %s` -> substitute name and surname (code arguments:
                 * `push surname; push name` — i.e. the name comes first) */
                size_t n = 0;
                unsigned arg = 0u;
                const char *p = raw;

                while (*p != '\0' && n + 1u < sizeof(line)) {
                    if (p[0] == '%' && p[1] == 's') {
                        const char *s = (arg == 0u) ? hero->name : hero->surname;

                        for (const char *q = s; *q != '\0' && n + 1u < sizeof(line); ++q) {
                            line[n++] = *q;
                        }
                        ++arg;
                        p += 2;
                        continue;
                    }
                    line[n++] = *p++;
                }
                line[n] = '\0';
                cur.col = x8;
                cur.y = (int)UW2_NG_NAME_Y;
                (void)uw2_font_draw_text_index(font, canvas, canvas_w, canvas_h, &cur,
                                               line);
            }
        }
        /* 5. skill labels: messages 935..938 (ESC color only, text as in the
         *    bank) — printed at their own points */
        for (unsigned k = 0; k < t->label_count; k++) {
            cur.col = (int)t->label[k].label_x8;
            cur.y = (int)t->label[k].label_y;
            cur.color = 0;
            (void)uw2_ng_draw_message(font, canvas, canvas_w, canvas_h, &cur, messages,
                                      t->label[k].label_message);
        }
        /* 6. values: `mov al,[bx+attr]; push ax; mov ax,fmt; push ax;
         *    lcall 0:4977h` — format `%3d` (age also has `ESC C0`) */
        for (unsigned k = 0; k < t->value_count; k++) {
            cur.col = (int)t->value[k].x8;
            cur.y = (int)t->value[k].y;
            cur.color = 0;
            put_3d(font, canvas, canvas_w, canvas_h, &cur,
                   (unsigned)hero->rec[t->value[k].attr], k == 0u);
        }
        /* 7. profession: `mov bl,[7A762h+hero]; shl bx,1; mov bx,[bx+0A48h];
         *    lcall 0:41C7h` — print the string, point (21h,80h) */
        cur.col = (int)UW2_NG_PROF_X8;
        cur.y = (int)UW2_NG_PROF_Y;
        cur.color = 0;
        (void)uw2_font_draw_text_index(font, canvas, canvas_w, canvas_h, &cur,
                                       hero->profession);
        /* 8. biography: cursor (19h,A0h), bounds 19h..46h, message
         *    DS:0xA75C[hero] (0x15FBE…0x15FE6) */
        cur.col = (int)UW2_NG_BIO_X8;
        cur.y = (int)UW2_NG_BIO_Y;
        cur.left = (int)UW2_NG_BIO_X8;
        cur.right = (int)UW2_NG_BIO_RIGHT;
        cur.color = 0;
        (void)uw2_ng_draw_message(font, canvas, canvas_w, canvas_h, &cur, messages,
                                  hero->bio_message);
    }
    if (state != NULL) {
        state->col = cur.col;
        state->y = cur.y;
        state->left = (uint16_t)cur.left;
        state->right = (uint16_t)cur.right;
        state->step = cur.step;
    }
    return 1;
}

int uw2_ng_question_rect(const uw2_ng_text_state *state, uw2_dlg_rect *box)
{
    int x;
    int y;

    if (state == NULL || box == NULL) {
        return 0;
    }
    /* 0x15D84…0x15D91: cursor not at the start of a line -> one line lower */
    y = state->y;
    if (state->col != (int)state->left) {
        y += (int)UW2_NG_ASK_NEXT_LINE;
    }
    /* 0x15D98…0x15DAB: x = (right-left)/2 + left - 0Ch; w = 18h */
    x = (int)state->right - (int)state->left;
    if (x < 0) {
        x = -x;                       /* signed cdq/sar: the original takes
                                       * half rounded toward -inf; the difference
                                       * here is always positive */
    }
    x = x / 2 + (int)state->left - (int)UW2_NG_ASK_DX;
    box->x = (uint16_t)x;
    box->y = (uint16_t)y;
    box->w = (uint16_t)UW2_NG_ASK_W8;
    box->h = (uint16_t)UW2_NG_ASK_H;
    return uw2_panel_fits(box);
}

/* ------------------------------------------------------------ USERNAME.DAT */

int uw2_ng_username_parse(const uint8_t *data, size_t size, uw2_ng_hero *hero)
{
    int got = 0;

    if (data == NULL || hero == NULL) {
        return 0;
    }
    /* read(si, [0C70Eh], 0Dh) — 13 B into the name field, read(si, [0C70Eh]+9, 0Dh) —
     * into the surname field; the fields overlap by 4 bytes, the second call takes precedence. */
    for (unsigned line = 0; line < UW2_NG_USERNAME_LINES; line++) {
        const size_t src = (size_t)line * (size_t)UW2_NG_USERNAME_BYTES;
        const size_t dst = (size_t)((line == 0u) ? UW2_NG_OFS_NAME : UW2_NG_OFS_SURNAME);

        if (src >= size) {
            continue;
        }
        for (size_t i = 0; i < (size_t)UW2_NG_USERNAME_BYTES && src + i < size; i++) {
            const size_t at = dst + i;

            if (at >= UW2_NG_HERO_BYTES) {
                break;
            }
            hero->rec[at] = data[src + i];
        }
        got = 1;
    }
    if (!got) {
        return 0;
    }
    /* rebuild the strings and truncate them at NUL/field length */
    memset(hero->name, 0, sizeof(hero->name));
    memset(hero->surname, 0, sizeof(hero->surname));
    for (size_t i = 0; i < UW2_NG_OFS_SURNAME; i++) {
        hero->name[i] = (char)hero->rec[UW2_NG_OFS_NAME + i];
    }
    for (size_t i = 0; i + UW2_NG_OFS_SURNAME < UW2_NG_HERO_BYTES; i++) {
        hero->surname[i] = (char)hero->rec[UW2_NG_OFS_SURNAME + i];
    }
    /* the name field is 9 B, but input is limited to 8 characters: we guarantee a NUL */
    hero->name[UW2_NG_NAME_MAX] = '\0';
    hero->surname[UW2_NG_NAME_MAX] = '\0';
    return 1;
}

int uw2_ng_username_read(const char *path, uw2_ng_hero *hero, uw2_err *err)
{
    uw2_buf file;
    int ok;

    if (path == NULL || hero == NULL) {
        uw2_err_set(err, "USERNAME.DAT: empty arguments");
        return 0;
    }
    memset(&file, 0, sizeof file);
    if (!uw2_read_file(path, &file, err)) {
        return 0;
    }
    ok = uw2_ng_username_parse(file.data, file.size, hero);
    if (!ok) {
        uw2_err_set(err, "%s: less than %u B (%lu B)", path,
                    (unsigned)(UW2_NG_USERNAME_BYTES * UW2_NG_USERNAME_LINES),
                    (unsigned long)file.size);
    }
    uw2_buf_free(&file);
    return ok;
}

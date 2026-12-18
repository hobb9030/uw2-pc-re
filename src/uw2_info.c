/* uw2_info.c - Info item 3 (Discovery) and the discovery panel.
 *
 * See the header `uw2_info.h`; analysis — `notes/findings/port-screen.md` §29.
 */
#include "uw2_info.h"

#include <stdio.h>
#include <string.h>

#define INF_DS_OFFSET UW2_DS_OFFSET

static unsigned inf_rd16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

/* String from the image by DS offset (as in the other port modules). */
static const char *inf_ds(const uint8_t *image, size_t image_size, uint16_t ds,
                          const char *fallback)
{
    if (image != NULL && INF_DS_OFFSET + (size_t)ds + 1u < image_size) {
        const char *s = (const char *)(image + INF_DS_OFFSET + (size_t)ds);

        if (s[0] != '\0') {
            return s;
        }
    }
    return fallback;
}

unsigned uw2_inf_disc_list(const uw2_save *s, unsigned slot, unsigned *out,
                           unsigned out_n)
{
    const uint8_t *b;
    unsigned n = 0;

    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS) {
        return 0;
    }
    b = s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
    /* `1CE15`..`1CE30`: 100 records of 7 B each, step `add si,7` */
    for (unsigned i = 0; i < UW2_INF_DISC_N; i++) {
        const uint8_t f = b[UW2_SAVE_OFS_DISCOVERY +
                            (size_t)i * UW2_SAVE_DISCOVERY_SIZE +
                            UW2_INF_DISC_FLAGS];

        if ((f & (UW2_INF_DISC_OFF | UW2_INF_DISC_VISIBLE)) !=
            UW2_INF_DISC_VISIBLE) {
            continue;                    /* `test ...,0x80` / `test ...,0x40` */
        }
        if ((f & UW2_INF_DISC_KNOWN) == 0u) {
            continue;                    /* `test ...,0x20` */
        }
        if (out != NULL && n < out_n) {
            out[n] = i;                  /* `1CE2C: word[bx+0x73A] = di` */
        }
        n++;
    }
    return n;
}

unsigned uw2_inf_item_list(const uw2_save *s, unsigned slot, unsigned *out,
                           unsigned out_n)
{
    const uint8_t *b;
    unsigned n = 0;

    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS) {
        return 0;
    }
    b = s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
    /* `12FA0`..`12FBB`: 20 bytes `DS:0x2BE9` = slot `+0x1DC1` */
    for (unsigned i = 0; i < UW2_INF_ITEMS_N; i++) {
        const uint8_t a = b[UW2_SAVE_OFS_ITEMS + (size_t)i];

        if (a == (uint8_t)UW2_INF_ITEMS_EMPTY) {
            continue;                    /* `12FA8: cmp al,0FFh` */
        }
        if (out != NULL && n < out_n) {
            out[n] = a;                  /* `12FB2: word[bx+0x73A] = ax` */
        }
        n++;
    }
    return n;
}

int uw2_inf_disc_read(const uw2_save *s, unsigned slot, unsigned rec,
                      const uint8_t *colony, size_t colony_size,
                      uw2_inf_disc *out)
{
    const uint8_t *r;
    const uint8_t *sl;
    size_t n;
    size_t k;

    if (s == NULL || s->data == NULL || colony == NULL || out == NULL ||
        slot >= UW2_SAVE_SLOTS || rec >= UW2_INF_COLONY_N) {
        return 0;
    }
    if ((size_t)(rec + 1u) * (size_t)UW2_INF_COLONY_REC > colony_size) {
        return 0;
    }
    memset(out, 0, sizeof *out);
    r = colony + (size_t)rec * UW2_INF_COLONY_REC;
    /* SLOT record (`0:0x5A22(rec)` = DS:0x7C9C + 7·rec = slot `+0x6E74`) */
    sl = s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE +
         UW2_SAVE_OFS_DISCOVERY + (size_t)rec * UW2_SAVE_DISCOVERY_SIZE;
    out->rec = rec;
    out->flags = sl[UW2_INF_SLOT_FLAGS];            /* `34E08: mov bl,[si+6]` */
    out->type = (unsigned)out->flags & UW2_INF_DISC_TYPEMASK;
    out->value = sl[UW2_INF_SLOT_VALUE];            /* `34E2A: mov al,[si+5]` */
    out->grade = out->value / UW2_INF_GRADE_DIV;    /* `34E2D: div cl` (25) */
    if (out->grade >= UW2_INF_GRADES) {
        out->grade = UW2_INF_GRADES - 1u;          /* the table is shorter — clamp */
    }
    out->kao = r[UW2_INF_REC_KAO];                  /* `34DC8: [bp-0x217]`    */
    out->kao_rec = UW2_INF_KAO_BASE + out->kao;     /* `7A8A: add cx,80h`     */
    out->special = (out->kao == UW2_INF_REC_SPECIAL) ? 1 : 0;
    /* name: field 25 B, null-terminated (`0x34D60` reads the entire record) */
    for (n = 0; n < sizeof out->name - 1u && n < UW2_INF_REC_NAME_MAX &&
                r[UW2_INF_REC_NAME + n] != 0u; n++) {
        out->name[n] = (char)r[UW2_INF_REC_NAME + n];
    }
    out->name[n] = '\0';
    for (k = 0; k < sizeof out->desc - 1u &&
                (size_t)UW2_INF_REC_DESC + k < (size_t)UW2_INF_COLONY_REC; k++) {
        const uint8_t c = r[UW2_INF_REC_DESC + k];

        if (c == 0u) {
            break;
        }
        out->desc[k] = (char)c;
    }
    out->desc[k] = '\0';
    return 1;
}

const char *uw2_inf_disc_type(const uint8_t *image, size_t image_size,
                              unsigned idx)
{
    if (image == NULL ||
        INF_DS_OFFSET + (size_t)UW2_INF_DS_TYPES + 2u * (size_t)UW2_INF_TYPES >
            image_size) {
        return NULL;
    }
    if (idx >= UW2_INF_TYPES) {
        idx = UW2_INF_TYPES - 1u;
    }
    return inf_ds(image, image_size,
                  (uint16_t)inf_rd16(image + INF_DS_OFFSET + UW2_INF_DS_TYPES +
                                     2u * idx),
                  "");
}

const char *uw2_inf_disc_grade(const uw2_text_bank *menu, unsigned idx)
{
    if (menu == NULL || idx >= UW2_INF_GRADES) {
        return NULL;
    }
    return uw2_text_at(menu, UW2_INF_MENU_GRADES, (size_t)idx);
}

void uw2_inf_chart_cell(unsigned col, unsigned row, int r[4])
{
    if (r == NULL) {
        return;
    }
    /* `1D768`/`1D77C`: x1 = 0x32 + 6·col, x2 = 0x37 + 6·col = x1 + 5;
     * `1D766`/`1D779`: y1 = 0x32 + 6·row, y2 = y1 + 5 */
    r[0] = UW2_INF_CHART_X0 + UW2_INF_CHART_CELL * (int)col;
    r[1] = UW2_INF_CHART_Y0 + UW2_INF_CHART_CELL * (int)row;
    r[2] = r[0] + UW2_INF_CHART_CELL - 1;
    r[3] = r[1] + UW2_INF_CHART_CELL - 1;
}

int uw2_inf_chart_seen(const uint8_t *seen, size_t seen_size, unsigned col,
                       unsigned row, unsigned map_off)
{
    unsigned si;
    size_t at;

    if (seen == NULL || col >= UW2_INF_CHART_COLS || row >= UW2_INF_CHART_ROWS) {
        return 0;
    }
    /* `1D726`: si = 0x5A − map_off; `1D789`: si++ ; `1D78D`: si %= 90 —
     * i.e. for column col it is (col + 90 − map_off) % 90 */
    si = (col + UW2_INF_CHART_COLS - (map_off % UW2_INF_CHART_COLS)) %
         UW2_INF_CHART_COLS;
    at = (size_t)row * UW2_INF_CHART_SEEN_ROW + (size_t)(si >> 3);
    if (at >= seen_size) {
        return 0;
    }
    /* `1D752`: cl = si & 7 ; dx = 0x80 >> cl ; test dx, al */
    return (seen[at] & (uint8_t)(0x80u >> (si & 7u))) != 0u ? 1 : 0;
}

void uw2_inf_chart_ship(unsigned fleet_x, unsigned fleet_y, unsigned map_off,
                        int *sx, int *sy)
{
    unsigned long v = ((unsigned long)(UW2_INF_CHART_K * map_off) +
                       (unsigned long)fleet_x) %
                      (unsigned long)UW2_INF_CHART_PANEL;

    /* `1D7B6`: x = (v − 0xC)/4 + 0x32 ; `1D7CD`: y = (fleet_y − 0xC)/4 + 0x32 */
    if (sx != NULL) {
        *sx = (int)(((long)v - (long)UW2_INF_CHART_HALF) / 4) +
              UW2_INF_CHART_X0;
    }
    if (sy != NULL) {
        *sy = (int)(((long)fleet_y - (long)UW2_INF_CHART_HALF) / 4) +
              UW2_INF_CHART_Y0;
    }
}

void uw2_inf_portmap_windows(int r[4][4])
{
    /* `1DD31`..`1DD77`: four blits `0x1D47E` — x in BYTES (0x0C and 0x24),
     * y in pixels (8 and 0xC8), window 24 cells × 8 px = 192 px */
    static const int xs[4] = { UW2_INF_PMAP_X_BYTES * 8,
                               UW2_INF_PMAP_X2_BYTES * 8,
                               UW2_INF_PMAP_X_BYTES * 8,
                               UW2_INF_PMAP_X2_BYTES * 8 };
    static const int ys[4] = { UW2_INF_PMAP_Y1, UW2_INF_PMAP_Y1,
                               UW2_INF_PMAP_Y2, UW2_INF_PMAP_Y2 };

    if (r == NULL) {
        return;
    }
    for (int k = 0; k < 4; k++) {
        r[k][0] = xs[k];
        r[k][1] = ys[k];
        r[k][2] = (int)(UW2_INF_PMAP_CELLS * UW2_INF_PMAP_CELL_PX);
        r[k][3] = (int)(UW2_INF_PMAP_CELLS * UW2_INF_PMAP_CELL_PX);
    }
}

int uw2_inf_portmap_tile(const uint8_t *tilemap, size_t size, unsigned col,
                         unsigned row)
{
    const size_t at = (size_t)row * UW2_INF_PMAP_ROWSTRIDE + (size_t)col;

    if (tilemap == NULL || at >= size || col >= UW2_INF_PMAP_ROWSTRIDE) {
        return -1;
    }
    /* `1D5CF: mov al, es:[bx + si]` — tile number; `1D5D6: shl ax,5` — 32 B */
    return (int)tilemap[at];
}

void uw2_inf_nibble_map(uint8_t tbl[16])
{
    /* `DS:0xAC68` = 00 01 00 01 00 01 00 01 02 03 02 03 02 03 02 03` */
    static const uint8_t t[16] = { 0, 1, 0, 1, 0, 1, 0, 1,
                                   2, 3, 2, 3, 2, 3, 2, 3 };

    if (tbl != NULL) {
        memcpy(tbl, t, sizeof t);
    }
}

size_t uw2_inf_map_unpack(const uint8_t *src, size_t src_size, unsigned rows,
                          uint8_t *out, size_t out_size)
{
    uint8_t tbl[16];
    size_t off = 0;
    const size_t need_out = (size_t)rows * 8u * 4u;
    const unsigned nsub = (rows == UW2_INF_WORLD_CHART_ROWS) ? 3u : 4u;

    if (src == NULL || out == NULL || out_size < need_out) {
        return 0;
    }
    uw2_inf_nibble_map(tbl);
    for (unsigned row = 0; row < rows; row++) {
        for (unsigned sub = 0; sub < nsub; sub++) {
            for (unsigned di = 0; di < 8u; di++) {
                unsigned b1;
                unsigned b2;

                if (off + 2u > src_size) {
                    return 0;
                }
                b1 = src[off];
                b2 = src[off + 1u];
                off += 2u;
                /* `1D66A`..`1D6A2`: four nibbles → four 2-bit values */
                out[((size_t)row * 8u + di) * 4u + sub] =
                    (uint8_t)((tbl[b1 >> 4] << 6) | (tbl[b1 & 15u] << 4) |
                              (tbl[b2 >> 4] << 2) | tbl[b2 & 15u]);
                off += 2u;               /* `1D6B7: add word [bp-0xA],2` */
            }
        }
        if (nsub == 3u) {
            /* `1D6CB`/`1D6EE`: with THREE substrings (rows = 0x80 — Chart)
             * byte 3 of each of the 8 tiles in the row is overwritten with `0xFF` */
            for (unsigned si = 0; si < 8u; si++) {
                out[((size_t)row * 8u + si) * 4u + 3u] = 0xFFu;
            }
        }
    }
    return off;
}

void uw2_inf_portmap_view(unsigned qx, unsigned qy, int win[4][4],
                          unsigned cell0[4][2])
{
    int r[4][4];

    uw2_inf_portmap_windows(r);
    for (int k = 0; k < 4; k++) {
        if (win != NULL) {
            for (int j = 0; j < 4; j++) {
                win[k][j] = r[k][j];
            }
        }
        if (cell0 != NULL) {
            /* `1DD31`..`1DD77`: bx = quarter (+1 for the right ones), row — (+1 for the
             * bottom ones) */
            cell0[k][0] = UW2_INF_PMAP_CELLS * (qx + (unsigned)(k & 1));
            cell0[k][1] = UW2_INF_PMAP_CELLS * (qy + (unsigned)(k >> 1));
        }
    }
}

unsigned uw2_inf_portmap_quarter(unsigned pixel, unsigned quarter)
{
    const unsigned dx = pixel % UW2_INF_PMAP_CELLS;

    /* `1DD0D`: cmp dx,0xC ; jge → cmp di,3 ; jne → no adjustment */
    if (dx < 12u) {
        if (quarter != 0u) {
            return quarter - 1u;
        }
        return quarter;
    }
    if (quarter == 3u) {
        return quarter - 1u;
    }
    return quarter;
}

int uw2_inf_panel_get(const uw2_save *s, unsigned slot, const uint8_t *colony,
                      size_t colony_size, unsigned rec, const uint8_t *image,
                      size_t image_size, const uw2_text_bank *msg2,
                      const uw2_text_bank *menu, uw2_inf_panel *out)
{
    uw2_inf_disc d;
    const char *tpl;
    const char *grade;
    const char *type;

    if (out == NULL ||
        !uw2_inf_disc_read(s, slot, rec, colony, colony_size, &d)) {
        return 0;
    }
    memset(out, 0, sizeof *out);
    out->win_col = UW2_INF_WIN_COL;
    out->win_y = UW2_INF_WIN_Y;
    out->win_w = UW2_INF_WIN_W;
    out->win_h = UW2_INF_WIN_H;
    out->win_style = UW2_INF_WIN_STYLE;
    out->kao_rec = d.kao_rec;
    out->kao_x = (int)(UW2_INF_KAO_COL * 8);
    out->kao_y = UW2_INF_KAO_Y;
    out->name_x = (int)(UW2_INF_NAME_COL * 8);
    out->name_y = UW2_INF_NAME_Y;
    out->type_x = (int)(UW2_INF_TYPE_COL * 8);
    out->type_y = UW2_INF_TYPE_Y;
    out->value_x = (int)(UW2_INF_VALUE_COL * 8);
    out->value_y = UW2_INF_VALUE_Y;
    out->desc_x = (int)(UW2_INF_DESC_COL * 8);
    out->desc_y = UW2_INF_DESC_Y;
    out->desc_left = UW2_INF_DESC_LEFT;
    out->desc_right = UW2_INF_DESC_RIGHT;
    out->desc_step = UW2_INF_DESC_STEP;
    out->extra = d.special;
    (void)snprintf(out->name, sizeof out->name, "%s", d.name);
    (void)snprintf(out->desc, sizeof out->desc, "%s", d.desc);
    /* type: message 1383 "%s" with `DS:0xAC2[+6 & 7]` (`34E08`..`34E1A`) */
    type = uw2_inf_disc_type(image, image_size, d.type);
    if (type != NULL) {
        (void)snprintf(out->type, sizeof out->type, "%s", type);
    }
    /* "Value …": message 1384 (second bank, `MESSAGE2.DAT` 384) —
     * "Value ESC C2 %s ESC C0", substitution — the grade string from record 34
     * of `MENU.DAT` (`34E2A`: index `record[5] / 25`). */
    grade = uw2_inf_disc_grade(menu, d.grade);
    tpl = (msg2 != NULL)
              ? uw2_text_at(msg2, (size_t)(UW2_INF_E_VALUE - 1000u), 0u)
              : NULL;
    if (grade == NULL) {
        grade = "?";
    }
    if (tpl != NULL && tpl[0] != '\0') {
        (void)uw2_si_fmt(out->value, sizeof out->value, tpl,
                         (const uw2_si_arg[1]){ UW2_SI_STR(grade) }, 1u);
    } else {
        (void)snprintf(out->value, sizeof out->value, "Value %s", grade);
    }
    return 1;
}

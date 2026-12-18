/* uw2_heroinfo.c - "Hero Info" form (`0x1C8E3`): numbers and geometry.
 *
 * See the header `uw2_heroinfo.h`; analysis in `notes/findings/port-screen.md` §19.
 * Everything is taken from the body `0x1C8E3`:
 *   `mov ax,0x2a` + `lcall 0x2DFF:0x5E1A` — record 42 of `MENU.DAT`;
 *   `0x707B(0x0F, 0x20, 0x27, 0, 0xA8)`; `0x44CE(0x11, 0x30/0x48/0x58/0x70)`;
 *   911 = gold % 10000 (`lcall 0x37BE` — 32-bit remainder), 912 = gold /
 *   10000 (`lcall 0x36F2`); three lines 914 at (0x11, 0x88+0x10*i); six nations
 *   915 at (0x24, 0x48+0x10*i) and a friendship string after "%-12s".
 */
#include "uw2_heroinfo.h"

#include <stdio.h>
#include <string.h>

#include "uw2_shipinfo.h"

static unsigned rd16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static uint32_t rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

int uw2_hi_read(const uw2_save *s, unsigned slot, unsigned hero,
                uw2_hi_card *out)
{
    const uint8_t *b;
    const uint8_t *fame;
    unsigned i;

    if (s == NULL || out == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS) {
        return 0;
    }
    memset(out, 0, sizeof *out);
    b = s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
    out->gold = rd32(b + UW2_SAVE_OFS_GOLD);
    out->coins = (unsigned)(out->gold % UW2_HI_GOLD_MOD);
    out->ingots = (unsigned)(out->gold / UW2_HI_GOLD_MOD);
    if (hero >= 6u) {
        return 0;
    }
    fame = b + UW2_HI_FAME_OFS + (size_t)hero * UW2_HI_FAME_SIZE;
    for (i = 0; i < UW2_HI_FAME_N; i++) {
        out->fame[i] = rd16(fame + 2u * i);
    }
    for (i = 0; i < UW2_HI_NATIONS; i++) {
        out->friendship[i] = fame[UW2_HI_FAME_FRIEND + i];
    }
    out->rank = fame[UW2_HI_FAME_RANK];
    out->valid = 1;
    return 1;
}

void uw2_hi_layout_get(unsigned col, uw2_hi_layout *out)
{
    unsigned i;

    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof *out);
    out->panel_x = (int)col * 8;
    out->panel_y = (int)UW2_HI_PANEL_Y;
    out->panel_w = (int)UW2_HI_PANEL_W * 8;
    out->panel_h = (int)UW2_HI_PANEL_H;
    out->text_x = (int)UW2_HI_TEXT_COL * 8;
    out->title_y = UW2_HI_Y_TITLE;
    out->coins_y = UW2_HI_Y_COINS;
    out->ingots_y = UW2_HI_Y_INGOTS;
    out->fame_title_y = UW2_HI_Y_FAME;
    for (i = 0; i < UW2_HI_FAME_N; i++) {
        out->fame_x[i] = out->text_x;
        out->fame_row_y[i] = UW2_HI_FAME_Y0 + UW2_HI_FAME_DY * (int)i;
    }
    out->nation_x = (int)UW2_HI_NATION_COL * 8;
    for (i = 0; i < UW2_HI_NATIONS; i++) {
        out->nation_y[i] = UW2_HI_NATION_Y0 + UW2_HI_NATION_DY * (int)i;
        out->friend_col[i] = (int)UW2_HI_NATION_COL + (int)UW2_HI_FRIEND_DX;
    }
}

/* `DS:0xAC34` "  -%d" (< 10), `DS:0xAC3A` "-%3d" (exactly 100),
 * `DS:0xAC3F` " -%2d" (10..99) and `DS:0xAC45` " %3d" (f >= 100). */
int uw2_hi_friend_text(const uint8_t *image, size_t image_size, unsigned f,
                       char *out, size_t n, int *neg)
{
    const char *fmt = NULL;
    uint16_t ds;
    unsigned d;

    if (out == NULL || n == 0u) {
        return 0;
    }
    out[0] = '\0';
    if (neg != NULL) {
        *neg = (f < 100u) ? 1 : 0;
    }
    if (f < 100u) {
        d = 100u - f;
        if (d < 10u) {
            ds = UW2_HI_DS_F_LT10;
        } else if (d == 100u) {
            ds = UW2_HI_DS_F_100;
        } else {
            ds = UW2_HI_DS_F_LT100;
        }
    } else {
        d = f - 100u;
        ds = UW2_HI_DS_F_GE100;
    }
    if (image != NULL && UW2_HI_DS_OFFSET + (size_t)ds < image_size) {
        fmt = (const char *)(image + UW2_HI_DS_OFFSET + ds);
    }
    {
        const uw2_si_arg a[1] = { UW2_SI_INT((int)d) };

        uw2_si_fmt(out, n, (fmt != NULL) ? fmt : " %3d", a, 1u);
    }
    return 1;
}

const char *uw2_hi_nation(const uint8_t *image, size_t image_size, unsigned i)
{
    const size_t base = UW2_HI_DS_OFFSET + UW2_HI_DS_NATIONS + 2u * i;
    unsigned ptr;

    if (image == NULL || i >= UW2_HI_NATIONS || base + 1u >= image_size) {
        return NULL;
    }
    ptr = rd16(image + base);
    if (ptr == 0u || UW2_HI_DS_OFFSET + (size_t)ptr >= image_size) {
        return NULL;
    }
    return (const char *)(image + UW2_HI_DS_OFFSET + (size_t)ptr);
}

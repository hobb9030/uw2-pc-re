/* uw2_portmenu.c - four-tab panel menu (Fleet/Crew/Info/Navigation).
 *
 * Addresses and constants — in the `uw2_portmenu.h` header; report with commands —
 * `notes/findings/port-screen.md` §14.
 */
#include "uw2_portmenu.h"

#include <stdio.h>
#include <string.h>

unsigned uw2_portmenu_record(uw2_portmenu_tab tab, int nav_in_port)
{
    switch (tab) {
    case UW2_PORTMENU_FLEET:
        return UW2_PORTMENU_REC_FLEET;
    case UW2_PORTMENU_CREW:
        return UW2_PORTMENU_REC_CREW;
    case UW2_PORTMENU_INFO:
        return UW2_PORTMENU_REC_INFO;
    case UW2_PORTMENU_NAV:
        /* `0x210AC`: `and ax,0x2000; cmp ax,1; sbb ax,ax; and al,0xEF;
 * add ax,0x2E` — flag empty -> 29, set -> 46 */
        return nav_in_port ? UW2_PORTMENU_REC_NAV_PORT
                           : UW2_PORTMENU_REC_NAV_ATSEA;
    default:
        return UW2_PORTMENU_REC_FLEET;
    }
}

unsigned uw2_portmenu_anchor_y(uw2_portmenu_tab tab)
{
    switch (tab) {
    case UW2_PORTMENU_FLEET:
        return 0x30u;      /* `0x20D9B`: mov ax,0x30 */
    case UW2_PORTMENU_CREW:
        return 0x88u;      /* `0x20EB5`: mov ax,0x88 */
    case UW2_PORTMENU_INFO:
        return 0xC4u;      /* `0x20FD4`: mov ax,0xC4 */
    case UW2_PORTMENU_NAV:
        return 0xB0u;      /* `0x210F5`: mov ax,0xB0 */
    default:
        return 0x30u;
    }
}

int uw2_portmenu_col(unsigned width)
{
    /* `0x20CCD`: `sub ax,0x4A; neg ax` — column = 74 − width */
    return (width <= UW2_PORTMENU_ANCHOR_COL)
               ? (int)(UW2_PORTMENU_ANCHOR_COL - width)
               : 0;
}

unsigned uw2_portmenu_height(unsigned items)
{
    /* `0x13E64`: `ax = items + 1; imul 0x18` */
    return (items + 1u) * UW2_PORTMENU_ROW_STEP;
}

int uw2_portmenu_build(const uw2_text_bank *menu_bank, uw2_portmenu_tab tab,
                       int nav_in_port, uw2_portmenu *out, uw2_err *err)
{
    unsigned width = 0;
    unsigned i;
    const char *first = NULL;

    if (out == NULL) {
        uw2_err_set(err, "tab menu: empty argument");
        return 0;
    }
    memset(out, 0, sizeof(*out));
    out->tab = tab;
    out->record = uw2_portmenu_record(tab, nav_in_port);
    out->y = uw2_portmenu_anchor_y(tab);
    if (menu_bank == NULL) {
        return 0;
    }
    /* width = length of the LONGEST item (`0x136D3`: loop over the [0xA560]
 * items, `lcall 0:4B28` = strlen, maximum) */
    for (i = 0; i < UW2_PORTMENU_MAX_ITEMS; i++) {
        const char *s = uw2_text_at(menu_bank, out->record, i);
        size_t len;

        if (s == NULL || s[0] == '\0') {
            break;
        }
        if (first == NULL) {
            first = s;
        }
        len = strlen(s);
        if (len > width) {
            width = (unsigned)len;
        }
        ++out->items;
    }
    out->width = width;
    out->col = (unsigned)uw2_portmenu_col(width);
    out->box_h = uw2_portmenu_height(out->items);
    if (first != NULL) {
        (void)snprintf(out->label, sizeof out->label, "%s", first);
    }
    return out->items > 0u;
}

int uw2_portmenu_build_record(const uw2_text_bank *menu_bank, unsigned record,
                              unsigned max_items, uw2_portmenu *out,
                              uw2_err *err)
{
    unsigned width = 0;
    unsigned i;
    const char *first = NULL;

    if (out == NULL) {
        uw2_err_set(err, "record menu: empty argument");
        return 0;
    }
    memset(out, 0, sizeof(*out));
    out->record = record;
    if (menu_bank == NULL) {
        return 0;
    }
    if (max_items > UW2_PORTMENU_MAX_ITEMS) {
        max_items = UW2_PORTMENU_MAX_ITEMS;
    }
    for (i = 0; i < max_items; i++) {
        const char *s = uw2_text_at(menu_bank, record, i);
        size_t len;

        if (s == NULL || s[0] == '\0') {
            break;
        }
        if (first == NULL) {
            first = s;
        }
        len = strlen(s);
        if (len > width) {
            width = (unsigned)len;
        }
        ++out->items;
    }
    out->width = width;
    out->box_h = uw2_portmenu_height(out->items);
    if (first != NULL) {
        (void)snprintf(out->label, sizeof out->label, "%s", first);
    }
    return out->items > 0u;
}

unsigned uw2_portmenu_draw(const uw2_font *font, const uw2_panel_tiles *tiles,
                           uint8_t *canvas, int w, int h,
                           const uw2_text_bank *menu_bank,
                           const uw2_portmenu *pm, int cursor, unsigned mask)
{
    uw2_dlg_rect box;
    unsigned drawn = 0;

    if (canvas == NULL || pm == NULL || menu_bank == NULL || pm->items == 0u) {
        return 0;
    }
    box.x = (uint16_t)pm->col;
    box.y = (uint16_t)pm->y;
    box.w = (uint16_t)(pm->width + UW2_PORTMENU_BOX_W_PAD);
    box.h = (uint16_t)pm->box_h;
    if (tiles != NULL && uw2_panel_fits(&box)) {
        (void)uw2_panel_draw(canvas, w, h, tiles, &box);
    }
    for (unsigned i = 0; i < pm->items; i++) {
        const char *s = uw2_text_at(menu_bank, pm->record, i);
        const int py = (int)pm->y + UW2_PORTMENU_ITEM_Y0 +
                       (int)i * (int)UW2_PORTMENU_ROW_STEP;
        const int px = (int)(pm->col + UW2_PORTMENU_TEXT_DX) * 8;
        const int selected = ((int)i == cursor);
        const int disabled = ((mask & (1u << i)) != 0u) ? 1 : 0;

        if (s == NULL) {
            continue;
        }
        if (selected) {
            for (int dy = 0; dy < (int)UW2_PORTMENU_ITEM_H; dy++) {
                for (int dx = px; dx < (px + (int)pm->width * 8); dx++) {
                    if (dx >= 0 && dx < w && py + dy >= 0 && py + dy < h) {
                        canvas[(size_t)(py + dy) * (size_t)w + (size_t)dx] = 0u;
                    }
                }
            }
        }
        if (disabled) {
            /* `0x13795`..`0x137BA`: a disabled item is painted with color 7 —
 * `0x6791(count, colour = 7)` places 8x16 cells with the background color, the letters
 * disappear. We draw exactly that (and do NOT draw text). */
            for (int dy = 0; dy < (int)UW2_PORTMENU_ITEM_H; dy++) {
                for (int dx = px; dx < (px + (int)pm->width * 8); dx++) {
                    if (dx >= 0 && dx < w && py + dy >= 0 && py + dy < h) {
                        canvas[(size_t)(py + dy) * (size_t)w + (size_t)dx] = 7u;
                    }
                }
            }
            ++drawn;
            continue;
        }
        if (font != NULL) {
            int x = px;

            for (const char *p = s; *p != '\0'; ++p, x += UW2_FONT_W) {
                uw2_font_draw_char_index(font, canvas, w, h, x, py,
                                         (unsigned char)*p, selected ? 7u : 0u);
            }
        }
        ++drawn;
    }
    return drawn;
}

unsigned uw2_portmenu_mask(uw2_portmenu_tab tab, const uw2_portmenu_state *st)
{
    unsigned mask = 0u;

    if (st == NULL) {
        return 0u;
    }
    switch (tab) {
    case UW2_PORTMENU_FLEET:                 /* `0x20D65` */
        if (!st->have_fleet) {
            mask |= UW2_PORTMENU_MASK_FLEET_NO_FLEET;
        } else if (!st->have_cargo) {
            mask |= UW2_PORTMENU_MASK_FLEET_NO_CARGO;
        }
        break;
    case UW2_PORTMENU_CREW:                  /* `0x20E80` */
        if (!st->have_fleet) {
            mask |= UW2_PORTMENU_MASK_CREW_NO_FLEET;
        }
        if (!st->have_crew) {
            mask |= UW2_PORTMENU_MASK_CREW_NO_CREW;
        }
        break;
    case UW2_PORTMENU_INFO:                  /* `0x20F2C` */
        if (!st->have_items) {
            mask |= UW2_PORTMENU_MASK_INFO_ITEM;
        }
        if (!st->have_discovery) {
            mask |= UW2_PORTMENU_MASK_INFO_DISCOVERY;
        }
        if (!st->have_journal) {
            mask |= UW2_PORTMENU_MASK_INFO_JOURNAL;
        }
        if (!st->have_chart) {
            mask |= UW2_PORTMENU_MASK_INFO_CHART;
        }
        if (st->at_sea) {
            mask |= UW2_PORTMENU_MASK_INFO_PORTMAP;
        }
        break;
    case UW2_PORTMENU_NAV:                   /* `0x210AC` */
        if (st->nav_flag18) {
            mask |= UW2_PORTMENU_MASK_NAV_ATSEA_FLAG;
        }
        if (!st->at_sea) {
            mask |= UW2_PORTMENU_MASK_NAV_IN_PORT;
        }
        break;
    default:
        break;
    }
    return mask;
}

/* Handler jump tables (CS = 0x1E5F0): values are image + 0x1E5F0. */
static const unsigned menu_handlers[UW2_PORTMENU_TABS][UW2_PORTMENU_MAX_ITEMS] = {
    /* Fleet `CS:0x27C5` */
    { 0x20DC9u, 0x20DECu, 0x20E21u, 0x20E28u, 0x20E58u, 0x20E5Fu, 0x20E66u, 0u },
    /* Crew `CS:0x28DF` */
    { 0x20EE0u, 0x20EECu, 0x20EF8u, 0x20F04u, 0x20F10u, 0x20F17u, 0u, 0u },
    /* Info `CS:0x29FE` */
    { 0x21002u, 0x21029u, 0x21030u, 0x21038u, 0x21040u, 0x21048u, 0x21050u, 0u },
    /* Navigation `CS:0x2B1F` */
    { 0x21124u, 0x2112Bu, 0x21131u, 0x21138u, 0x2113Fu, 0x21146u, 0x21154u,
      0x2115Bu }
};

unsigned uw2_portmenu_handler(uw2_portmenu_tab tab, unsigned item)
{
    if ((unsigned)tab >= UW2_PORTMENU_TABS || item >= UW2_PORTMENU_MAX_ITEMS) {
        return 0u;
    }
    return menu_handlers[tab][item];
}

int uw2_portmenu_closes(uw2_portmenu_tab tab, unsigned item)
{
    /* `0x21050` — handler of the "Port Map" item: it sets `di` and exits, which is why
 * the menu does NOT open again (`0x26650` in the research). */
    return (tab == UW2_PORTMENU_INFO && item == 6u) ? 1 : 0;
}

int uw2_portmenu_hit(const uw2_portmenu *pm, int x, int y)
{
    if (pm == NULL || pm->items == 0u) {
        return -1;
    }
    for (unsigned i = 0; i < pm->items; i++) {
        const int py = (int)pm->y + UW2_PORTMENU_ITEM_Y0 +
                       (int)i * (int)UW2_PORTMENU_ROW_STEP;
        const int x1 = (int)(pm->col + UW2_PORTMENU_TEXT_DX) * 8;
        const int x2 = (int)(pm->col + pm->width + UW2_PORTMENU_TEXT_DX_R) * 8;

        if (x >= x1 && x < x2 && y >= py && y < py + (int)UW2_PORTMENU_ITEM_H) {
            return (int)i;
        }
    }
    return -1;
}

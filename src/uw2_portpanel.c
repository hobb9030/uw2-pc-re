/* uw2_portpanel.c - port screen panel: data from the image, layout, drawing.
 *
 * Everything is taken from the `MAIN.EXE` code; reproduction commands — in the
 * `uw2_portpanel.h` header and in `notes/findings/port-screen.md` §11.
 */
#include "uw2_portpanel.h"

#include <stdio.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Reading from the image                                               */
/* ------------------------------------------------------------------ */

static unsigned rd16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static uint32_t rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

/* DS address -> image offset (DS = paragraph 0x3657). */
static size_t img_of_ds(unsigned ds)
{
    return (size_t)UW2_DS_OFFSET + (size_t)ds;
}

/* Copy a NUL-terminated string from the image (at most max-1 bytes). */
static int copy_cstr(const uint8_t *image, size_t image_size, size_t at, char *out,
                     size_t max)
{
    size_t i = 0;

    if (at >= image_size || max == 0u) {
        return 0;
    }
    while (at + i < image_size && image[at + i] != 0u && i + 1u < max) {
        out[i] = (char)image[at + i];
        ++i;
    }
    out[i] = '\0';
    return i > 0u;
}

int uw2_portpanel_load(const uint8_t *image, size_t image_size,
                       uw2_portpanel_assets *out, uw2_err *err)
{
    unsigned i;

    if (image == NULL || out == NULL) {
        uw2_err_set(err, "port panel: empty arguments");
        return 0;
    }
    memset(out, 0, sizeof(*out));
    if (img_of_ds(UW2_PP_TABBASE_DS + UW2_PP_TABS * 4u) + 4u > image_size) {
        uw2_err_set(err, "port panel: image shorter than %#zx B", image_size);
        return 0;
    }

    /* 12 records of 9 B: (x1, y1, x2, y2, key) */
    for (i = 0; i < UW2_PP_HITS; i++) {
        const uint8_t *p = image + img_of_ds(UW2_PP_HITS_DS) + (size_t)i * 9u;

        out->hit[i].x1 = rd16(p);
        out->hit[i].y1 = rd16(p + 2);
        out->hit[i].x2 = rd16(p + 4);
        out->hit[i].y2 = rd16(p + 6);
        out->hit[i].key = p[8];
    }
    /* 12 pointer words to month abbreviations (DS:0x8ED0) */
    for (i = 0; i < 12u; i++) {
        const unsigned ptr = rd16(image + img_of_ds(UW2_PP_MONTHTAB_DS) + (size_t)i * 2u);

        if (!copy_cstr(image, image_size, img_of_ds(ptr), out->month[i],
                       sizeof out->month[i])) {
            uw2_err_set(err, "port panel: month %u unreadable (DS:%#x)", i, ptr);
            return 0;
        }
    }
    out->month_count = 12u;

    if (!copy_cstr(image, image_size, img_of_ds(UW2_PP_FAME_ADVENTURE_DS),
                   out->fame_label[0], sizeof out->fame_label[0]) ||
        !copy_cstr(image, image_size, img_of_ds(UW2_PP_FAME_PIRACY_DS),
                   out->fame_label[1], sizeof out->fame_label[1]) ||
        !copy_cstr(image, image_size, img_of_ds(UW2_PP_FAME_TRADE_DS),
                   out->fame_label[2], sizeof out->fame_label[2])) {
        uw2_err_set(err, "port panel: glory labels unreadable");
        return 0;
    }
    if (!copy_cstr(image, image_size, img_of_ds(UW2_PP_SUPPLY_DS), out->supply_text,
                   sizeof out->supply_text)) {
        uw2_err_set(err, "port panel: «Supply port» string unreadable");
        return 0;
    }
    /* District length: a jmp table of 13 words right in the code (`0x860C`:
 * `shl ax,1; xchg bx,ax; jmp word ptr cs:[bx-0x79EF]`), and each target has
 * `mov si,N` (`BE NN 00`) — N is the length `L`; otherwise (ID > 0xC)
 * the code takes the length of the port NAME (`mov si,[bp-2]`, 0x862B). */
    for (i = 0; i < UW2_PP_MARKET_COUNT; i++) {
        const unsigned target =
            rd16(image + UW2_PP_MARKETLEN_IMAGE + (size_t)i * 2u);

        if (target + 3u > image_size || image[target] != 0xBEu) {
            uw2_err_set(err, "port panel: target %#x of district length %u — not mov si,N",
                        target, i);
            return 0;
        }
        out->market_len[i] = (uint8_t)rd16(image + target + 1u);
        if (out->market_len[i] == 0u || out->market_len[i] > 40u) {
            uw2_err_set(err, "port panel: district length %u = %u", i,
                        (unsigned)out->market_len[i]);
            return 0;
        }
    }
    /* far pointers of tab handlers: DS:0xAA08 + entry*4 */
    for (i = 0; i < UW2_PP_TABS; i++) {
        const unsigned entry = 8u + i;
        const uint8_t *p = image + img_of_ds(UW2_PP_TABBASE_DS) + (size_t)entry * 4u;

        out->tab[i].off = rd16(p);
        out->tab[i].seg = rd16(p + 2);
        out->tab[i].image = out->tab[i].seg * 16u + out->tab[i].off;
    }
    out->loaded = 1;
    return 1;
}

/* ------------------------------------------------------------------ */
/* Layout                                                              */
/* ------------------------------------------------------------------ */

static void add_fill(uw2_pp_layout *lay, unsigned col, unsigned y, unsigned w,
                     unsigned h, uint8_t color)
{
    uw2_pp_op *op;

    if (lay->count >= UW2_PP_LINES) {
        return;
    }
    op = &lay->op[lay->count++];
    memset(op, 0, sizeof(*op));
    op->kind = UW2_PP_OP_FILL;
    op->col = col;
    op->y = y;
    op->w = w;
    op->h = h;
    op->color = color;
}

static void add_text(uw2_pp_layout *lay, unsigned col, unsigned y, const char *text)
{
    uw2_pp_op *op;

    if (lay->count >= UW2_PP_LINES) {
        return;
    }
    op = &lay->op[lay->count++];
    memset(op, 0, sizeof(*op));
    op->kind = UW2_PP_OP_TEXT;
    op->col = col;
    op->y = y;
    snprintf(op->text, sizeof op->text, "%s", text);
}

static void add_textf(uw2_pp_layout *lay, unsigned col, unsigned y, const char *fmt,
                      unsigned value)
{
    char tmp[UW2_PP_TEXT_MAX];

    snprintf(tmp, sizeof tmp, fmt, (int)value);
    add_text(lay, col, y, tmp);
}

static void add_message(uw2_pp_layout *lay, unsigned col, unsigned y, unsigned number,
                        uw2_pp_message_fn msg, void *ctx)
{
    const char *text = (msg != NULL) ? msg(ctx, number) : NULL;

    if (text != NULL) {
        add_text(lay, col, y, text);
    } else {
        uw2_pp_op *op;

        if (lay->count >= UW2_PP_LINES) {
            return;
        }
        op = &lay->op[lay->count++];
        memset(op, 0, sizeof(*op));
        op->kind = UW2_PP_OP_TEXT;
        op->col = col;
        op->y = y;
        op->message = number;
    }
}

/* 70 − n/2 — so the code computes: `mov ax,**; cdq; sub ax,dx; sar ax,1;
 * sub ax,46h; neg ax` (0x85C5 and 0x864E). */
static unsigned centred_col(unsigned n)
{
    const unsigned half = n / 2u;

    return (half < 70u) ? (70u - half) : 0u;
}

int uw2_portpanel_layout(const uw2_portpanel_assets *assets, const uw2_save *save,
                         unsigned slot, unsigned port, uw2_pp_message_fn msg,
                         void *msg_ctx, uw2_pp_layout *out)
{
    uw2_save_slot_info si;
    uw2_save_port_info pi;
    uw2_save_portmeta_info pm;
    const uint8_t *b;
    unsigned hero = 0u;
    unsigned i;
    char tmp[UW2_PP_TEXT_MAX];
    uint16_t fame_word;

    if (assets == NULL || !assets->loaded || save == NULL || out == NULL) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    if (!uw2_save_slot(save, slot, &si)) {
        return 0;
    }
    if (port >= UW2_SAVE_PORTS) {
        return 0;
    }
    b = save->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;

    out->port = port;
    out->is_supply = (port >= 100u) ? 1u : 0u;

    /* --- date and time: four slot bytes = DS:0x734..0x737 --- */
    out->year_byte = b[UW2_SAVE_OFS_YEAR];
    out->month_byte = b[UW2_SAVE_OFS_MONTH];
    out->day_byte = b[UW2_SAVE_OFS_DAY];
    out->tick = b[UW2_SAVE_OFS_TICK];
    /* hour `(t/3 + 11) mod 12 + 1`, minutes `(t%3)*20`, `A` until tick 0x24 */
    out->hour12 = ((out->tick / 3u) + 11u) % 12u + 1u;
    out->minute = (out->tick % 3u) * 20u;
    out->afternoon = (out->tick >= 0x24u) ? 1u : 0u;

    /* --- fame: 14 B per hero from +0x5B6; fame type — by hero number --- */
    if (!uw2_save_protagonist(save, slot, &hero) || hero >= UW2_SAVE_FAME_HEROES) {
        hero = 0u;
    }
    out->hero = hero;
    switch (hero) {
    case 1u: case 2u: out->fame_kind = 1u; break;   /* Piracy */
    case 5u:          out->fame_kind = 2u; break;   /* Trade */
    default:          out->fame_kind = 0u; break;   /* Adventure: heroes 0, 3, 4 */
    }
    {
        const uint8_t *f = b + UW2_SAVE_OFS_FAME + (size_t)hero * UW2_SAVE_FAME_SIZE;

        /* hero record in the game — `DS:0x13DE + 14·hero`; its words +0/+2/+4 —
 * trade/piracy/adventure (in the same order as in the slot). */
        switch (out->fame_kind) {
        case 1u: fame_word = (uint16_t)rd16(f + 2); break;
        case 2u: fame_word = (uint16_t)rd16(f + 0); break;
        default: fame_word = (uint16_t)rd16(f + 4); break;
        }
    }
    out->fame_value = fame_word;
    snprintf(out->hero_label, sizeof out->hero_label, "%s",
             assets->fame_label[out->fame_kind]);

    /* --- gold: u32 +0x60A; ingots = gold / 10 000 --- */
    out->gold = rd32(b + UW2_SAVE_OFS_GOLD);
    out->ingots = out->gold / 10000u;

    /* --- port name and meta-record --- */
    if (!uw2_save_port(save, slot, port, &pi)) {
        return 0;
    }
    snprintf(out->port_name, sizeof out->port_name, "%s", pi.name);

    out->market_id = 0u;
    out->market_len = 0u;
    out->price_index = 0u;
    out->economy = out->market_invest = out->industry = out->shipyard_invest = 0u;
    if (!out->is_supply && uw2_save_portmeta(save, slot, port, &pm)) {
        out->economy = pm.economy;
        out->market_invest = pm.market_invest;
        out->industry = pm.industry;
        out->shipyard_invest = pm.shipyard_invest;
        out->price_index = pm.price_index;
        out->market_id = pm.market_id;
        out->market_len = (pm.market_id < UW2_PP_MARKET_COUNT)
                              ? assets->market_len[pm.market_id]
                              : (unsigned)strlen(out->port_name);
    }

    /* ------------------------------- operations in code order 0xD9DC ------ */
    /* 0x8404: year (1, 32) "15%2d" from DS:0x0734 + 1 */
    snprintf(tmp, sizeof tmp, "15%2d", (int)(out->year_byte + 1u));
    add_text(out, 1u, 32u, tmp);
    /* 0x8421: date (1, 16) "%s.%2d" — month from the table, day + 1 */
    {
        const unsigned mi = (out->month_byte < assets->month_count) ? out->month_byte : 0u;

        snprintf(tmp, sizeof tmp, "%s.%2d", assets->month[mi],
                 (int)(out->day_byte + 1u));
        add_text(out, 1u, 16u, tmp);
    }
    /* 0x844B: time (1, 144) "%2d:%02d %c.M" */
    snprintf(tmp, sizeof tmp, "%2d:%02d %c.M", (int)out->hour12, (int)out->minute,
             out->afternoon ? 'P' : 'A');
    add_text(out, 1u, 144u, tmp);
    /* 0x8497: line step DS:0x87F6 = 0x10, left boundary DS:0x87F8 = 0x3D */
    /* 0x8504/0x851B/0x854A/0x8575: fame label and gold (left column) */
    add_text(out, 1u, 256u, out->hero_label);
    add_textf(out, 5u, 272u, "%5u", out->fame_value);
    add_textf(out, 5u, 320u, "%5d", (unsigned)(out->gold % 10000u));
    add_textf(out, 5u, 360u, "%5u", out->ingots);
    /* 0x857A: opaque background — fill (61, 24, 18, 16) with color 7 */
    add_fill(out, UW2_PP_FILL_COL, UW2_PP_FILL_Y, UW2_PP_FILL_W, UW2_PP_FILL_H,
             UW2_PP_FILL_COLOR);
    /* 0x859C: 17 spaces from (61, 8) — erase the tail of the name line */
    {
        char blanks[UW2_PP_BLANK_N + 1u];

        for (i = 0; i < UW2_PP_BLANK_N; i++) {
            blanks[i] = ' ';
        }
        blanks[UW2_PP_BLANK_N] = '\0';
        add_text(out, UW2_PP_BLANK_COL, UW2_PP_BLANK_Y, blanks);
    }
    /* 0x85B0: port name centered in column 70, row 8 */
    add_text(out, centred_col((unsigned)strlen(out->port_name)), 8u, out->port_name);
    /* 0x85EE: y += line step (0x10) -> row 24; 0x864C/0x867F: district */
    if (out->is_supply) {
        add_text(out, 65u, 24u, assets->supply_text);
    } else {
        add_message(out, centred_col(out->market_len), 24u,
                    UW2_PP_AREA_MESSAGE + out->market_id, msg, msg_ctx);
    }
    /* 0x869A…0x8737: economy and price index — only in regular ports */
    if (!out->is_supply) {
        add_textf(out, 70u, 96u, "%5d", out->economy);
        add_textf(out, 70u, 128u, "%5u", out->market_invest);
        add_textf(out, 70u, 184u, "%5d", out->industry);
        add_textf(out, 70u, 216u, "%5u", out->shipyard_invest);
        add_textf(out, 70u, 272u, "%4d", out->price_index);
    }

    (void)si;
    return 1;
}

/* ------------------------------------------------------------------ */
/* Hit testing                                                         */
/* ------------------------------------------------------------------ */

/* Parsing `0x20B3E` (image `0x1B53E`): the first matching record wins;
 * a record matches if the key code equals its code OR the pointer is inside its
 * rectangle; with code 0 there is no hit (`cmp byte [bp-0xa],0`). */
uw2_pp_action uw2_portpanel_hit_test(const uw2_portpanel_assets *assets,
                                     int x, int y, unsigned char key)
{
    unsigned i;

    if (assets == NULL || !assets->loaded || key == 0u) {
        return UW2_PP_ACTION_NONE;
    }
    for (i = 0; i < UW2_PP_HITS; i++) {
        const uw2_pp_hit *h = &assets->hit[i];
        const int inside = (x >= (int)h->x1) && (x <= (int)h->x2) &&
                           (y >= (int)h->y1) && (y <= (int)h->y2);

        if (key != h->key && !inside) {
            continue;
        }
        if (i < 4u) {
            return (uw2_pp_action)(i + 1u);
        }
        if (i < 8u) {
            return (uw2_pp_action)(i - 3u);
        }
        return (uw2_pp_action)i;
    }
    return UW2_PP_ACTION_NONE;
}

const char *uw2_portpanel_action_name(uw2_pp_action action)
{
    switch (action) {
    case UW2_PP_ACTION_UP: return "up";
    case UW2_PP_ACTION_RIGHT: return "right";
    case UW2_PP_ACTION_DOWN: return "down";
    case UW2_PP_ACTION_LEFT: return "left";
    case UW2_PP_ACTION_TAB_FLEET: return "Fleet tab (0x26365)";
    case UW2_PP_ACTION_TAB_CREW: return "Crew tab (0x26480)";
    case UW2_PP_ACTION_TAB_INFO: return "Info tab (0x2652C)";
    case UW2_PP_ACTION_TAB_NAV: return "Navigation tab (0x266AC)";
    default: return "no";
    }
}

/* ------------------------------------------------------------------ */
/* Drawing                                                             */
/* ------------------------------------------------------------------ */

unsigned uw2_portpanel_draw(const uw2_font *font,
                            const uw2_portpanel_assets *assets,
                            uint8_t *canvas, int w, int h,
                            const uw2_pp_layout *layout)
{
    unsigned drawn = 0;
    unsigned i;

    (void)assets;
    if (canvas == NULL || layout == NULL) {
        return 0;
    }
    for (i = 0; i < layout->count; i++) {
        const uw2_pp_op *op = &layout->op[i];

        if (op->kind == UW2_PP_OP_FILL) {
            unsigned bx;

            for (bx = 0; bx < op->w; bx++) {
                int px;
                unsigned row;

                for (row = 0; row < op->h; row++) {
                    const int py = (int)(op->y + row);

                    if (py < 0 || py >= h) {
                        continue;
                    }
                    for (unsigned bit = 0; bit < 8u; bit++) {
                        px = (int)((op->col + bx) * 8u + bit);
                        if (px < 0 || px >= w) {
                            continue;
                        }
                        canvas[(size_t)py * (size_t)w + (size_t)px] = op->color;
                    }
                }
            }
            ++drawn;
            continue;
        }
        if (op->text[0] == '\0') {
            continue;                       /* message number without text */
        }
        /* panel text: color 0 on opaque background 7, style 1 (bold) */
        {
            unsigned col = op->col;

            /* spaces are output too: the cell has an opaque background (ESC B7),
 * so the line paints the field beneath it — as in the game, where
 * a "stray" pixel of the drawing is covered that way (research, ports.md,
 * §"Port screen side panel"). */
            for (const char *p = op->text; *p != '\0'; ++p, ++col) {
                uw2_font_draw_cell_index(font, canvas, w, h, (int)(col * 8u),
                                         (int)op->y, (unsigned char)*p, 0u, 7u,
                                         UW2_TEXT_STYLE_BOLD);
            }
        }
        ++drawn;
    }
    return drawn;
}

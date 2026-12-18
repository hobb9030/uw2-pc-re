/* uw2_matecard.c - "Mate Info" form (`0x1C515`): card data and geometry.
 *
 * See the header `uw2_matecard.h`; analysis in `notes/findings/port-screen.md` §18 and
 * research `JohanLi/.../game-details/fleet-info.md` (§"The Mate Info card").
 *
 * Everything is taken from the body `0x1C515` (image), coordinates are relative to column `dx`:
 *   `0x707B(c, 32, 43, 0, 352)` — window; `0x7A5A(c+2, 48, crewman)` — portrait;
 *   `0x906(c+18, 144, 1, 224, 2)` — bar; `0x44CE(c+15, 48)` — name (897);
 *   `0x44CE(c+11, 80)` — duty (0x4977 "%s of " + 925) and "\n";
 *   `0x41C7(DS:0xAC1F)`; 906 + `add [0x87F2],3` + 898; seven `0x44CE(c+2,144+32i)`
 *   with `0x4977(DS:0xAC21 "%-12s%3d")` and bar `0x90DF`+`0x91C0` at (c+2,164+32i);
 *   right column from `c+20`, y 144, step `DS:0x87F6` = 18.
 */
#include "uw2_matecard.h"

#include <string.h>

static unsigned rd16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static unsigned u_min(unsigned a, unsigned b)
{
    return (a < b) ? a : b;
}

static void copy_name(char *dst, size_t n, const uint8_t *src)
{
    size_t i = 0;

    if (dst == NULL || n == 0u) {
        return;
    }
    for (; i + 1u < n && i < 9u && src[i] != 0u; i++) {
        dst[i] = (char)src[i];
    }
    dst[i] = '\0';
}

const char *uw2_mc_table(const uint8_t *image, size_t image_size, uint16_t table_ds,
                         unsigned index)
{
    const size_t base = UW2_MC_DS_OFFSET + (size_t)table_ds + 2u * index;
    unsigned ptr;

    if (image == NULL || base + 1u >= image_size) {
        return NULL;
    }
    ptr = rd16(image + base);
    if (ptr == 0u || UW2_MC_DS_OFFSET + (size_t)ptr >= image_size) {
        return NULL;
    }
    return (const char *)(image + UW2_MC_DS_OFFSET + (size_t)ptr);
}

int uw2_mc_first_sailor(const uw2_save *s, unsigned slot, unsigned hero)
{
    const uint8_t *b;
    unsigned fleet;
    unsigned i;

    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS) {
        return -1;
    }
    b = s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
    fleet = b[UW2_SAVE_OFS_SAILORS + (size_t)hero * UW2_MC_SAILOR_BYTES +
              UW2_SAVE_SAILOR_FLEET];
    for (i = 0; i < UW2_SAVE_SAILORS; i++) {
        const uint8_t *sp = b + UW2_SAVE_OFS_SAILORS +
                            (size_t)i * UW2_MC_SAILOR_BYTES;

        if (sp[UW2_MC_S_FLEET] == fleet && sp[UW2_MC_S_DUTY] != 0u) {
            return (int)i;
        }
    }
    return -1;
}

int uw2_mc_read(const uw2_save *s, unsigned slot, unsigned sailor, unsigned mode,
                const uint8_t *image, size_t image_size, uw2_mc_card *out)
{
    const uint8_t *b;
    const uint8_t *sp;
    unsigned hero = 0;
    unsigned i;

    if (s == NULL || out == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS ||
        sailor >= UW2_SAVE_SAILORS) {
        return 0;
    }
    (void)image;
    (void)image_size;
    memset(out, 0, sizeof *out);
    b = s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
    sp = b + UW2_SAVE_OFS_SAILORS + (size_t)sailor * UW2_MC_SAILOR_BYTES;
    out->sailor = sailor;
    out->mode = mode;
    copy_name(out->first, sizeof out->first, sp + UW2_MC_S_NAME);
    copy_name(out->last, sizeof out->last, sp + UW2_MC_S_LAST);
    out->age = sp[UW2_MC_S_AGE];
    out->portrait = rd16(sp + UW2_MC_S_PORTRAIT);
    out->portrait_special = ((sp[UW2_MC_S_PORTRAIT + 1] & 0xC0u) != 0u) ? 1u : 0u;
    out->nation = sp[UW2_MC_S_NATION] & 0x0Fu;
    out->duty = sp[UW2_MC_S_DUTY];
    for (i = 0; i < UW2_MC_ATTRS; i++) {
        out->attr[i] = sp[UW2_MC_S_ATTR + i];
    }
    out->nav_level = sp[UW2_MC_S_NAVLVL];
    out->nav_exp = rd16(sp + UW2_MC_S_NAVEXP);
    out->battle_level = sp[UW2_MC_S_BATLVL];
    out->battle_exp = rd16(sp + UW2_MC_S_BATEXP);
    out->skills = sp[UW2_MC_S_SKILLS];
    /* protagonist — from the file header (`[0x1439]` of the image = slot hero) */
    (void)uw2_save_protagonist(s, slot, &hero);
    out->is_protagonist = (sailor == hero) ? 1 : 0;
    /* protagonist's rank — byte `+0x0D` of the fame record (`0x5942(hero)`) */
    out->rank = b[UW2_SAVE_OFS_FAME + (size_t)hero * 0x0Eu + UW2_MC_FAME_OF_PR];
    /* ship under command — exactly as `0x1C581`: in mode 1 we walk the 10
     * slots of the active fleet; as soon as a slot's captain (`provisions+0x1B`) equals
     * this crewman — remember the slot and from then on look only for it (`dx = 1`), and
     * until then remember the slot whose captain is the protagonist (`[0x1439]`). */
    if (mode != 0u) {
        const unsigned fleet = b[UW2_SAVE_OFS_SAILORS +
                                 (size_t)hero * UW2_MC_SAILOR_BYTES +
                                 UW2_SAVE_SAILOR_FLEET];

        if (fleet < UW2_SAVE_FLEETS) {
            const uint8_t *fl = b + UW2_SAVE_OFS_FLEETS +
                                (size_t)fleet * UW2_SAVE_FLEET_SIZE;
            unsigned ship = 0xFFu;
            int mine = 0;

            for (i = 0; i < UW2_SAVE_FLEET_SHIPS_N; i++) {
                const uint8_t *sl = fl + UW2_SAVE_FLEET_SHIPS +
                                    (size_t)i * UW2_SAVE_SHIP_SLOT;
                const uint8_t *prov = b + UW2_SAVE_OFS_PROVISIONS +
                                      (size_t)i * UW2_SAVE_PROVISION_SIZE;

                if ((sl[UW2_SAVE_SHIP_STATUS] & UW2_SAVE_SHIP_ON_MASK) !=
                    UW2_SAVE_SHIP_ON) {
                    continue;
                }
                if (prov[0x1B] == sailor) {
                    mine = 1;
                    ship = i;
                }
                if (!mine && prov[0x1B] == hero) {
                    ship = i;
                }
            }
            if (ship != 0xFFu) {
                const uint8_t *sl = fl + UW2_SAVE_FLEET_SHIPS +
                                    (size_t)ship * UW2_SAVE_SHIP_SLOT;
                const uint8_t *inst = b + UW2_SAVE_OFS_SHIPINST +
                                      (size_t)sl[UW2_SAVE_SHIP_INSTANCE] *
                                          UW2_SAVE_SHIPINST_SIZE;

                out->has_ship = 1;
                out->ship_slot = ship;
                copy_name(out->ship_name, sizeof out->ship_name, inst);
            }
        }
    }
    /* wage — from the crew roster (`DS:0x2BAD`/`0x2BCB`, 30 records) */
    for (i = 0; i < UW2_MC_ROSTER_N; i++) {
        if (b[UW2_MC_OFS_ROSTER + i] == (uint8_t)sailor &&
            sailor != UW2_MC_ROSTER_EMPTY) {
            out->wages = (unsigned)b[UW2_MC_OFS_WAGES + i] * UW2_MC_WAGE_SCALE;
            break;
        }
    }
    out->valid = 1;
    return 1;
}

void uw2_mc_layout_get(unsigned col, unsigned mode, uw2_mc_layout *out)
{
    unsigned i;
    int y;

    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof *out);
    out->panel_x = (int)col * 8;
    out->panel_y = (int)UW2_MC_PANEL_Y;
    out->panel_w = (int)UW2_MC_PANEL_W * 8;
    out->panel_h = (int)UW2_MC_PANEL_H;
    out->portrait_x = (int)(col + UW2_MC_PORTRAIT_ADD) * 8;
    out->portrait_y = UW2_MC_PORTRAIT_Y;
    out->strip_x = (int)(col + UW2_MC_STRIP_ADD) * 8;
    out->strip_y = UW2_MC_STRIP_Y;
    out->strip_w = 8;
    out->strip_h = UW2_MC_STRIP_H;
    out->name_x = (int)(col + UW2_MC_NAME_ADD2) * 8;
    out->name_y = UW2_MC_NAME_Y;
    out->duty_x = (int)(col + UW2_MC_NAME_ADD) * 8;
    out->duty_y = UW2_MC_DUTY_Y;
    out->loyal_x = (int)(col + UW2_MC_NAME_ADD) * 8;
    out->loyal_y = UW2_MC_DUTY_Y + (int)UW2_MC_LINE_STEP;
    out->age_extra_cols = 3;
    for (i = 0; i < UW2_MC_ATTRS; i++) {
        out->attr_x[i] = (int)(col + UW2_MC_ATTR_ADD) * 8;
        out->attr_y[i] = UW2_MC_ATTR_Y + UW2_MC_ATTR_DY * (int)i;
        out->bar_col[i] = (int)(col + UW2_MC_ATTR_ADD);
        /* `lea dx,[di+0xa4]`: 0xA4 is the absolute ordinate, di = i*32 */
        out->bar_y[i] = UW2_MC_BAR_Y_ADD + UW2_MC_ATTR_DY * (int)i;
    }
    out->right_x = (int)(col + UW2_MC_RIGHT_ADD) * 8;
    out->right_x_exp = (int)(col + UW2_MC_RIGHT_ADD + UW2_MC_EXP_ADD) * 8;
    out->right_x_skill = (int)(col + UW2_MC_RIGHT_ADD + UW2_MC_SKILL_X_ADD) * 8;
    y = UW2_MC_RIGHT_Y;
    out->right_y[0] = y;                             /* Rank / Wages (mode 1) */
    if (mode != 0u) {
        y += (int)UW2_MC_LINE_STEP;                  /* newline after it */
    }
    out->right_y[1] = y;                             /* Navigation Level */
    out->right_y[2] = y + (int)UW2_MC_LINE_STEP;     /* Experience (nav.)  */
    out->right_y[3] = out->right_y[2] + (int)UW2_MC_LINE_STEP;
    out->right_y[4] = out->right_y[3] + (int)UW2_MC_LINE_STEP;
    out->right_y[5] = out->right_y[4] + (int)UW2_MC_LINE_STEP + UW2_MC_SKILLS_DY;
    out->right_y[6] = out->right_y[5] + (int)UW2_MC_LINE_STEP;
}

/* Short bar `0x90DF(col, y)` + `0x91C0(col, y, value)`: same form as the
 * long one (`0x8F89`), but 62 pixels wide and 2 units per pixel. */
void uw2_mc_draw_short_bar(uint8_t *canvas, int w, int h, int col, int y,
                           unsigned value, uint8_t red, uint8_t blue)
{
    const int x0 = col * 8 + 4;
    const unsigned p = u_min(100u, value) / 2u;      /* 0..50 pixels */

    if (canvas == NULL) {
        return;
    }
    /* 0x906(col+1, y, 7, 8, color 5) — track */
    for (int row = y; row < y + (int)UW2_MC_BAR_H; row++) {
        for (int x = (col + 1) * 8; x < (col + 1 + (int)UW2_MC_BAR_TRACK) * 8;
             x++) {
            if (x >= 0 && x < w && row >= 0 && row < h) {
                canvas[(size_t)row * (size_t)w + (size_t)x] =
                    (uint8_t)UW2_MC_BAR_INK;
            }
        }
    }
    /* 0x3BB5: ends x0..x0+5 and x0+56..x0+61 */
    for (int row = y; row < y + (int)UW2_MC_BAR_H; row++) {
        for (int k = 0; k < UW2_MC_BAR_W; k++) {
            const int x = x0 + k;

            if (!(k < UW2_MC_BAR_ENDS || k >= UW2_MC_BAR_W - UW2_MC_BAR_ENDS)) {
                continue;
            }
            if (x >= 0 && x < w && row >= 0 && row < h) {
                canvas[(size_t)row * (size_t)w + (size_t)x] =
                    (uint8_t)UW2_MC_BAR_INK;
            }
        }
    }
    /* 0x38D4: outer frame in color 0 (x0..x0+61, y..y+7) and inner
     * (x0+5..x0+56, y+1..y+6) */
    for (int k = 0; k < UW2_MC_BAR_W; k++) {
        const int x = x0 + k;
        const int ys[2] = { y, y + (int)UW2_MC_BAR_H - 1 };

        for (int which = 0; which < 2; which++) {
            if (x >= 0 && x < w && ys[which] >= 0 && ys[which] < h) {
                canvas[(size_t)ys[which] * (size_t)w + (size_t)x] = 0u;
            }
        }
    }
    for (int row = y; row < y + (int)UW2_MC_BAR_H; row++) {
        const int xs[2] = { x0, x0 + UW2_MC_BAR_W - 1 };

        for (int which = 0; which < 2; which++) {
            if (xs[which] >= 0 && xs[which] < w && row >= 0 && row < h) {
                canvas[(size_t)row * (size_t)w + (size_t)xs[which]] = 0u;
            }
        }
    }
    for (int k = 0; k <= UW2_MC_BAR_INNER_W - (int)UW2_MC_BAR_INNER_ADD; k++) {
        const int x = x0 + UW2_MC_BAR_INNER_ADD + k;
        const int ys[2] = { y + 1, y + (int)UW2_MC_BAR_H - 2 };

        for (int which = 0; which < 2; which++) {
            if (x >= 0 && x < w && ys[which] >= 0 && ys[which] < h) {
                canvas[(size_t)ys[which] * (size_t)w + (size_t)x] = 0u;
            }
        }
    }
    for (int row = y + 1; row < y + (int)UW2_MC_BAR_H - 1; row++) {
        const int xs[2] = { x0 + UW2_MC_BAR_INNER_ADD,
                            x0 + UW2_MC_BAR_INNER_W };

        for (int which = 0; which < 2; which++) {
            if (xs[which] >= 0 && xs[which] < w && row >= 0 && row < h) {
                canvas[(size_t)row * (size_t)w + (size_t)xs[which]] = 0u;
            }
        }
    }
    /* 0x370A: lines in color 7 — top and left of the outer, bottom and right of the inner */
    for (int k = 0; k < UW2_MC_BAR_W; k++) {
        const int x = x0 + k;

        if (x >= 0 && x < w && y >= 0 && y < h) {
            canvas[(size_t)y * (size_t)w + (size_t)x] = 7u;
        }
    }
    for (int row = y; row < y + (int)UW2_MC_BAR_H; row++) {
        if (x0 >= 0 && x0 < w && row >= 0 && row < h) {
            canvas[(size_t)row * (size_t)w + (size_t)x0] = 7u;
        }
    }
    for (int k = 0; k <= UW2_MC_BAR_INNER_W - (int)UW2_MC_BAR_INNER_ADD; k++) {
        const int x = x0 + UW2_MC_BAR_INNER_ADD + k;
        const int yy = y + (int)UW2_MC_BAR_H - 2;

        if (x >= 0 && x < w && yy >= 0 && yy < h) {
            canvas[(size_t)yy * (size_t)w + (size_t)x] = 7u;
        }
    }
    for (int row = y + 1; row < y + (int)UW2_MC_BAR_H - 1; row++) {
        const int xx = x0 + UW2_MC_BAR_INNER_W;

        if (xx >= 0 && xx < w && row >= 0 && row < h) {
            canvas[(size_t)row * (size_t)w + (size_t)xx] = 7u;
        }
    }
    /* 0x91C0: value — `value/2` pixels in `red` from 8*col+10 (50
     * pixels = 100), the remainder in `blue` up to 8*col+59 */
    for (int row = y + 2; row <= y + (int)UW2_MC_BAR_H - 3; row++) {
        for (int k = 0; k < (int)UW2_MC_BAR_VALUE_W; k++) {
            const int x = col * 8 + (int)UW2_MC_BAR_VALUE_X + k;
            uint8_t ink;

            if (x < 0 || x >= w || row < 0 || row >= h) {
                continue;
            }
            if ((unsigned)k < p) {
                ink = red;
            } else if (p < UW2_MC_BAR_VALUE_W) {
                ink = blue;
            } else {
                continue;
            }
            canvas[(size_t)row * (size_t)w + (size_t)x] = ink;
        }
    }
}

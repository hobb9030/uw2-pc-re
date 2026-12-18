/* uw2_item.c - item: slot record, card, Equip/Use (`0x29D47`,
 * `0x29BE4`, `0x29D85`, `0x2A2C4`). See the header `uw2_item.h`.
 *
 * Data and logic only — no SDL: drawing lives in `port/main.c`
 * (`city_item_card_draw`). */
#include "uw2_item.h"

#include <stdio.h>
#include <string.h>

#include "uw2_font.h"   /* UW2_DS_OFFSET */

/* DS base offset in the image. */
static unsigned it_rd16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

/* String DS:NNNN (null-terminated) — or `def`. */
static const char *it_ds(const uint8_t *image, size_t image_size,
                         uint16_t off, const char *def)
{
    const size_t at = (size_t)UW2_DS_OFFSET + (size_t)off;

    if (image == NULL || at >= image_size) {
        return def;
    }
    return (const char *)(image + at);
}

/* Slot data: bytes `slot` from the save file (NULL — out of bounds). */
static const uint8_t *it_slot(const uw2_save *s, unsigned slot)
{
    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS ||
        s->size < UW2_SAVE_HEADER + ((size_t)slot + 1u) * UW2_SAVE_SLOT_SIZE) {
        return NULL;
    }
    return s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
}

int uw2_it_rec_read(const uw2_save *s, unsigned slot, unsigned num,
                    uw2_it_rec *out)
{
    const uint8_t *b = it_slot(s, slot);
    const uint8_t *r;
    unsigned n = 0;

    if (b == NULL || out == NULL || num >= UW2_IT_COUNT) {
        return 0;
    }
    /* `0x5A32`: `mov al,16h; mul [bp-2]; add ax,7F58h` (DS:0x7F58 = slot
     * +0x7130: 0x7F58 − 0xE28) */
    r = b + UW2_IT_TABLE_OFS + (size_t)UW2_IT_REC_SIZE * (size_t)num;
    memset(out, 0, sizeof *out);
    out->num = num;
    for (n = 0; n < UW2_IT_NAME_MAX && r[UW2_IT_OF_NAME + n] != 0u; n++) {
        out->name[n] = (char)r[UW2_IT_OF_NAME + n];
    }
    out->name[n] = '\0';
    out->pic = r[UW2_IT_OF_PIC];                        /* `29C64: [si+11h]` */
    out->kao_rec = UW2_IT_KAO_BASE + UW2_IT_KAO_PIC + out->pic;
    out->price = it_rd16(r + UW2_IT_OF_PRICE) * 100u;   /* research: 100 × field */
    out->rating = r[UW2_IT_OF_RATING];                  /* `29CB0: [si+14h]` */
    out->type = r[UW2_IT_OF_FLAGS] & UW2_IT_KIND_MASK;  /* `29C4B: and bx,0Fh` */
    out->in_use = (r[UW2_IT_OF_FLAGS] & UW2_IT_F_IN_USE) ? 1 : 0;
    return 1;
}

const char *uw2_it_type_name(const uint8_t *image, size_t image_size,
                             unsigned type)
{
    if (image == NULL ||
        (size_t)UW2_DS_OFFSET + UW2_IT_DS_TYPES +
                2u * (size_t)UW2_IT_KINDS >
            image_size) {
        return NULL;
    }
    if (type >= UW2_IT_KINDS) {
        type = UW2_IT_KINDS - 1u;
    }
    return it_ds(image, image_size,
                 (uint16_t)it_rd16(image + UW2_DS_OFFSET + UW2_IT_DS_TYPES +
                                   2u * type),
                 "");
}

unsigned uw2_it_grade_index(unsigned type, unsigned rating)
{
    /* `29CAC`..`29D0E`: blades — `di = (grade − 5) / 6`, but `4` at
     * grade >= 0x23; armor — `(grade − 10) / 10`, but `4` at > 0x28.
     * Division is SIGNED (toward zero), like `idiv`/`cdq` in the code. */
    if (type <= 3u) {
        if (rating >= UW2_IT_SWORD_STAR) {
            return UW2_IT_GRADE_STAR;
        }
        {
            const int v = ((int)rating - (int)UW2_IT_SWORD_SUB) /
                          (int)UW2_IT_SWORD_DIV;

            return (v < 0) ? 0u : (unsigned)v;
        }
    }
    if (type == UW2_IT_K_ARMOR) {
        if (rating > UW2_IT_ARMOR_STAR) {
            return UW2_IT_GRADE_STAR;
        }
        {
            const int v = ((int)rating - (int)UW2_IT_ARMOR_SUB) /
                          (int)UW2_IT_ARMOR_DIV;

            return (v < 0) ? 0u : (unsigned)v;
        }
    }
    return UW2_IT_GRADES;          /* types 4 and 5 have no grade */
}

int uw2_it_mes_read(const char *mes, size_t mes_size, unsigned num, char *out,
                    size_t out_n)
{
    const uint8_t *r;
    size_t n = 0;

    if (mes == NULL || out == NULL || out_n == 0u || num >= UW2_IT_COUNT ||
        (size_t)(num + 1u) * UW2_IT_MES_REC > mes_size) {
        return 0;
    }
    /* `29BF2`: `mov al,0ACh; mul number` — record 0xAC B */
    r = (const uint8_t *)mes + (size_t)UW2_IT_MES_REC * (size_t)num;
    for (n = 0; n + 1u < out_n && n < UW2_IT_MES_REC && r[n] != 0u; n++) {
        out[n] = (char)r[n];
    }
    out[n] = '\0';
    return 1;
}

int uw2_it_card_get(const uw2_save *s, unsigned slot, unsigned num,
                    const uint8_t *image, size_t image_size,
                    const char *mes, size_t mes_size,
                    const uw2_text_bank *menu, int show_in_use,
                    uw2_it_card *out)
{
    uw2_it_rec rec;
    const char *tname;
    unsigned gi;
    const char *g;

    if (out == NULL || !uw2_it_rec_read(s, slot, num, &rec)) {
        return 0;
    }
    memset(out, 0, sizeof *out);
    /* window: `0x721A(ax=0x0C, dx=0x80, bx=0x30, style 1, h=0xB0)` */
    out->win_col = UW2_IT_WIN_COL;
    out->win_y = UW2_IT_WIN_Y;
    out->win_w = UW2_IT_WIN_W;
    out->win_h = UW2_IT_WIN_H;
    out->win_style = UW2_IT_WIN_STYLE;
    out->kao_x = UW2_IT_KAO_COL * 8;      /* (128, 192) */
    out->kao_y = UW2_IT_KAO_Y;
    out->kao_rec = rec.kao_rec;
    out->name_x = UW2_IT_NAME_COL * 8;
    out->name_y = UW2_IT_NAME_Y;
    out->name_left = UW2_IT_NAME_LEFT;
    out->name_right = UW2_IT_NAME_RIGHT;
    out->grade_x = UW2_IT_GRADE_COL * 8;
    out->grade_y = UW2_IT_GRADE_Y;
    out->desc_x = UW2_IT_DESC_COL * 8;
    out->desc_y = UW2_IT_DESC_Y;
    out->desc_left = UW2_IT_DESC_LEFT;
    out->desc_right = UW2_IT_DESC_RIGHT;
    out->desc_step = UW2_IT_DESC_STEP;
    out->in_use = (show_in_use != 0 && rec.in_use != 0) ? 1 : 0;
    (void)snprintf(out->name, sizeof out->name, "%s", rec.name);
    tname = uw2_it_type_name(image, image_size, rec.type);
    (void)snprintf(out->type, sizeof out->type, "%s",
                   (tname != NULL) ? tname : "");
    /* grade: blades — message 1371, armor — 1372 (types 4/5 have no string) */
    out->grade_msg = 0u;
    out->grade = NULL;
    gi = uw2_it_grade_index(rec.type, rec.rating);
    g = (menu != NULL && gi < UW2_IT_GRADES)
            ? uw2_text_at(menu, UW2_IT_GRADE_MENU, (size_t)gi)
            : NULL;
    if (rec.type <= 3u) {
        out->grade_msg = 1371u;
        out->grade = g;
    } else if (rec.type == UW2_IT_K_ARMOR) {
        out->grade_msg = 1372u;
        out->grade = g;
    }
    (void)uw2_it_mes_read(mes, mes_size, num, out->desc, sizeof out->desc);
    return 1;
}

unsigned uw2_it_equip_message(const uw2_save *s, unsigned slot, unsigned num)
{
    uw2_it_rec rec;

    if (!uw2_it_rec_read(s, slot, num, &rec)) {
        return 0u;
    }
    if (rec.type >= UW2_IT_K_INSTRUMENT) {
        return UW2_IT_MSG_NOT_EQUIPPABLE;   /* `29D9A: cmp al,7; jb` → 148 */
    }
    if (rec.in_use != 0) {
        return UW2_IT_MSG_TAKEN_OFF;        /* `29DB9: test [di+15h],10h` → 339 */
    }
    return UW2_IT_MSG_PUT_IT_ON;            /* `29DDE` → 378 + YES/NO */
}

/* Item class for Equip: 0 — blades (types 0..3), 1 — shield/protector
 * (4..5), 2 — armor (6), -1 — does not participate (`29E47`..`29E5E`). */
static int it_equip_class(unsigned type)
{
    if (type <= 3u) {
        return 0;
    }
    if (type <= 5u) {
        return 1;
    }
    if (type == UW2_IT_K_ARMOR) {
        return 2;
    }
    return -1;
}

void uw2_it_equip_flags(const uw2_save *s, unsigned slot, unsigned num,
                        int confirm, uint8_t out[UW2_IT_INVENTORY])
{
    const uint8_t *b = it_slot(s, slot);
    uw2_it_rec sel;
    int cls[3] = { -1, -1, -1 };    /* blades, shield/protector, armor */
    unsigned i;

    if (out == NULL) {
        return;
    }
    for (i = 0; i < UW2_IT_INVENTORY; i++) {
        out[i] = 2u;                    /* do not touch */
    }
    if (b == NULL || !uw2_it_rec_read(s, slot, num, &sel) ||
        sel.type >= UW2_IT_K_INSTRUMENT) {
        return;
    }
    if (sel.in_use != 0) {
        /* `29DD7`: already equipped → clear bit 0x10 (and only for it) */
        for (i = 0; i < UW2_IT_INVENTORY; i++) {
            if (b[UW2_SAVE_OFS_ITEMS + i] == (uint8_t)num) {
                out[i] = 0u;
                return;
            }
        }
        return;
    }
    if (confirm == 0) {
        return;                         /* "no" to question 378 — nothing */
    }
    /* `29DFF`..`29EDC` verbatim: first, for ALL occupied items with bit 0x10
     * the bit is cleared (`and byte [si+0x15],0xEF`), and the number is put in its
     * class (`[bp-8]` blades, `[bp-7]` shield/protector, `[bp-6]` armor);
     * the selected number goes into its class too; then in each non-empty class
     * the bit is SET (`or byte [bx+0x15],0x10`). Practical result: the selected
     * item gets the bit, its own class loses the bit on the previous one, while
     * equipped items from OTHER classes remain (their number is in their class). */
    for (i = 0; i < UW2_IT_INVENTORY; i++) {
        uw2_it_rec r;
        int c;

        if (b[UW2_SAVE_OFS_ITEMS + i] == UW2_IT_EMPTY ||
            !uw2_it_rec_read(s, slot, b[UW2_SAVE_OFS_ITEMS + i], &r) ||
            r.in_use == 0) {
            continue;
        }
        out[i] = 0u;                    /* clear 0x10 */
        c = it_equip_class(r.type);
        if (c >= 0) {
            cls[c] = (int)i;            /* the last in the class — as in the code */
        }
    }
    {
        const int c = it_equip_class(sel.type);

        if (c < 0) {
            return;
        }
        for (i = 0; i < UW2_IT_INVENTORY; i++) {
            if (b[UW2_SAVE_OFS_ITEMS + i] == (uint8_t)num) {
                cls[c] = (int)i;        /* the selected one — into its class */
                break;
            }
        }
    }
    for (i = 0; i < 3u; i++) {
        if (cls[i] >= 0) {
            out[cls[i]] = 1u;           /* set 0x10 */
        }
    }
}

void uw2_it_use(const uw2_save *s, unsigned slot, unsigned num, int at_sea,
                uint8_t flags, unsigned tick, uw2_it_use_result *out)
{
    const uint8_t *b = it_slot(s, slot);
    uw2_it_rec rec;
    unsigned i;

    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof *out);
    out->consume_slot = UW2_IT_INVENTORY;
    if (b == NULL || !uw2_it_rec_read(s, slot, num, &rec)) {
        return;
    }
    switch (rec.type) {
    case UW2_IT_K_INSTRUMENT:
        /* `2A167: cmp byte [0xE32],0FFh; je` → at sea, measurement; in port 756 */
        if (at_sea != 0) {
            out->not_ported = 1;        /* latitude/longitude measurement — not a port */
        } else {
            out->msg = UW2_IT_MSG_MEASURE_PORT;
        }
        return;
    case UW2_IT_K_AID:
        /* `29FCF`: table `cs:0xB9EF` by `number − 0x17` (6 records) */
        if (num == UW2_IT_NUM_WATCH) {
            out->clock = 1;
        } else if (num == UW2_IT_NUM_CAT) {
            out->msg = UW2_IT_MSG_MEOW;
        } else if (num == UW2_IT_NUM_TELESCOPE || num == 0x1Au ||
                   num == 0x1Bu || num == 0x1Cu) {
            out->msg = UW2_IT_MSG_SEE_FAR;
        } else {
            out->msg = UW2_IT_MSG_USE_ANY;
        }
        return;
    case UW2_IT_K_EMERGENCY:
        if (num == UW2_IT_NUM_RATS) {
            /* `2A00D` */
            out->msg = ((flags & UW2_IT_FL_RATS) != 0u)
                           ? UW2_IT_MSG_RATS_GONE
                           : UW2_IT_MSG_NOTHING_SPECIAL;
        } else if (num == UW2_IT_NUM_LIME) {
            /* `2A039`: `([0xE37] & 0x0F) - 1 == 0` → storm cleared */
            if ((flags & UW2_IT_FL_STORM) == 1u) {
                out->msg = (tick < 0x0Cu || tick >= 0x3Cu)
                               ? UW2_IT_MSG_STORM_NIGHT
                               : UW2_IT_MSG_STORM_DAY;
            } else {
                out->msg = UW2_IT_MSG_NOTHING_HAPPENED;
            }
        } else if (num == UW2_IT_NUM_BALM) {
            /* `2A096` */
            out->msg = ((flags & UW2_IT_FL_SCURVY) != 0u)
                           ? UW2_IT_MSG_CURED_SCURVY
                           : UW2_IT_MSG_DELICIOUS;
        } else {
            out->msg = UW2_IT_MSG_USE_ANY;
        }
        /* `2A0EF`: ALWAYS consumed — the first inventory byte with this number */
        out->consume = 1;
        for (i = 0; i < UW2_IT_INVENTORY; i++) {
            if (b[UW2_SAVE_OFS_ITEMS + i] == (uint8_t)num) {
                out->consume_slot = i;
                break;
            }
        }
        (void)s;
        return;
    case UW2_IT_K_MAP:
        out->not_ported = 1;            /* `2A2BC` → `0x1DA8C`: treasure map */
        return;
    default:
        /* `29EE4`: table `cs:0xB90E` — 1385 (0..3, 5), 1386 (4), 1387 (6),
         * 1388 (type > 6) */
        if (rec.type <= 3u || rec.type == 5u) {
            out->msg = UW2_IT_MSG_USE_ARMS;
        } else if (rec.type == 4u) {
            out->msg = UW2_IT_MSG_USE_SHIELD;
        } else if (rec.type == UW2_IT_K_ARMOR) {
            out->msg = UW2_IT_MSG_USE_ARMOR;
        } else {
            out->msg = UW2_IT_MSG_USE_ANY;
        }
        return;
    }
}

int uw2_it_clock_text(unsigned tick, char *out, size_t out_n)
{
    unsigned hour, min, half;

    if (out == NULL || out_n == 0u) {
        return 0;
    }
    /* `29F39`..`29F4C`: hour = (tick/3) % 12, 0 → 12 */
    hour = (tick / 3u) % 12u;
    if (hour == 0u) {
        hour = 12u;
    }
    /* `29F69`..`29F7A`: minutes = (tick % 3) · 30 (a tick is 20 minutes, hence
     * :00/:30/:60 — as in the game) */
    min = (tick % 3u) * 30u;
    /* `29F59`: tick >= 0x18 → "PM", otherwise "AM" */
    half = (tick >= 0x18u) ? 1u : 0u;
    (void)snprintf(out, out_n, "%2u:%02u %s", hour, min,
                   (half != 0u) ? "PM" : "AM");
    return 1;
}

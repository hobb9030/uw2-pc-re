/* uw2_journal.c - party JOURNAL: record data and text (see uw2_journal.h).
 *
 * Analysis — `notes/findings/port-screen.md` §25.7/§26; addresses are image-relative.
 */
#include "uw2_journal.h"

#include <stdio.h>
#include <string.h>

#define JR_DS_OFFSET UW2_DS_OFFSET

static unsigned jr_rd16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

/* String from the image by DS offset. */
static const char *jr_ds(const uint8_t *image, size_t image_size, uint16_t ds,
                         const char *fallback)
{
    if (image != NULL && JR_DS_OFFSET + (size_t)ds < image_size) {
        const char *s = (const char *)(image + JR_DS_OFFSET + ds);

        return (s[0] != '\0') ? s : fallback;
    }
    return fallback;
}

/* String via a pointer word from the table (`DS:0x92A`, `0xA3A`, `0xAB9E`). */
static const char *jr_ptr(const uint8_t *image, size_t image_size,
                          uint16_t table, unsigned idx, const char *fallback)
{
    const size_t at = JR_DS_OFFSET + (size_t)table + 2u * (size_t)idx;

    if (image == NULL || idx >= 64u || at + 2u > image_size) {
        return fallback;
    }
    return jr_ds(image, image_size, (uint16_t)jr_rd16(image + at), fallback);
}

/* Slot record. */
static const uint8_t *jr_slot(const uw2_save *s, unsigned slot)
{
    if (s == NULL || s->data == NULL || slot >= UW2_SAVE_SLOTS) {
        return NULL;
    }
    return s->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
}

unsigned uw2_jr_count(const uw2_save *s, unsigned slot)
{
    return uw2_save_journal_count(s, slot);
}

unsigned uw2_jr_last_page(unsigned count)
{
    /* `0x1E0C7`: `ax = 0x4BB2(number)` = sign (0/1), `ax = number − sign`,
     * then `sar ax,2` → division by 4 */
    return (count > 0u) ? ((count - 1u) / UW2_JR_PER_PAGE) : 0u;
}

unsigned uw2_jr_open_page(unsigned count)
{
    /* `1E0DD: mov [bp-6],ax` (last) and `1E0E0: mov [bp-4],ax` (current) —
     * BOTH get the same value, i.e. the form opens on the LAST
     * page (newest records), not the first */
    return uw2_jr_last_page(count);
}

/* Message text: 0..999 — `MESSAGE.DAT`, 1000+ — `MESSAGE2.DAT` (number−1000). */
static const char *jr_message(const uw2_text_bank *msg,
                              const uw2_text_bank *msg2, unsigned number)
{
    if (number >= 1000u) {
        return (msg2 != NULL) ? uw2_text_at(msg2, (size_t)(number - 1000u), 0u)
                              : NULL;
    }
    return (msg != NULL) ? uw2_text_at(msg, (size_t)number, 0u) : NULL;
}

/* Port name: `0x59EE(al) + 4` = slot `+0x4F40 + 0x14·n + 4`. */
static const char *jr_port(const uint8_t *b, unsigned port)
{
    const char *s;

    if (b == NULL || port >= UW2_SAVE_PORTS) {
        return "?";
    }
    s = (const char *)(b + UW2_SAVE_OFS_PORTS +
                       (size_t)port * UW2_SAVE_PORT_SIZE + UW2_SAVE_PORT_NAME);
    return (s[0] != '\0') ? s : "?";
}

/* Sailor name: `0x5952(al)` = slot `+0x612 + 0x2A·n`; name from the start,
 * surname from +9 (each field 9 bytes). */
static const char *jr_sailor(const uint8_t *b, unsigned who, int last,
                             char *buf, size_t buf_n)
{
    const uint8_t *sa;
    size_t n = 0;

    if (buf == NULL || buf_n == 0u) {
        return "";
    }
    buf[0] = '\0';
    if (b == NULL || who >= UW2_SAVE_SAILORS) {
        return buf;
    }
    sa = b + UW2_SAVE_OFS_SAILORS + (size_t)who * UW2_SAVE_SAILOR_SIZE +
         (last != 0 ? 9u : 0u);
    for (; n + 1u < buf_n && n < 9u && sa[n] != 0u; n++) {
        buf[n] = (char)sa[n];
    }
    buf[n] = '\0';
    return buf;
}

/* Slot item name: `0x5A32(al)` = slot `+0x7130 + 0x16·n`, name from the start
 * of the record (null-terminated). Empty string if the number is absent. */
static const char *jr_item(const uint8_t *b, unsigned n)
{
    const size_t at = UW2_JR_ITEMS_OFS + (size_t)n * UW2_JR_ITEMS_SIZE;

    if (b == NULL || n >= UW2_JR_ITEMS_MAX ||
        at + UW2_JR_ITEMS_SIZE > UW2_SAVE_SLOT_SIZE) {
        return "";
    }
    return (const char *)(b + at);
}

/* Append text to the buffer (for subtype 25: three prints in a row, `0x1E493`). */
static void jr_append(char *buf, size_t buf_n, const char *text)
{
    size_t used;

    if (buf == NULL || buf_n == 0u || text == NULL) {
        return;
    }
    used = strlen(buf);
    if (used + 1u >= buf_n) {
        return;
    }
    (void)strncat(buf, text, buf_n - used - 1u);
}

int uw2_jr_entry(const uw2_save *s, unsigned slot, unsigned i,
                 const uint8_t *image, size_t image_size,
                 const uw2_text_bank *msg, const uw2_text_bank *msg2,
                 const uw2_text_bank *menu, uw2_jr_rec *out)
{
    const uint8_t *b;
    unsigned w[6];
    unsigned k;
    const char *tpl = NULL;
    uw2_si_arg args[5];
    unsigned nargs = 0;

    if (out == NULL) {
        return 0;
    }
    memset(out, 0, sizeof *out);
    b = jr_slot(s, slot);
    if (b == NULL || !uw2_save_journal_entry(s, slot, i, w)) {
        return 0;
    }
    out->date = w[0];
    out->type = w[1];
    for (k = 0; k < 4u; k++) {
        out->p[k] = w[2 + k];
    }
    /* date (`1E132`..`1E166`): year = (date/31)/12 + 1501,
     * month = (date/31)%12 + 1, day = date%31 + 1 */
    out->year = (w[0] / 31u) / 12u + UW2_JR_YEAR_BASE;
    out->month = ((w[0] / 31u) % 12u) + 1u;
    out->day = (w[0] % 31u) + 1u;
    (void)uw2_si_fmt(out->date_text, sizeof out->date_text,
                     jr_ds(image, image_size, UW2_JR_DS_FMT_DATE,
                           "%2d/%2d/%4d "),
                     (const uw2_si_arg[3]){ UW2_SI_INT((int)out->month),
                                            UW2_SI_INT((int)out->day),
                                            UW2_SI_INT((int)out->year) },
                     3u);
    /* type → message and substitutions (writer table `0x1E18B`) */
    switch (out->type) {
    case UW2_JR_T_ARRIVE:
    case UW2_JR_T_RESTOCK: {
        const char *dayw = jr_ds(image, image_size,
                                 (out->p[0] == 1u) ? (uint16_t)UW2_JR_DS_DAY
                                                   : (uint16_t)UW2_JR_DS_DAYS,
                                 "days");

        tpl = jr_message(msg, msg2,
                         (out->type == UW2_JR_T_ARRIVE) ? UW2_JR_E_ARRIVE
                                                        : UW2_JR_E_RESTOCK);
        args[nargs++] = (uw2_si_arg)UW2_SI_INT((int)out->p[0]);
        args[nargs++] = (uw2_si_arg)UW2_SI_STR(dayw);
        args[nargs++] = (uw2_si_arg)UW2_SI_STR(jr_port(b, out->p[1] & 0xFFu));
        break;
    }
    case UW2_JR_T_BATTLE: {
        const unsigned id = out->p[0];
        const unsigned phrase = out->p[1];
        unsigned kind;

        if (id >= 60u) {
            kind = 0u;                          /* `1E23E: cmp ax,0x3C` */
        } else {
            const unsigned r = id % 10u;        /* `1E268`: `div 10` → dx */

            kind = (r == 0u) ? 0u : ((r >= 5u) ? 2u : 1u);
        }
        tpl = jr_message(msg, msg2, UW2_JR_E_BATTLE);
        args[nargs++] = (uw2_si_arg)UW2_SI_STR(
            jr_ptr(image, image_size, UW2_JR_DS_NATION, id / 10u, "?"));
        args[nargs++] = (uw2_si_arg)UW2_SI_STR(
            (menu != NULL) ? uw2_text_at(menu, UW2_JR_MENU_KINDS, kind)
                           : NULL);
        args[nargs++] = (uw2_si_arg)UW2_SI_STR(
            (menu != NULL) ? uw2_text_at(menu, UW2_JR_MENU_PHRASES, phrase)
                           : NULL);
        break;
    }
    case UW2_JR_T_SIGHTED:
        tpl = jr_message(msg, msg2, UW2_JR_E_SIGHTED);
        args[nargs++] = (uw2_si_arg)UW2_SI_STR(jr_port(b, out->p[0] & 0xFFu));
        break;
    case UW2_JR_T_BOUGHT: {
        /* `1E2C8`: price — long: high word `p1`, low word `p2` */
        const long price = (long)(((unsigned long)out->p[1] << 16) |
                                  (unsigned long)(out->p[2] & 0xFFFFu));

        tpl = jr_message(msg, msg2, UW2_JR_E_BOUGHT);
        args[nargs++] = (uw2_si_arg)UW2_SI_INT((int)out->p[3]);
        args[nargs++] = (uw2_si_arg)UW2_SI_STR(
            jr_ds(image, image_size,
                  (out->p[3] == 1u) ? (uint16_t)UW2_JR_DS_LOT
                                    : (uint16_t)UW2_JR_DS_LOTS,
                  "lots"));
        args[nargs++] = (uw2_si_arg)UW2_SI_STR(
            jr_ptr(image, image_size, UW2_JR_DS_GOODS, out->p[0], "?"));
        args[nargs++] = (uw2_si_arg)UW2_SI_LONG(price);
        break;
    }
    case UW2_JR_T_LETTER:
        tpl = jr_message(msg, msg2, UW2_JR_E_LETTER);
        args[nargs++] = (uw2_si_arg)UW2_SI_STR(jr_port(b, out->p[0] & 0xFFu));
        args[nargs++] = (uw2_si_arg)UW2_SI_INT((int)out->p[1]);
        args[nargs++] = (uw2_si_arg)UW2_SI_STR(
            jr_ds(image, image_size,
                  (out->p[1] == 1u) ? (uint16_t)UW2_JR_DS_MONTH
                                    : (uint16_t)UW2_JR_DS_MONTHS,
                  "months"));
        break;
    case UW2_JR_T_PIRATES:
        tpl = jr_message(msg, msg2, UW2_JR_E_PIRATES);
        args[nargs++] = (uw2_si_arg)UW2_SI_INT((int)out->p[1]);
        args[nargs++] = (uw2_si_arg)UW2_SI_STR(
            jr_ds(image, image_size,
                  (out->p[1] == 1u) ? (uint16_t)UW2_JR_DS_PIRATE
                                    : (uint16_t)UW2_JR_DS_PIRATES,
                  "pirates"));
        args[nargs++] = (uw2_si_arg)UW2_SI_INT((int)out->p[0]);
        args[nargs++] = (uw2_si_arg)UW2_SI_STR(
            jr_ds(image, image_size,
                  (out->p[0] == 1u) ? (uint16_t)UW2_JR_DS_MONTH2
                                    : (uint16_t)UW2_JR_DS_MONTHS2,
                  "months"));
        break;
    case UW2_JR_T_DEBT: {
        char nm[16];
        char ln[16];

        tpl = jr_message(msg, msg2, UW2_JR_E_DEBT);
        args[nargs++] = (uw2_si_arg)UW2_SI_STR(
            jr_sailor(b, out->p[0] & 0xFFu, 0, nm, sizeof nm));
        args[nargs++] = (uw2_si_arg)UW2_SI_STR(
            jr_sailor(b, out->p[1] & 0xFFu, 1, ln, sizeof ln));
        args[nargs++] = (uw2_si_arg)UW2_SI_INT((int)out->p[2]);
        args[nargs++] = (uw2_si_arg)UW2_SI_STR(
            jr_ds(image, image_size,
                  (out->p[2] == 1u) ? (uint16_t)UW2_JR_DS_MONTH3
                                    : (uint16_t)UW2_JR_DS_MONTHS3,
                  "months"));
        break;
    }
    case UW2_JR_T_GOODS:
        if (out->p[0] == UW2_JR_BRING_PORT) {   /* `1E3AB: cmp [bx],0x217` */
            tpl = jr_message(msg, msg2, UW2_JR_E_BRING);
            args[nargs++] = (uw2_si_arg)UW2_SI_INT((int)out->p[3]);
            args[nargs++] = (uw2_si_arg)UW2_SI_STR(
                jr_ptr(image, image_size, UW2_JR_DS_GOODS, out->p[1], "?"));
            args[nargs++] = (uw2_si_arg)UW2_SI_INT((int)out->p[2]);
            args[nargs++] = (uw2_si_arg)UW2_SI_STR(
                jr_ds(image, image_size,
                      (out->p[2] == 1u) ? (uint16_t)UW2_JR_DS_MONTH4
                                        : (uint16_t)UW2_JR_DS_MONTHS4,
                      "months"));
        } else {
            tpl = jr_message(msg, msg2, UW2_JR_E_TRANSPORT);
            args[nargs++] = (uw2_si_arg)UW2_SI_INT((int)out->p[3]);
            args[nargs++] = (uw2_si_arg)UW2_SI_STR(
                jr_ptr(image, image_size, UW2_JR_DS_GOODS, out->p[1], "?"));
            args[nargs++] = (uw2_si_arg)UW2_SI_STR(
                jr_port(b, out->p[0] & 0xFFu));
            args[nargs++] = (uw2_si_arg)UW2_SI_INT((int)out->p[2]);
            args[nargs++] = (uw2_si_arg)UW2_SI_STR(
                jr_ds(image, image_size,
                      (out->p[2] == 1u) ? (uint16_t)UW2_JR_DS_MONTH5
                                        : (uint16_t)UW2_JR_DS_MONTHS5,
                      "months"));
        }
        break;
    case UW2_JR_T_QUEST:
        tpl = jr_message(msg, msg2, UW2_JR_E_QUEST + out->p[0]);
        args[nargs++] = (uw2_si_arg)UW2_SI_STR(
            jr_ptr(image, image_size, UW2_JR_DS_QUESTS, out->p[1], "?"));
        break;
    case UW2_JR_T_18: {
        /* type 18: subtype = `param0` (19..30), table `cs:0xE450` — see
         * `uw2_journal.h`. Verified against the code: `0x1E437`..`0x1E520`. */
        const unsigned sub = out->p[0];

        if (sub < UW2_JR_ORDER_SUB0 || sub > UW2_JR_ORDER_END) {
            break;                              /* `1E445` → `0x1E521` (silently) */
        }
        switch (sub) {
        case 19u:
            tpl = jr_message(msg, msg2, UW2_JR_E_ORDER_NO);
            break;
        case 20u:
            tpl = jr_message(msg, msg2, UW2_JR_E_ORDER_YES);
            break;
        case 21u:
        case 22u:
        case 23u:
            break;                              /* `0x1E521` — nothing */
        case 24u:                               /* `0x1E473` */
            tpl = jr_message(msg, msg2, UW2_JR_E_ORDER_BUY);
            args[nargs++] = (uw2_si_arg)UW2_SI_INT((int)out->p[1]);
            args[nargs++] = (uw2_si_arg)UW2_SI_STR(
                jr_ptr(image, image_size, UW2_JR_DS_GOODS, out->p[2], "?"));
            break;
        case 25u: {                             /* `0x1E493`: three prints */
            jr_append(out->text, sizeof out->text,
                      jr_message(msg, msg2, UW2_JR_E_ORDER_LETTER));
            jr_append(out->text, sizeof out->text,
                      jr_message(msg, msg2,
                                 UW2_JR_E_ORDER_LETTERS + out->p[1]));
            jr_append(out->text, sizeof out->text,
                      jr_ds(image, image_size, UW2_JR_DS_DOT, "."));
            return 1;
        }
        case 26u:                               /* `0x1E4B9` */
            tpl = jr_message(msg, msg2, UW2_JR_E_ORDER_TREATY);
            args[nargs++] = (uw2_si_arg)UW2_SI_STR(
                jr_ptr(image, image_size, UW2_JR_DS_ORDERS, out->p[1], "?"));
            break;
        case 27u:                               /* `0x1E4CB` */
            tpl = jr_message(msg, msg2, UW2_JR_E_ORDER_PORTS);
            args[nargs++] = (uw2_si_arg)UW2_SI_INT((int)out->p[1]);
            break;
        case 28u:                               /* `0x1E4D7` */
            tpl = jr_message(msg, msg2, UW2_JR_E_ORDER_FINDNEW);
            break;
        case 29u:                               /* `0x1E4E2` */
            tpl = jr_message(msg, msg2, UW2_JR_E_ORDER_FIND);
            args[nargs++] = (uw2_si_arg)UW2_SI_STR(
                jr_item(b, out->p[1] & 0xFFu));
            break;
        case 30u: {                             /* `0x1E4F4` */
            const unsigned idx = out->p[1] % UW2_JR_ORDERS;

            tpl = jr_message(msg, msg2,
                             (out->p[1] == 6u) ? UW2_JR_E_ORDER_SUBDUE
                                               : UW2_JR_E_ORDER_FLEET);
            args[nargs++] = (uw2_si_arg)UW2_SI_STR(
                jr_ptr(image, image_size, UW2_JR_DS_ORDERS, idx, "?"));
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        /* 3..8, 10, 11 — nothing in the code (`0x1E521`) */
        tpl = NULL;
        break;
    }
    if (tpl != NULL && tpl[0] != '\0') {
        uw2_si_fmt(out->text, sizeof out->text, tpl, args, nargs);
    }
    return 1;
}

unsigned uw2_jr_buttons(unsigned page, unsigned last, int cols[2])
{
    unsigned flags = 0;

    if (cols != NULL) {
        cols[0] = -1;
        cols[1] = -1;
    }
    /* `1E534`..`1E568`: cursor `0x44CE(0x11, 0x148)` — "Previous Page" when
     * `[bp-4] != 0`; then `1E54C: mov ax,0x20; lcall 0x44BE` (only X = 32,
     * Y stays 328) and "Next Page" when `[bp-4] != [bp-6]`. That is, the button
     * columns are ALWAYS 17 and 32, regardless of which one is visible. */
    if (page > 0u) {
        flags |= 1u;
        if (cols != NULL) {
            cols[0] = (int)UW2_JR_BTN_COL1;
        }
    }
    if (page != last) {
        flags |= 2u;
        if (cols != NULL) {
            cols[1] = (int)UW2_JR_BTN_COL2;
        }
    }
    return flags;
}

int uw2_jr_pick_col(unsigned flags)
{
    /* `1E589: cmp byte [bp-1],2; jne → ax = 0x11; else ax = 0x20` —
     * initial selection column = column of the FIRST visible button */
    return (flags == 2u) ? (int)UW2_JR_BTN_COL2 : (int)UW2_JR_BTN_COL1;
}

unsigned uw2_jr_pick_step(unsigned key, unsigned count, unsigned *sel)
{
    unsigned cur;

    if (sel == NULL) {
        return UW2_JR_PICK_NONE;
    }
    cur = *sel;
    if (count == 0u) {
        return UW2_JR_PICK_NONE;
    }
    if (cur >= count) {
        cur = 0u;                       /* `13510`/`13568`: reset to 0 */
    }
    if (key == UW2_JR_KEY_LEFT) {       /* `134B5`: [0xA568]-- with wrap */
        cur = (cur > 0u) ? (cur - 1u) : (count - 1u);
    } else if (key == UW2_JR_KEY_RIGHT) {   /* `134CB`: ++ with wrap */
        cur = ((count - 1u) > cur) ? (cur + 1u) : 0u;
    } else if (key == UW2_JR_KEY_ENTER) {
        *sel = cur;
        return cur;                     /* `13549`: al = [0xA568] */
    } else if (key == UW2_JR_KEY_ESC || key == UW2_JR_KEY_CANCEL) {
        *sel = cur;
        return UW2_JR_PICK_CANCEL;      /* `13551`: 0xFF */
    }
    *sel = cur;
    return UW2_JR_PICK_NONE;
}

int uw2_jr_page_step(unsigned flags, unsigned result, unsigned *page)
{
    if (page == NULL) {
        return 0;
    }
    if (result == UW2_JR_PICK_CANCEL) {     /* `1E5A9: cmp al,0xFF; je exit` */
        return 0;
    }
    if (flags == 2u || result != 0u) {      /* `1E5AF`/`1E5B5` */
        (*page)++;
    } else {
        (*page)--;                          /* `1E5BB: dec word [bp-4]` */
    }
    return 1;
}

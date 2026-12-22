/* uw2_nbresult.c — layout and text of the naval battle outcome screen. */
#include "uw2_nbresult.h"

#include <stdio.h>
#include <string.h>

void uw2_nbresult_layout(unsigned code, uw2_nbresult_info *out)
{
    uw2_nbresult_info l;

    memset(&l, 0, sizeof l);
    l.x = 10;
    l.y = 176;
    l.w = 30;
    l.h = 96;
    l.text_col = 12;
    l.text_w = 26;
    l.text_lines = 5;
    switch (code) {
    case 4u:
    case 6u:
        l.picture = 53u;
        l.message = 833u;
        l.big = 1;
        break;
    case 2u:
        l.picture = 54u;
        l.message = 565u;
        break;
    case 3u:
        l.picture = 54u;
        l.message = 564u;
        break;
    case 9u:
        l.picture = 54u;
        l.message = 566u;
        break;
    case 1u:
        l.picture = 55u;
        l.message = 563u;
        break;
    case 5u:
    case 7u:
        l.picture = 56u;
        l.message = 1017u;
        l.big = 1;
        break;
    default:
        l.picture = 54u;
        l.message = 563u;
        break;
    }
    if (l.big) {
        l.x = 7;
        l.w = 38;
        l.h = 144;
        l.text_col = 9;
        l.text_w = 34;
        l.text_lines = 8;
    }
    if (out != NULL) {
        *out = l;
    }
}

const char *uw2_nbresult_fallback(unsigned code)
{
    switch (code) {
    case 4u:
    case 6u:
        return "The enemy's flagship ran up the white flag. %s %s "
               "completely defeated the %s fleet on %s %d, %d.";
    case 2u:
        return "The battle ended as the enemy's flagship fled.";
    case 3u:
        return "The battle ended as the flagship fled.";
    case 1u:
        return "The setting sun put an end to the day's battle.";
    case 9u:
        return "Our flagship had no choice but to surrender.";
    case 5u:
    case 7u:
        return "%s %d, %d. %s %s's journal stops abruptly on this page. "
               "This marked the end to the stormy saga of %s life.";
    default:
        return "The battle is over.";
    }
}

static const char *nr_bank_text(const uw2_text_bank *msg,
                                const uw2_text_bank *msg2, unsigned number)
{
    if (number >= 1000u) {
        return (msg2 != NULL)
                   ? uw2_text_at(msg2, (size_t)(number - 1000u), 0)
                   : NULL;
    }
    return (msg != NULL) ? uw2_text_at(msg, (size_t)number, 0) : NULL;
}

/* Substitute %s/%d/%u in order of appearance; width and flags are skipped. */
static void nr_format(char *out, size_t cap, const char *tpl,
                      const char *const *strs, unsigned nstr,
                      const long *vals, unsigned nval)
{
    size_t o = 0u;
    unsigned si = 0u;
    unsigned vi = 0u;

    if (out == NULL || cap == 0u) {
        return;
    }
    out[0] = '\0';
    for (const char *p = tpl; p != NULL && *p != '\0' && o + 1u < cap;) {
        const char *q;
        char conv = 0;

        if (*p != '%') {
            out[o++] = *p++;
            continue;
        }
        if (p[1] == '%') {
            out[o++] = '%';
            p += 2;
            continue;
        }
        q = p + 1;
        while (*q == '0' || (*q >= '1' && *q <= '9') || *q == '-' ||
               *q == '+' || *q == ' ') {
            q++;
        }
        if (*q == 'l') {
            q++;
        }
        if (*q == 's' || *q == 'd' || *q == 'u') {
            conv = *q++;
        }
        if (conv == 0) {
            out[o++] = *p++;
            continue;
        }
        if (conv == 's') {
            const char *s = (si < nstr && strs[si] != NULL) ? strs[si] : "";
            si++;
            while (*s != '\0' && o + 1u < cap) {
                out[o++] = *s++;
            }
        } else {
            char nb[32];
            const long v = (vi < nval) ? vals[vi] : 0L;
            const int n = snprintf(nb, sizeof nb, "%ld", v);

            vi++;
            for (int k = 0; k < n && o + 1u < cap; k++) {
                out[o++] = nb[k];
            }
        }
        p = q;
    }
    out[o] = '\0';
}

void uw2_nbresult_text(const uw2_text_bank *msg, const uw2_text_bank *msg2,
                       unsigned code, const uw2_nbresult_args *a,
                       char *out, size_t cap)
{
    uw2_nbresult_info l;
    uw2_nbresult_args args;
    const char *tpl;
    const char *strs[4];
    long vals[2];

    if (out == NULL || cap == 0u) {
        return;
    }
    out[0] = '\0';
    if (a != NULL) {
        args = *a;
    } else {
        memset(&args, 0, sizeof args);
    }
    uw2_nbresult_layout(code, &l);
    tpl = nr_bank_text(msg, msg2, l.message);
    if (tpl == NULL) {
        tpl = uw2_nbresult_fallback(code);
    }
    if (l.message == 833u) {
        strs[0] = args.first;
        strs[1] = args.last;
        strs[2] = args.nation;
        strs[3] = args.month;
        vals[0] = (long)args.day;
        vals[1] = (long)args.year;
        nr_format(out, cap, tpl, strs, 4u, vals, 2u);
    } else if (l.message == 1017u) {
        strs[0] = args.month;
        strs[1] = args.first;
        strs[2] = args.last;
        strs[3] = args.heroine ? "her" : "his";
        vals[0] = (long)args.day;
        vals[1] = (long)args.year;
        nr_format(out, cap, tpl, strs, 4u, vals, 2u);
    } else {
        nr_format(out, cap, tpl, NULL, 0u, NULL, 0u);
    }
}

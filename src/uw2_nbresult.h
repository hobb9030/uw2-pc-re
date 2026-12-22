/* uw2_nbresult.h — naval battle outcome screen: layout and text.
 *
 * Behavior: `naval-battle.md` §How a battle ends (the "Picture/Window" table,
 * messages 833, 563–566, 1017). Pure module without SDL or a slot: it picks
 * the GRAPH.DAT picture, window and message number, and substitutes arguments
 * into the template from MESSAGE.DAT/MESSAGE2.DAT (numbers 1000+ — MESSAGE2 minus 1000).
 * Marker: [D] — from documentation/disassembly, window geometry checked against
 * MAIN.EXE 0x15AA3/0x15A6C (window 0x756C: x,w — columns, y,h — rows).
 */
#ifndef UW2_NBRESULT_H_INCLUDED
#define UW2_NBRESULT_H_INCLUDED

#include <stddef.h>

#include "uw2_text.h"

typedef struct {
    unsigned picture;      /* GRAPH.DAT 53/54/55/56                          */
    unsigned message;      /* 833, 563, 564, 565, 566 or 1017                */
    int      big;          /* 1 — window 0x15AA3 (7,176,38,144); 0 — 0x15A6C */
    int      x;            /* window: column x                               */
    int      y;            /* window: scanline row y                         */
    int      w;            /* window: width in columns                       */
    int      h;            /* window: height in pixels                       */
    int      text_col;     /* text left edge, column (8 px)                  */
    int      text_w;       /* text field width in characters                 */
    int      text_lines;   /* maximum text lines                             */
} uw2_nbresult_info;

typedef struct {
    const char *first;     /* hero's first name                              */
    const char *last;      /* hero's last name                               */
    const char *nation;    /* adjective of the enemy's nation ("Portuguese") */
    const char *month;     /* month ("Jan")                                  */
    unsigned    day;       /* day 1..31                                      */
    unsigned    year;      /* year (1501+)                                   */
    int         heroine;   /* 1 — heroine (protagonist 1): "her", else his   */
} uw2_nbresult_args;

/* Screen layout by outcome code UW2_NB_OUT_* (unknown → 563). */
void uw2_nbresult_layout(unsigned code, uw2_nbresult_info *out);

/* Fallback English text when the message bank is unavailable. */
const char *uw2_nbresult_fallback(unsigned code);

/* Complete outcome screen text in out (empty string on error). */
void uw2_nbresult_text(const uw2_text_bank *msg, const uw2_text_bank *msg2,
                       unsigned code, const uw2_nbresult_args *a,
                       char *out, size_t cap);

#endif /* UW2_NBRESULT_H_INCLUDED */

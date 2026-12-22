/* uw2_nbplan.c — geometry and labels of the Plan window (without SDL). */
#include "uw2_nbplan.h"

#include <string.h>

const char *uw2_nbplan_label(unsigned orders, unsigned index)
{
    switch (index) {
    case 0u:
        return ((orders & UW2_NBPLAN_BIT_FLEE) != 0u) ? " Flee  " : " Fight ";
    case 1u:
        return ((orders & UW2_NBPLAN_BIT_PACK) != 0u) ? " Pack  " : " Fanout";
    case 2u:
        return ((orders & UW2_NBPLAN_BIT_CHASE) != 0u) ? " Chase " : " Defend";
    default:
        return "";
    }
}

void uw2_nbplan_text(unsigned orders, char *out, size_t cap)
{
    size_t pos = 0u;
    unsigned i;

    if (out == NULL || cap == 0u) {
        return;
    }
    out[0] = '\0';
    for (i = 0u; i < UW2_NBPLAN_BOXES; i++) {
        const char *s = uw2_nbplan_label(orders, i);
        const size_t n = strlen(s);

        if (pos + n + 1u > cap) {
            break;
        }
        memcpy(out + pos, s, n);
        pos += n;
    }
    out[pos] = '\0';
}

int uw2_nbplan_box(unsigned index, int *x, int *y, int *w, int *h)
{
    if (index >= UW2_NBPLAN_BOXES) {
        return 0;
    }
    if (x != NULL) {
        *x = UW2_NBPLAN_BOX_X + (int)index * UW2_NBPLAN_BOX_STEP;
    }
    if (y != NULL) {
        *y = UW2_NBPLAN_BOX_Y;
    }
    if (w != NULL) {
        *w = UW2_NBPLAN_BOX_W;
    }
    if (h != NULL) {
        *h = UW2_NBPLAN_BOX_H;
    }
    return 1;
}

int uw2_nbplan_hit(int x, int y)
{
    unsigned i;

    for (i = 0u; i < UW2_NBPLAN_BOXES; i++) {
        const int bx = UW2_NBPLAN_BOX_X + (int)i * UW2_NBPLAN_BOX_STEP;

        if (x >= bx && x < bx + UW2_NBPLAN_BOX_W &&
            y >= UW2_NBPLAN_BOX_Y && y < UW2_NBPLAN_BOX_Y + UW2_NBPLAN_BOX_H) {
            return (int)i;
        }
    }
    return -1;
}

unsigned uw2_nbplan_move(unsigned cursor, int dx)
{
    int next = (int)cursor + dx;

    if (next < 0) {
        next = 0;
    }
    if (next >= (int)UW2_NBPLAN_BOXES) {
        next = (int)UW2_NBPLAN_BOXES - 1;
    }
    return (unsigned)next;
}

unsigned uw2_nbplan_bit(unsigned index)
{
    switch (index) {
    case 0u:
        return UW2_NBPLAN_BIT_FLEE;
    case 1u:
        return UW2_NBPLAN_BIT_PACK;
    case 2u:
        return UW2_NBPLAN_BIT_CHASE;
    default:
        return 0u;
    }
}

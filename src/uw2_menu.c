/* uw2_menu.c - port startup menu logic. See uw2_menu.h. */

#include "uw2_menu.h"

#include <string.h>

/* Items are the lines of record 56 of the MENU.DAT bank, IN RECORD ORDER (this is game data,
 * not a guess): "Load Game  New Game  Quit Game  Save Game".
 * Check: & work\port\textdump.exe uw2_orig\MENU.DAT --width 2 --kind menu --export 56 */
static const char *const RECORD56_LABELS[UW2_MENU_ITEMS_RECORD] = {
    "Load Game", "New Game", "Quit Game", "Save Game",
};
static const uw2_menu_action RECORD56_ACTIONS[UW2_MENU_ITEMS_RECORD] = {
    UW2_MENU_ACT_LOAD_GAME, UW2_MENU_ACT_NEW_GAME, UW2_MENU_ACT_QUIT,
    UW2_MENU_ACT_SAVE_GAME,
};

static void menu_fill(uw2_menu *m, int items)
{
    if (m == NULL) {
        return;
    }
    memset(m, 0, sizeof(*m));
    if (items < 0) {
        items = 0;
    }
    if (items > UW2_MENU_ITEMS_RECORD) {
        items = UW2_MENU_ITEMS_RECORD;
    }
    m->count = items;
    for (int i = 0; i < items; ++i) {
        m->items[i].label = RECORD56_LABELS[i];
        m->items[i].action = RECORD56_ACTIONS[i];
    }
    m->cursor = 0;
}

void uw2_menu_init(uw2_menu *m)
{
    /* the game shows 3 items (`bl=3` before call 0x13F86) */
    menu_fill(m, UW2_MENU_ITEMS_GAME);
}

void uw2_menu_init_all(uw2_menu *m)
{
    /* all four lines of record 56, including Save Game */
    menu_fill(m, UW2_MENU_ITEMS_RECORD);
}

uw2_menu_action uw2_menu_key_press(uw2_menu *m, uw2_menu_key key)
{
    if (m == NULL || m->count <= 0) {
        return UW2_MENU_ACT_NONE;
    }

    switch (key) {
    case UW2_MENU_KEY_UP:
        m->cursor = (m->cursor + m->count - 1) % m->count;
        break;
    case UW2_MENU_KEY_DOWN:
        m->cursor = (m->cursor + 1) % m->count;
        break;
    case UW2_MENU_KEY_ENTER:
        return m->items[m->cursor].action;
    case UW2_MENU_KEY_ESCAPE:
        return UW2_MENU_ACT_QUIT;
    default:
        break;
    }
    return UW2_MENU_ACT_NONE;
}

int uw2_menu_rows(const uw2_menu *m, const char **labels, int max)
{
    int n;

    if (m == NULL || labels == NULL || max <= 0) {
        return 0;
    }
    n = m->count;
    if (n > max) {
        n = max;
    }
    for (int i = 0; i < n; ++i) {
        labels[i] = m->items[i].label;
    }
    return n;
}

int uw2_menu_cursor(const uw2_menu *m)
{
    return (m == NULL) ? 0 : m->cursor;
}

const char *uw2_menu_status(const uw2_menu *m)
{
    if (m == NULL || m->count <= 0) {
        return "";
    }
    switch (m->items[m->cursor].action) {
    case UW2_MENU_ACT_NEW_GAME:
    case UW2_MENU_ACT_LOAD_GAME:
    case UW2_MENU_ACT_SAVE_GAME:
        return "not implemented yet in this port (game logic is not ported)";
    case UW2_MENU_ACT_QUIT:
        return "Enter - quit the port";
    default:
        return "";
    }
}

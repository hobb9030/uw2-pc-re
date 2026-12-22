/* uw2_storyui.c - headless story UI primitives and input dispatch. */
#include "uw2_storyui.h"

static uw2_yesno_key story_yesno_key(uint8_t key)
{
    switch (key) {
    case UW2_KEY_LEFT:
    case 0x34u:                    /* '4' */
        return UW2_YESNO_KEY_LEFT;
    case UW2_KEY_RIGHT:
    case 0x36u:                    /* '6' */
        return UW2_YESNO_KEY_RIGHT;
    case UW2_DLG_KEY_ENTER:
        return UW2_YESNO_KEY_ENTER;
    case UW2_DLG_KEY_ESC:
        return UW2_YESNO_KEY_ESCAPE;
    case UW2_DLG_KEY_ZERO:
        return UW2_YESNO_KEY_NO_KEY;
    default:
        return UW2_YESNO_KEY_NONE;
    }
}

void uw2_sui_init(uw2_storyui *ui)
{
    if (ui == NULL) {
        return;
    }
    uw2_dlg_state_init(&ui->dlg);
    uw2_yesno_init(&ui->yn, 0, 0);
    ui->mode = UW2_SUI_IDLE;
    ui->menu_count = 0u;
    ui->menu_cursor = 0u;
    ui->menu_selected = -1;
}

uw2_dlg_action uw2_sui_panel_open(uw2_storyui *ui, uint8_t n)
{
    return (ui == NULL) ? UW2_DLG_REJECTED : uw2_dlg_panel_open(&ui->dlg, n);
}

uw2_dlg_action uw2_sui_panel_close(uw2_storyui *ui)
{
    return (ui == NULL) ? UW2_DLG_REJECTED : uw2_dlg_panel_close(&ui->dlg);
}

uint16_t uw2_sui_panel_close_all(uw2_storyui *ui)
{
    return (ui == NULL) ? 0u : uw2_dlg_panel_close_all(&ui->dlg);
}

uw2_dlg_action uw2_sui_panel_select(uw2_storyui *ui, uint8_t n)
{
    return (ui == NULL) ? UW2_DLG_REJECTED
                        : uw2_dlg_panel_select(&ui->dlg, n);
}

unsigned uw2_sui_show_text(uw2_storyui *ui, const char *text)
{
    unsigned pages;

    if (ui == NULL || text == NULL) {
        return 0u;
    }
    (void)uw2_dlg_text_load(&ui->dlg.text, text);
    (void)uw2_dlg_text_split(&ui->dlg.text);
    if (uw2_dlg_text_begin(&ui->dlg) == 0u) {
        ui->mode = UW2_SUI_IDLE;
        return 0u;
    }
    uw2_dlg_pager_begin(&ui->dlg);
    ui->dlg.wait.page_break = 0u;
    pages = uw2_dialog_page_count(&ui->dlg);
    ui->mode = (pages > 0u) ? UW2_SUI_PAGER : UW2_SUI_IDLE;
    return pages;
}

int uw2_sui_show_line(uw2_storyui *ui, const char *text)
{
    if (ui == NULL || text == NULL) {
        return 0;
    }
    if (uw2_dlg_text_load(&ui->dlg.text, text) == 0u) {
        return 0;
    }
    (void)uw2_dlg_text_split(&ui->dlg.text);
    ui->mode = UW2_SUI_IDLE;
    return 1;
}

unsigned uw2_sui_page_lines(const uw2_storyui *ui, uint16_t *out,
                            uint16_t cap)
{
    if (ui == NULL) {
        return 0u;
    }
    return uw2_dialog_page_lines(&ui->dlg, out, cap);
}

int uw2_sui_text_next_page(uw2_storyui *ui)
{
    if (ui == NULL || ui->mode != UW2_SUI_PAGER) {
        return 0;
    }
    if (uw2_dialog_advance(&ui->dlg) != 0u) {
        ui->mode = UW2_SUI_WAIT;
        return 1;
    }
    ui->mode = UW2_SUI_IDLE;
    return 0;
}

void uw2_sui_wait_begin(uw2_storyui *ui)
{
    if (ui == NULL) {
        return;
    }
    uw2_dlg_wait_begin(&ui->dlg);
    ui->mode = UW2_SUI_WAIT;
}

void uw2_sui_yesno_begin(uw2_storyui *ui, int left, int right, int y)
{
    if (ui == NULL) {
        return;
    }
    uw2_yesno_place_default(&ui->yn, left, right, y);
    ui->mode = UW2_SUI_YESNO;
}

unsigned uw2_sui_menu_begin(uw2_storyui *ui, const char *text)
{
    unsigned count;

    if (ui == NULL || text == NULL) {
        return 0u;
    }
    if (uw2_dlg_text_load(&ui->dlg.text, text) == 0u) {
        return 0u;
    }
    (void)uw2_dlg_text_split(&ui->dlg.text);
    count = uw2_dlg_menu_lines(&ui->dlg.text);
    ui->menu_count = count;
    ui->menu_cursor = 0u;
    ui->menu_selected = -1;
    ui->mode = (count > 0u) ? UW2_SUI_MENU : UW2_SUI_IDLE;
    return count;
}

static uw2_sui_event wait_key_result(uw2_storyui *ui, uint8_t key)
{
    const int was_page = (ui->dlg.wait.page_break != 0u);
    const uw2_dlg_wait_result r = uw2_dlg_wait_key(&ui->dlg, key);

    switch (r) {
    case UW2_DLG_WAIT_DISMISS:
        ui->mode = was_page ? UW2_SUI_PAGER : UW2_SUI_IDLE;
        return UW2_SUI_EV_WAIT_DISMISS;
    case UW2_DLG_WAIT_ABORT:
        ui->mode = UW2_SUI_IDLE;
        return UW2_SUI_EV_WAIT_ABORT;
    case UW2_DLG_WAIT_IGNORED:
        return UW2_SUI_EV_IGNORED;
    default:
        return UW2_SUI_EV_NONE;
    }
}

static uw2_sui_event wait_mouse_result(uw2_storyui *ui, int button_down)
{
    const int was_page = (ui->dlg.wait.page_break != 0u);
    const uw2_dlg_wait_result r = uw2_dlg_wait_mouse(&ui->dlg, button_down);

    if (r == UW2_DLG_WAIT_DISMISS) {
        ui->mode = was_page ? UW2_SUI_PAGER : UW2_SUI_IDLE;
        return UW2_SUI_EV_WAIT_DISMISS;
    }
    if (r == UW2_DLG_WAIT_IGNORED) {
        return UW2_SUI_EV_IGNORED;
    }
    if (r == UW2_DLG_WAIT_ABORT) {
        ui->mode = UW2_SUI_IDLE;
        return UW2_SUI_EV_WAIT_ABORT;
    }
    return UW2_SUI_EV_NONE;
}

uw2_sui_event uw2_sui_key(uw2_storyui *ui, uint8_t key, unsigned *value)
{
    if (value != NULL) {
        *value = 0u;
    }
    if (ui == NULL) {
        return UW2_SUI_EV_NONE;
    }
    switch (ui->mode) {
    case UW2_SUI_WAIT:
        return wait_key_result(ui, key);
    case UW2_SUI_YESNO: {
        const uw2_yesno_key yk = story_yesno_key(key);
        const int answer = uw2_yesno_keypress(&ui->yn, yk);

        if (yk == UW2_YESNO_KEY_NONE) {
            return UW2_SUI_EV_NONE;
        }
        if (answer < 0) {
            return UW2_SUI_EV_IGNORED;
        }
        ui->mode = UW2_SUI_IDLE;
        if (value != NULL) {
            *value = (unsigned)answer;
        }
        return (answer != 0) ? UW2_SUI_EV_YES : UW2_SUI_EV_NO;
    }
    case UW2_SUI_MENU:
        if (ui->menu_count == 0u) {
            return UW2_SUI_EV_NONE;
        }
        if (key == UW2_KEY_UP || key == 0x38u) {          /* Up / numpad 8 */
            ui->menu_cursor = (ui->menu_cursor + ui->menu_count - 1u) %
                              ui->menu_count;
            if (value != NULL) {
                *value = ui->menu_cursor;
            }
            return UW2_SUI_EV_MENU_MOVE;
        }
        if (key == UW2_KEY_DOWN || key == 0x32u) {        /* Down / numpad 2 */
            ui->menu_cursor = (ui->menu_cursor + 1u) % ui->menu_count;
            if (value != NULL) {
                *value = ui->menu_cursor;
            }
            return UW2_SUI_EV_MENU_MOVE;
        }
        if (key == UW2_DLG_KEY_ENTER || key == 0x35u) {   /* Enter / numpad 5 */
            ui->menu_selected = (int)ui->menu_cursor;
            if (value != NULL) {
                *value = ui->menu_cursor;
            }
            ui->mode = UW2_SUI_IDLE;
            return UW2_SUI_EV_MENU_SELECT;
        }
        return UW2_SUI_EV_IGNORED;
    default:
        return UW2_SUI_EV_NONE;
    }
}

uw2_sui_event uw2_sui_mouse_press(uw2_storyui *ui, int x, int y)
{
    if (ui == NULL) {
        return UW2_SUI_EV_NONE;
    }
    if (ui->mode == UW2_SUI_WAIT) {
        return wait_mouse_result(ui, 1);
    }
    if (ui->mode == UW2_SUI_YESNO) {
        uw2_yesno_press(&ui->yn, x, y);
        return UW2_SUI_EV_NONE;
    }
    return UW2_SUI_EV_NONE;
}

void uw2_sui_mouse_move(uw2_storyui *ui, int x, int y)
{
    if (ui == NULL) {
        return;
    }
    if (ui->mode == UW2_SUI_YESNO) {
        (void)uw2_yesno_move(&ui->yn, x, y);
    }
}

uw2_sui_event uw2_sui_mouse_release(uw2_storyui *ui, int x, int y,
                                    unsigned *value)
{
    if (value != NULL) {
        *value = 0u;
    }
    if (ui == NULL) {
        return UW2_SUI_EV_NONE;
    }
    if (ui->mode == UW2_SUI_YESNO) {
        const int answer = uw2_yesno_release(&ui->yn, x, y);

        if (answer < 0) {
            return UW2_SUI_EV_NONE;
        }
        ui->mode = UW2_SUI_IDLE;
        if (value != NULL) {
            *value = (unsigned)answer;
        }
        return (answer != 0) ? UW2_SUI_EV_YES : UW2_SUI_EV_NO;
    }
    return UW2_SUI_EV_NONE;
}

uw2_sui_mode uw2_sui_mode_of(const uw2_storyui *ui)
{
    return (ui == NULL) ? UW2_SUI_IDLE : ui->mode;
}

const uw2_dlg_state *uw2_sui_dialog(const uw2_storyui *ui)
{
    return (ui == NULL) ? NULL : &ui->dlg;
}

const uw2_yesno *uw2_sui_yesno(const uw2_storyui *ui)
{
    return (ui == NULL) ? NULL : &ui->yn;
}

unsigned uw2_sui_menu_count(const uw2_storyui *ui)
{
    return (ui == NULL) ? 0u : ui->menu_count;
}

unsigned uw2_sui_menu_cursor(const uw2_storyui *ui)
{
    return (ui == NULL) ? 0u : ui->menu_cursor;
}

int uw2_sui_menu_selected(const uw2_storyui *ui)
{
    return (ui == NULL) ? -1 : ui->menu_selected;
}

const char *uw2_sui_menu_line(const uw2_storyui *ui, unsigned index)
{
    if (ui == NULL || index >= ui->menu_count) {
        return NULL;
    }
    return uw2_dlg_text_line(&ui->dlg.text, (uint16_t)index);
}

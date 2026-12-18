/* uw2_dialog.c - UW2 dialog layer: panels, text pages, key wait.
 *
 * Each function is tagged with an original address (image offset; Ghidra =
 * image + 0x10000; file = image + 0x5600). Arithmetic is 16-bit, as in the
 * disassembly: uint16_t adds/subtracts with the same overflow.
 *
 * Behavior check - port/uw2_dlgtest.c (build gcc -std=c11 ... -static),
 * numbers and quotes - notes/findings/dialog-layer.md.
 */
#include "uw2_dialog.h"

#include <string.h>

/* --------------------------------------------------------------- utilities */

static uint16_t u16_rect_right(const uw2_dlg_rect *box)
{
    /* loc_32178 (0x1321): ax = [bx+0x14] + [bx+0x10]; dec ax; dec ax */
    uint16_t r = (uint16_t)(box->w + box->x);
    r = (uint16_t)(r - 1u);
    r = (uint16_t)(r - 1u);
    return r;
}

/* Panel records from the image (file 0x47788 = DS:0xBC18, 4 x 24 B).
 * Printed and checked by tools/dialogscan.py; here are the same numbers,
 * so that the port starts in the original state. */
static const uw2_dlg_panel g_panel_init[UW2_DLG_PANEL_COUNT] = {
    /* 0: src (30,8,30,128)  value (13,16,17,112)  box (32,16,26,112) */
    { { 30u,   8u,  30u, 128u }, { 13u,  16u,  17u, 112u }, { 32u,  16u,  26u, 112u } },
    /* 1: src (13,16,39,144) value (15,32,8,80)    box (24,32,26,112) */
    { { 13u,  16u,  39u, 144u }, { 15u,  32u,   8u,  80u }, { 24u,  32u,  26u, 112u } },
    /* 2: src (20,176,39,144) value (22,192,8,80)  box (31,192,26,112) */
    { { 20u, 176u,  39u, 144u }, { 22u, 192u,   8u,  80u }, { 31u, 192u,  26u, 112u } },
    /* 3: src (13,16,26,160)  value (0,0,0,0)      box (14,24,24,144) - "event frame" */
    { { 13u,  16u,  26u, 160u }, {  0u,   0u,   0u,   0u }, { 14u,  24u,  24u, 144u } }
};

/* --------------------------------------------------------------- state */

void uw2_dlg_state_init(uw2_dlg_state *st)
{
    uint16_t i;

    if (st == 0) {
        return;
    }
    memset(st, 0, sizeof(*st));
    for (i = 0u; i < UW2_DLG_PANEL_COUNT; i++) {
        st->panel[i] = g_panel_init[i];
    }
    st->cur = UW2_DLG_NO_PANEL;              /* DS:0xBC78 = 0 */
    st->count = 0u;                          /* DS:0xBC7B = 0 */
    st->stack[0] = UW2_DLG_SLOT_EMPTY;       /* DS:0xBC7C = 0xFF */
    st->stack[1] = UW2_DLG_SLOT_EMPTY;       /* DS:0xBC7D = 0xFF */
    st->opcode = 0u;                         /* DS:0xBC7E */

    /* DS:0x880A = 0, DS:0x880C = 0x190, DS:0x87F6 = 0x12, DS:0x880E = 0 */
    st->area.top = 0u;
    st->area.bottom = 400u;
    st->area.step = UW2_DLG_LINE_STEP;
    st->area.glyph = UW2_DLG_GLYPH_HEIGHT;
    st->area.enabled = 0u;

    st->left = 0u;                           /* DS:0x87F8 = 0 */
    st->right = 0x004Fu;                     /* DS:0x87FA = 0x4F */
    st->color = 7u;                          /* DS:0x87FF = 7 */
    st->at_line_start = 1u;

    st->text.count = 0u;
    st->text.truncated = 0u;

    st->pager.line = 0u;
    st->pager.page = 0u;
    st->pager.page_first = 0u;
    st->pager.y = 0u;
    st->pager.finished = 0u;

    st->wait.active = 0u;
    st->wait.frames = 0u;
    st->wait.ignored = 0u;
    st->wait.result = (uint16_t)UW2_DLG_WAIT_NONE;
}

uint16_t uw2_dlg_panel_addr(uint8_t n)
{
    /* loc_321F4 (0x321F4): mov al,18h; mul n; add ax,0BC18h */
    return (uint16_t)(UW2_DLG_PANEL_DS_BASE + (uint16_t)((uint16_t)n * UW2_DLG_PANEL_REC_SIZE));
}

uint16_t uw2_dlg_cur_index(const uw2_dlg_state *st)
{
    uint16_t n;

    if (st == 0 || st->cur == UW2_DLG_NO_PANEL) {
        return 0xFFFFu;
    }
    if (st->cur < UW2_DLG_PANEL_DS_BASE) {
        return 0xFFFFu;
    }
    n = (uint16_t)(st->cur - UW2_DLG_PANEL_DS_BASE);
    if ((n % UW2_DLG_PANEL_REC_SIZE) != 0u) {
        return 0xFFFFu;
    }
    n = (uint16_t)(n / UW2_DLG_PANEL_REC_SIZE);
    return (n < UW2_DLG_PANEL_COUNT) ? n : 0xFFFFu;
}

static const uw2_dlg_panel *cur_panel(const uw2_dlg_state *st)
{
    uint16_t n = uw2_dlg_cur_index(st);

    if (n == 0xFFFFu) {
        return 0;
    }
    return &st->panel[n];
}

/* --------------------------------------------------------------- geometry */

uw2_dlg_area uw2_dlg_area_from_box(const uw2_dlg_rect *box)
{
    uw2_dlg_area a;

    a.top = 0u;
    a.bottom = 0u;
    a.step = UW2_DLG_LINE_STEP;
    a.glyph = UW2_DLG_GLYPH_HEIGHT;
    a.enabled = 1u;
    if (box == 0) {
        return a;
    }
    /* loc_32320 (0x32326): ax = [bx+12h]; ds:[880Ah] = ax;
     *                      ax = [bx+16h] + [bx+12h]; ds:[880Ch] = ax */
    a.top = box->y;
    a.bottom = (uint16_t)(box->y + box->h);
    return a;
}

uint16_t uw2_dlg_lines_left(const uw2_dlg_area *a, uint16_t y)
{
    uint16_t n = 0u;

    if (a == 0) {
        return 0u;
    }
    for (;;) {
        uint32_t next;
        uint32_t limit;

        n++;
        /* loc_0464D (0x0464D): add ax,10h; cmp ax,880Ch; jle -> print more */
        next = (uint32_t)((uint32_t)y + a->step);
        if (a->enabled != 0u) {
            limit = (uint32_t)((uint32_t)next + a->glyph);
            if (limit > (uint32_t)a->bottom) {
                break;
            }
        } else {
            /* loc_046AD (0x046AD): add ax,87F6h; cmp ax,190h; jg -> do not move y */
            if (next > 400u) {
                break;
            }
        }
        y = (uint16_t)next;
        if (n > 400u) { /* guard against degenerate geometry (bottom = 0xFFFF) */
            break;
        }
    }
    return n;
}

uint16_t uw2_dlg_lines_per_page(const uw2_dlg_area *a)
{
    /* Same as uw2_dlg_lines_left(a, a->top), but without a loop: the first line
     * is always printed, after that (y + step + glyph) <= bottom is checked. */
    return uw2_dlg_lines_left(a, (a != 0) ? a->top : 0u);
}

/* --------------------------------------------------------------- panels */

void uw2_dlg_panel_clear_text(uw2_dlg_state *st)
{
    if (st == 0) {
        return;
    }
    /* In the original - filling the panel field with color 7 (loc_3215B -> SEG0 0x00906:
     * push 7; push [bx+16h]; push [bx+14h]; push [bx+12h]; push [bx+10h]).
     * There is no screen in this layer, so "erased" = there is no text in the field. */
    st->text.count = 0u;
    st->text.ofs[0] = 0u;
    st->at_line_start = 1u;
}

/* loc_32178 (0x32178): text bounds from the panel record + cursor reset. */
static void apply_panel_box(uw2_dlg_state *st, const uw2_dlg_rect *box)
{
    st->left = box->x;
    st->right = u16_rect_right(box);
    st->pager.y = box->y;      /* 0x44CE (0x44CE) sets DS:87F4 = box.y */
    st->at_line_start = 1u;    /* 0x44CE sets DS:87F2 = 87F8 */
}

uw2_dlg_action uw2_dlg_panel_open(uw2_dlg_state *st, uint8_t n)
{
    const uw2_dlg_panel *cur;

    if (st == 0 || n >= UW2_DLG_PANEL_COUNT) {
        return UW2_DLG_NONE;   /* loc_321F4: cmp al,4 / jae -> ret, nothing touched */
    }
    /* "First erase the text of the current panel if it is not 0 and not the event frame":
     *   cmp word ptr [0BC78h],0    / je
     *   cmp word ptr [0BC78h],0BC60h / je     (0xBC18 + 24*3)
     *   call loc_3215B */
    if (st->cur != UW2_DLG_NO_PANEL && st->cur != uw2_dlg_panel_addr(3u)) {
        uw2_dlg_panel_clear_text(st);
    }
    st->cur = uw2_dlg_panel_addr(n);
    cur = &st->panel[n];

    /* Panel already open (comparison with DS:0xBC7C/DS:0xBC7D) -> only
     * "erase text and reset bounds" (loc_32248 -> loc_32178). */
    if (n == st->stack[0] || n == st->stack[1]) {
        apply_panel_box(st, &cur->box);
        return UW2_DLG_SWITCHED;
    }
    /* More than two open ones never happens: cmp byte ptr [0BC7Bh],2 / jae -> ret
     * (but cur has already been switched - that is how it is in the original). */
    if (st->count >= UW2_DLG_PANEL_STACK) {
        return UW2_DLG_REJECTED;
    }
    st->stack[st->count] = n;
    st->count = (uint8_t)(st->count + 1u);
    /* loc_321A1 (0x321A1): draw the panel background (this is what "clear" means), and,
     * if position is not 3, call loc_32178. */
    if (n != 3u) {
        apply_panel_box(st, &cur->box);
    }
    return UW2_DLG_OPENED;
}

uw2_dlg_action uw2_dlg_panel_close(uw2_dlg_state *st)
{
    if (st == 0 || st->count == 0u) {
        return UW2_DLG_NONE;
    }
    /* The text of the removed panel is erased in different ways:
     *   top position == 0 -> loc_3215B (fill the field, i.e. erase text);
     *   otherwise         -> lcall 0:0x7690 (redraw the panel "layer").
     * The port has no screen, so for a non-zero position there is nothing to do. */
    if (st->stack[st->count - 1u] == 0u) {
        st->cur = uw2_dlg_panel_addr(st->stack[st->count - 1u]);
        uw2_dlg_panel_clear_text(st);
    }
    st->count = (uint8_t)(st->count - 1u);
    st->stack[st->count] = UW2_DLG_SLOT_EMPTY;
    /* New current - top of stack, otherwise "no panel". */
    st->cur = (st->count != 0u) ? uw2_dlg_panel_addr(st->stack[st->count - 1u])
                                : UW2_DLG_NO_PANEL;
    return UW2_DLG_CLOSED;
}

uint16_t uw2_dlg_panel_close_all(uw2_dlg_state *st)
{
    uint16_t n = 0u;

    if (st == 0) {
        return 0u;
    }
    /* loc_322E7 (0x322E7): while (DS:0xBC7B != 0) { remove the top }; cur = 0 */
    while (st->count != 0u) {
        (void)uw2_dlg_panel_close(st);
        n++;
        if (n > 8u) {
            break;
        }
    }
    st->cur = UW2_DLG_NO_PANEL;
    return n;
}

uw2_dlg_action uw2_dlg_panel_select(uw2_dlg_state *st, uint8_t n)
{
    const uw2_dlg_panel *cur;

    if (st == 0 || n >= UW2_DLG_PANEL_COUNT) {
        return UW2_DLG_NONE;
    }
    /* loc_322F5 (0x322F5): only triggers if n is already in the stack. */
    if (n != st->stack[0] && n != st->stack[1]) {
        return UW2_DLG_NONE;
    }
    st->cur = uw2_dlg_panel_addr(n);
    cur = &st->panel[n];
    uw2_dlg_panel_clear_text(st);
    apply_panel_box(st, &cur->box);
    return UW2_DLG_SWITCHED;
}

/* --------------------------------------------------------------- text */

uint16_t uw2_dlg_text_load(uw2_dlg_text *tx, const char *src)
{
    uint16_t i = 0u;

    if (tx == 0) {
        return 0u;
    }
    tx->count = 0u;
    tx->truncated = 0u;
    tx->ofs[0] = 0u;
    if (src == 0) {
        tx->buf[0] = '\0';
        return 0u;
    }
    while (src[i] != '\0' && i < (uint16_t)(UW2_DLG_TEXT_CAPACITY - 1u)) {
        tx->buf[i] = src[i];
        i++;
    }
    tx->buf[i] = '\0';
    return i;
}

uint16_t uw2_dlg_text_split(uw2_dlg_text *tx)
{
    uint16_t i;
    uint16_t k;

    if (tx == 0) {
        return 0u;
    }
    /* f_32EC9 (0x32EC9): DS:[0BC80h] = 0x620; count = 1;
     * for each '\n': DS:[0BC80h + 2*count] = address of the next line;
     *                count++; the '\n' itself is replaced with 0; exit at the 0 byte. */
    tx->count = 1u;
    tx->truncated = 0u;
    tx->ofs[0] = 0u;
    for (i = 0u; tx->buf[i] != '\0'; i++) {
        if (tx->buf[i] != '\n') {
            continue;
        }
        tx->buf[i] = '\0';
        if (tx->count < UW2_DLG_MAX_TEXT_LINES) {
            k = tx->count;
            tx->ofs[k] = (uint16_t)(i + 1u);
            tx->count = (uint16_t)(tx->count + 1u);
        } else {
            tx->truncated = 1u;
        }
    }
    return tx->count;
}

uint16_t uw2_dlg_menu_lines(const uw2_dlg_text *tx)
{
    if (tx == 0) {
        return 0u;
    }
    return (tx->count < UW2_DLG_MENU_LINES) ? tx->count : UW2_DLG_MENU_LINES;
}

const char *uw2_dlg_text_line(const uw2_dlg_text *tx, uint16_t k)
{
    if (tx == 0 || k >= tx->count || k >= UW2_DLG_MAX_TEXT_LINES) {
        return "";
    }
    return &tx->buf[tx->ofs[k]];
}

uint16_t uw2_dlg_line_pointer(const uw2_dlg_text *tx, uint16_t k)
{
    /* The original stores absolute DS pointers: 0x620 + ofs[k]. */
    if (tx == 0 || k >= tx->count || k >= UW2_DLG_MENU_LINES) {
        return 0u;
    }
    return (uint16_t)(0x0620u + tx->ofs[k]);
}

uint16_t uw2_dlg_text_begin(uw2_dlg_state *st)
{
    const uw2_dlg_panel *p;

    if (st == 0) {
        return 0u;
    }
    p = cur_panel(st);
    if (p == 0) {
        /* In the original (loc_32326) it would read DS:0x10.. - garbage. */
        return 0u;
    }
    /* C8 (loc_32320): DS:880Eh = 1 (enable pagination), field from the panel record. */
    st->area = uw2_dlg_area_from_box(&p->box);
    st->area.step = (st->area.step != 0u) ? st->area.step : UW2_DLG_LINE_STEP;
    st->wait.page_break = 0u;
    return 1u;
}

void uw2_dlg_text_end(uw2_dlg_state *st)
{
    if (st == 0) {
        return;
    }
    /* Bytes of the C8 epilogue (0x32342..0x3234F):
     *   2B C0                 sub ax,ax
     *   A3 0E 88              mov [880Eh],ax     -> pagination off
     *   A3 0A 88              mov [880Ah],ax     -> top = 0
     *   C7 06 0A 88 90 01     mov word [880Ah],190h
     * The last assignment in the original writes DS:0x880C semantically (that is
     * where 0x190 is in the image), but the bytes address DS:0x880A. We reproduce the
     * bytes: top = 400. With 880E = 0 the top is not read, so this is
     * harmless dead code. */
    st->area.enabled = 0u;
    st->area.top = 0u;
    st->area.top = 400u;
}

/* --------------------------------------------------------------- paging */

void uw2_dlg_pager_begin(uw2_dlg_state *st)
{
    if (st == 0) {
        return;
    }
    st->pager.line = 0u;
    st->pager.page = 1u;
    st->pager.page_first = 0u;
    st->pager.y = st->area.top;
    st->pager.finished = 0u;
    st->at_line_start = 1u;
    st->wait.active = 0u;
}

uint16_t uw2_dlg_pager_fill(const uw2_dlg_state *st)
{
    if (st == 0) {
        return 0u;
    }
    return uw2_dlg_lines_left(&st->area, st->area.top);
}

uint16_t uw2_dlg_pager_line_y(const uw2_dlg_state *st, uint16_t k)
{
    /* The original print loop (0x41C7 -> 0x4790) holds DS:0x87F4 and adds
     * DS:0x87F6 after each line; the page always starts at DS:0x880A. */
    if (st == 0) {
        return 0u;
    }
    return (uint16_t)(st->area.top + (uint16_t)(k * st->area.step));
}

uint16_t uw2_dialog_page_lines(const uw2_dlg_state *st, uint16_t *out_line, uint16_t cap)
{
    uint16_t fill;
    uint16_t n = 0u;
    uint16_t k;

    if (st == 0 || out_line == 0 || cap == 0u) {
        return 0u;
    }
    fill = uw2_dlg_pager_fill(st);
    if (fill == 0u) {
        return 0u;
    }
    for (k = 0u; k < fill && n < cap; k++) {
        uint16_t idx = (uint16_t)(st->pager.page_first + k);

        if (idx >= st->text.count) {
            break;
        }
        out_line[n] = idx;
        n++;
    }
    return n;
}

uint16_t uw2_dialog_advance(uw2_dlg_state *st)
{
    uint16_t fill;
    uint16_t next;

    if (st == 0) {
        return 0u;
    }
    fill = uw2_dlg_pager_fill(st);
    if (fill == 0u || st->text.count == 0u) {
        st->pager.finished = 1u;
        return 0u;
    }
    next = (uint16_t)(st->pager.page_first + fill);
    if (next >= st->text.count) {
        st->pager.finished = 1u;
        return 0u;
    }
    /* Pagination branch loc_0464D (0x0464D): field filled ->
     *   add [87F4h],87F6h      (cursor to the next line)
     *   lcall SEG1:0x4638      (f_14278: blinking indicator + key wait)
     *   ... fill the field with color 7 (loc_00906 again) ...
     *   mov [87F4h],880Ah      (cursor to the start of the field)
     * By the time of pagination DS:0x87F4 = y of the last printed line
     * (area.top + (fill-1)*step), after add - area.top + fill*step. It is at
     * this point that f_14278 draws the "more" indicator. */
    st->pager.y = (uint16_t)(st->area.top + (uint16_t)(fill * st->area.step));
    st->pager.page = (uint16_t)(st->pager.page + 1u);
    st->pager.page_first = next;
    st->at_line_start = 1u;
    uw2_dlg_wait_begin(st);
    st->wait.page_break = 1u;
    return 1u;
}

uint16_t uw2_dialog_page_count(const uw2_dlg_state *st)
{
    uint16_t fill;
    uint16_t pages = 0u;
    uint16_t first = 0u;

    if (st == 0) {
        return 0u;
    }
    fill = uw2_dlg_pager_fill(st);
    if (fill == 0u || st->text.count == 0u) {
        return 0u;
    }
    while (first < st->text.count) {
        pages++;
        first = (uint16_t)(first + fill);
        if (pages > 100u) {
            break;
        }
    }
    return pages;
}

/* --------------------------------------------------------------- waiting */

int uw2_dlg_wait_key_ignored(uint8_t game_key)
{
    /* f_057FD (0x57FD, branch 0x581C..0x5836):
     *   al = get_key(); cmp al,0Dh / je; cmp al,1Bh / je; cmp al,30h / je;
     *   otherwise -> continue the wait loop. */
    return !(game_key == UW2_DLG_KEY_ENTER || game_key == UW2_DLG_KEY_ESC ||
             game_key == UW2_DLG_KEY_ZERO);
}

void uw2_dlg_wait_begin(uw2_dlg_state *st)
{
    if (st == 0) {
        return;
    }
    st->wait.active = 1u;
    st->wait.frames = 0u;
    st->wait.ignored = 0u;
    st->wait.result = (uint16_t)UW2_DLG_WAIT_NONE;
}

uw2_dlg_rect uw2_dlg_wait_cursor(const uw2_dlg_state *st)
{
    uw2_dlg_rect r;
    uint16_t di;
    uint16_t si;

    r.x = 0u;
    r.y = 0u;
    r.w = UW2_DLG_GLYPH_HEIGHT;   /* push 10h in f_14278 (0x142C3) */
    r.h = UW2_DLG_GLYPH_HEIGHT;
    if (st == 0) {
        return r;
    }
    /* f_14278 (0x14278):
     *   di = (87FA - 87F8) / 2 + 87F8        (cwd/sub/sar - signed division)
     *   si = (87F2 == 87F8) ? 87F4 : 87F4 + 18h
     *   if (di > 4Eh) di = 4Eh;  if (si > 180h) si = 180h */
    di = (uint16_t)((uint16_t)(st->right - st->left) / 2u + st->left);
    si = (st->at_line_start != 0u) ? st->pager.y : (uint16_t)(st->pager.y + UW2_DLG_LINE_STEP);
    if (di > 0x004Eu) {
        di = 0x004Eu;
    }
    if (si > 0x0180u) {
        si = 0x0180u;
    }
    r.x = di;
    r.y = si;
    return r;
}

static uw2_dlg_wait_result finish_wait(uw2_dlg_state *st, uw2_dlg_wait_result res)
{
    st->wait.active = 0u;
    st->wait.result = (uint16_t)res;
    if (res == UW2_DLG_WAIT_DISMISS || res == UW2_DLG_WAIT_ABORT) {
        if (st->wait.page_break != 0u) {
            /* line "mov [87F4h],880Ah" from loc_0464D: cursor to the start of the field */
            st->pager.y = st->area.top;
            st->wait.page_break = 0u;
        }
        st->at_line_start = 1u;
    }
    return res;
}

uw2_dlg_wait_result uw2_dlg_wait_key(uw2_dlg_state *st, uint8_t game_key)
{
    if (st == 0) {
        return UW2_DLG_WAIT_NONE;
    }
    if (st->wait.active == 0u) {
        return UW2_DLG_WAIT_NONE;
    }
    st->wait.frames = (uint16_t)(st->wait.frames + 1u);
    if (uw2_dlg_wait_key_ignored(game_key) != 0) {
        /* Key read and buffer cleared (0x4087 -> kbd_dispatch + flush),
         * but waiting continues. */
        st->wait.ignored = (uint16_t)(st->wait.ignored + 1u);
        st->wait.result = (uint16_t)UW2_DLG_WAIT_IGNORED;
        return UW2_DLG_WAIT_IGNORED;
    }
    return finish_wait(st, UW2_DLG_WAIT_DISMISS);
}

uw2_dlg_wait_result uw2_dlg_wait_mouse(uw2_dlg_state *st, int button_down)
{
    if (st == 0 || st->wait.active == 0u) {
        return UW2_DLG_WAIT_NONE;
    }
    /* 0x582D: call 0x4E52 (0x4D49 left button | 0x4D80 right button) -> if != 0, exit. */
    if (button_down == 0) {
        st->wait.result = (uint16_t)UW2_DLG_WAIT_IGNORED;
        return UW2_DLG_WAIT_IGNORED;
    }
    return finish_wait(st, UW2_DLG_WAIT_DISMISS);
}

uw2_dlg_wait_result uw2_dlg_wait_driver(uw2_dlg_state *st, int driver_alive)
{
    if (st == 0 || st->wait.active == 0u) {
        return UW2_DLG_WAIT_NONE;
    }
    /* 0x5804..0x5814: call 0x1685 (int 66h AX=F100); or ax,ax; je -> return 0.
     * That is, if the driver is absent, waiting ends without a key. */
    if (driver_alive == 0) {
        return finish_wait(st, UW2_DLG_WAIT_ABORT);
    }
    return UW2_DLG_WAIT_NONE;
}

/* uw2_storyhost.c - story-script host core.
 *
 * The host loads a hero SNR pair and the shared SNR0 pair, mirrors the
 * documented story blocks of the save slot into the VM data segment, matches
 * a route in the current section/subsection, runs the VM through a small
 * application callback table, and writes section/subsection/flags/variables
 * back to the slot.  Presentation is intentionally outside this file.
 */
#include "uw2_storyhost.h"

#include "uw2_save.h"

#include <stdio.h>
#include <string.h>

static uw2_story_pair *story_pair(uw2_story *h, unsigned ctx)
{
    return (ctx == UW2_STORY_CTX_SHARED) ? &h->shared_story : &h->hero_story;
}

static const uw2_story_pair *story_pair_const(const uw2_story *h, unsigned ctx)
{
    return (ctx == UW2_STORY_CTX_SHARED) ? &h->shared_story : &h->hero_story;
}

static uw2_vm *story_vm(uw2_story *h, unsigned ctx)
{
    return (ctx == UW2_STORY_CTX_SHARED) ? &h->shared_vm : &h->vm;
}

static const uw2_vm *story_vm_const(const uw2_story *h, unsigned ctx)
{
    return (ctx == UW2_STORY_CTX_SHARED) ? &h->shared_vm : &h->vm;
}

/* ---------- host -> VM hook wrappers ---------- */

static void sh_panel_open(void *u, uint8_t panel)
{
    uw2_story *h = (uw2_story *)u;

    if (h->ui.panel_open != NULL) {
        h->ui.panel_open(h->ui.user, panel);
    }
}

static void sh_panel_close_last(void *u)
{
    uw2_story *h = (uw2_story *)u;

    if (h->ui.panel_close_last != NULL) {
        h->ui.panel_close_last(h->ui.user);
    }
}

static void sh_panel_close_all(void *u)
{
    uw2_story *h = (uw2_story *)u;

    if (h->ui.panel_close_all != NULL) {
        h->ui.panel_close_all(h->ui.user);
    }
}

static void sh_panel_select(void *u, uint8_t panel)
{
    uw2_story *h = (uw2_story *)u;

    if (h->ui.panel_select != NULL) {
        h->ui.panel_select(h->ui.user, panel);
    }
}

static void sh_wait_key(void *u)
{
    uw2_story *h = (uw2_story *)u;

    if (h->ui.wait_key != NULL) {
        h->ui.wait_key(h->ui.user);
    }
}

static void sh_show_text(void *u, uint16_t mes)
{
    uw2_story *h = (uw2_story *)u;

    if (h->ui.show_text != NULL) {
        h->ui.show_text(h->ui.user, mes);
    }
}

static void sh_show_line(void *u, uint16_t mes)
{
    uw2_story *h = (uw2_story *)u;

    if (h->ui.show_line != NULL) {
        h->ui.show_line(h->ui.user, mes);
    }
}

static void sh_show_line_var(void *u, uint16_t mes)
{
    uw2_story *h = (uw2_story *)u;

    if (h->ui.show_line_var != NULL) {
        h->ui.show_line_var(h->ui.user, mes);
    }
}

static void sh_menu(void *u, uint8_t var, uint16_t mes, uint8_t lines)
{
    uw2_story *h = (uw2_story *)u;
    unsigned choice = 0u;

    (void)lines;
    if (h->ui.menu != NULL) {
        choice = h->ui.menu(h->ui.user, var, mes);
    }
    if (h->active != NULL) {
        uw2_vm_set_var(h->active, var, (uint16_t)choice);
    }
}

static void sh_question(void *u, uint8_t var)
{
    uw2_story *h = (uw2_story *)u;
    unsigned choice = 0u;

    if (h->ui.question != NULL) {
        choice = h->ui.question(h->ui.user, var);
    }
    if (h->active != NULL) {
        uw2_story_question_flag(h->active, var, (choice != 0u) ? 1 : 0);
    }
}

void uw2_story_question_flag(uw2_vm *vm, unsigned flag, int yes)
{
    if (vm == NULL || flag >= UW2_VM_FLAG_BYTES * 8u) {
        return;
    }
    if (yes) {
        uw2_vm_set_flag(vm, flag, 1);
        return;
    }
    {
        const unsigned byte = flag >> 3;
        const unsigned bit = flag & 7u;
        const uint8_t mask = (uint8_t)(0xFEu << bit);

        vm->ds[vm->flags_off + byte] =
            (uint8_t)(vm->ds[vm->flags_off + byte] & mask);
    }
}

static void sh_set_position(void *u, uint8_t pos)
{
    uw2_story *h = (uw2_story *)u;

    if (h->ui.set_position != NULL) {
        h->ui.set_position(h->ui.user, pos);
    }
}

static void sh_window(void *u, uint16_t a, uint16_t b, uint8_t c)
{
    uw2_story *h = (uw2_story *)u;

    if (h->ui.window != NULL) {
        h->ui.window(h->ui.user, a, b, c);
    }
}

static uint16_t sh_compute(void *u, uint8_t op, uint8_t a, uint8_t b, uint8_t c)
{
    uw2_story *h = (uw2_story *)u;

    if (h->ui.compute != NULL) {
        return h->ui.compute(h->ui.user, op, a, b, c);
    }
    return 0u;
}

static uint16_t sh_sysval(void *u, uint8_t index, uint8_t operand)
{
    uw2_story *h = (uw2_story *)u;

    if (h->ui.sysval != NULL) {
        return h->ui.sysval(h->ui.user, index, operand);
    }
    if (h->slot == NULL) {
        return 0u;
    }
    switch (index) {
    case 2u: return (uint16_t)h->slot[UW2_SAVE_OFS_YEAR];
    case 3u: return (uint16_t)h->slot[UW2_SAVE_OFS_MONTH];
    case 4u: return (uint16_t)h->slot[UW2_SAVE_OFS_DAY];
    case 5u: return (uint16_t)h->slot[UW2_SAVE_OFS_PORT];
    case 7u: return (uint16_t)h->slot[UW2_SAVE_OFS_TICK];
    default: break;
    }
    (void)operand;
    return 0u;
}

static void story_install_hooks(uw2_story *h, uw2_vm *vm)
{
    memset(&vm->hooks, 0, sizeof vm->hooks);
    vm->hooks.user = h;
    vm->hooks.panel_open = sh_panel_open;
    vm->hooks.panel_close_last = sh_panel_close_last;
    vm->hooks.panel_close_all = sh_panel_close_all;
    vm->hooks.panel_select = sh_panel_select;
    vm->hooks.wait_key = sh_wait_key;
    vm->hooks.show_text = sh_show_text;
    vm->hooks.show_line = sh_show_line;
    vm->hooks.show_line_var = sh_show_line_var;
    vm->hooks.menu = sh_menu;
    vm->hooks.question = sh_question;
    vm->hooks.set_position = sh_set_position;
    vm->hooks.window = sh_window;
    vm->hooks.compute = sh_compute;
    vm->hooks.sysval = sh_sysval;
}

/* ---------- loading ---------- */

static void story_pair_clear(uw2_story_pair *p)
{
    uw2_buf_free(&p->dat);
    uw2_text_free(&p->bank);
    memset(p, 0, sizeof *p);
}

static int story_load_pair(uw2_story_pair *p, const char *dat_path,
                           const char *mes_path, uw2_err *err)
{
    uw2_buf mes;

    memset(&mes, 0, sizeof mes);
    story_pair_clear(p);
    if (dat_path == NULL || mes_path == NULL) {
        uw2_err_set(err, "story: DAT and MES paths are required");
        return 0;
    }
    if (!uw2_read_file(dat_path, &p->dat, err)) {
        return 0;
    }
    if (!uw2_read_file(mes_path, &mes, err)) {
        story_pair_clear(p);
        return 0;
    }
    if (!uw2_text_read(mes.data, mes.size, 4, UW2_TEXT_SCENARIO, &p->bank,
                       err)) {
        uw2_buf_free(&mes);
        story_pair_clear(p);
        return 0;
    }
    p->nsec = uw2_vm_sections(p->dat.data, p->dat.size, p->secs, 64u);
    if (p->nsec == 0u) {
        uw2_err_set(err, "%s: no SNR sections", dat_path);
        uw2_buf_free(&mes);
        story_pair_clear(p);
        return 0;
    }
    uw2_buf_free(&mes);
    p->loaded = 1;
    return 1;
}

void uw2_story_init(uw2_story *h, uint8_t *slot, unsigned hero)
{
    if (h == NULL) {
        return;
    }
    memset(h, 0, sizeof *h);
    h->slot = slot;
    h->hero = hero;
    uw2_vm_init(&h->vm, 1);
    uw2_vm_init(&h->shared_vm, 0);
    story_install_hooks(h, &h->vm);
    story_install_hooks(h, &h->shared_vm);
}

void uw2_story_free(uw2_story *h)
{
    if (h == NULL) {
        return;
    }
    story_pair_clear(&h->hero_story);
    story_pair_clear(&h->shared_story);
    memset(h, 0, sizeof *h);
}

int uw2_story_load_hero(uw2_story *h, const char *dat_path,
                        const char *mes_path, uw2_err *err)
{
    if (h == NULL) {
        return 0;
    }
    return story_load_pair(&h->hero_story, dat_path, mes_path, err);
}

int uw2_story_load_shared(uw2_story *h, const char *dat_path,
                          const char *mes_path, uw2_err *err)
{
    if (h == NULL) {
        return 0;
    }
    return story_load_pair(&h->shared_story, dat_path, mes_path, err);
}

void uw2_story_set_ui(uw2_story *h, const uw2_story_ui *ui)
{
    if (h == NULL) {
        return;
    }
    if (ui == NULL) {
        memset(&h->ui, 0, sizeof h->ui);
    } else {
        h->ui = *ui;
    }
}

/* ---------- persistent state ---------- */

static void story_offsets(unsigned ctx, unsigned *section, unsigned *subsection,
                          unsigned *flags, unsigned *vars)
{
    if (ctx == UW2_STORY_CTX_SHARED) {
        *section = UW2_STORY_OFS_SHARED_SECTION;
        *subsection = UW2_STORY_OFS_SHARED_SUBSECTION;
        *flags = UW2_STORY_OFS_SHARED_FLAGS;
        *vars = UW2_STORY_OFS_SHARED_VARS;
    } else {
        *section = UW2_STORY_OFS_HERO_SECTION;
        *subsection = UW2_STORY_OFS_HERO_SUBSECTION;
        *flags = UW2_STORY_OFS_HERO_FLAGS;
        *vars = UW2_STORY_OFS_HERO_VARS;
    }
}

static void story_read_state(uw2_story *h, unsigned ctx, uint8_t *section,
                             uint8_t *subsection)
{
    uw2_vm *vm = story_vm(h, ctx);
    unsigned sec_off;
    unsigned sub_off;
    unsigned flag_off;
    unsigned var_off;
    unsigned flag_ds = (ctx == UW2_STORY_CTX_SHARED) ? UW2_VM_SHARED_FLAGS
                                                     : UW2_VM_PROTAG_FLAGS;
    unsigned var_ds = (ctx == UW2_STORY_CTX_SHARED) ? UW2_VM_SHARED_VARS
                                                    : UW2_VM_PROTAG_VARS;

    if (h->slot != NULL) {
        story_offsets(ctx, &sec_off, &sub_off, &flag_off, &var_off);
        *section = h->slot[sec_off];
        *subsection = h->slot[sub_off];
        memcpy(&vm->ds[flag_ds], &h->slot[flag_off], 4u);
        memcpy(&vm->ds[var_ds], &h->slot[var_off], UW2_VM_VARS * 2u);
        vm->section = *section;
        vm->subsection = *subsection;
    } else {
        *section = vm->section;
        *subsection = vm->subsection;
    }
}

static void story_write_state(uw2_story *h, unsigned ctx)
{
    uw2_vm *vm = story_vm(h, ctx);
    unsigned sec_off;
    unsigned sub_off;
    unsigned flag_off;
    unsigned var_off;
    unsigned flag_ds = (ctx == UW2_STORY_CTX_SHARED) ? UW2_VM_SHARED_FLAGS
                                                     : UW2_VM_PROTAG_FLAGS;
    unsigned var_ds = (ctx == UW2_STORY_CTX_SHARED) ? UW2_VM_SHARED_VARS
                                                    : UW2_VM_PROTAG_VARS;

    if (h->slot == NULL) {
        return;
    }
    story_offsets(ctx, &sec_off, &sub_off, &flag_off, &var_off);
    h->slot[sec_off] = vm->section;
    h->slot[sub_off] = vm->subsection;
    memcpy(&h->slot[flag_off], &vm->ds[flag_ds], 4u);
    memcpy(&h->slot[var_off], &vm->ds[var_ds], UW2_VM_VARS * 2u);
}

/* ---------- execution ---------- */

int uw2_story_run(uw2_story *h, unsigned ctx, uint8_t selector,
                  uint8_t qualifier, uw2_story_result *out, uw2_err *err)
{
    uw2_story_pair *p;
    uw2_vm *vm;
    uint32_t base = 0;
    uint8_t section;
    uint8_t subsection;
    const uw2_story_pair *cp;
    int ret = 0;

    if (out != NULL) {
        memset(out, 0, sizeof *out);
    }
    if (h == NULL || (ctx != UW2_STORY_CTX_HERO &&
                      ctx != UW2_STORY_CTX_SHARED)) {
        uw2_err_set(err, "story: invalid host/context");
        return -1;
    }
    p = story_pair(h, ctx);
    cp = story_pair_const(h, ctx);
    vm = story_vm(h, ctx);
    if (!p->loaded) {
        uw2_err_set(err, "story: context %u is not loaded", ctx);
        return -1;
    }
    story_read_state(h, ctx, &section, &subsection);
    if ((size_t)section >= p->nsec) {
        uw2_err_set(err, "story: section %u is out of range (%zu sections)",
                    (unsigned)section, p->nsec);
        return -1;
    }
    if (!uw2_vm_table_base(cp->dat.data, cp->dat.size, cp->secs[section],
                           (unsigned)subsection, &base)) {
        uw2_err_set(err, "story: section %u subsection %u has no route table",
                    (unsigned)section, (unsigned)subsection);
        return -1;
    }
    story_install_hooks(h, vm);
    h->active = vm;
    uw2_vm_set_script(vm, cp->dat.data, (uint32_t)cp->dat.size, base,
                      section, subsection);
    /* The original route matcher and interpreter clear variable 63
     * (greeting suppression) before lookup and before execution. */
    uw2_vm_set_var(vm, 63u, 0u);
    if (!uw2_vm_route_match(vm, selector, qualifier)) {
        h->active = NULL;
        return 0;
    }
    uw2_vm_set_var(vm, 63u, 0u);
    {
        uw2_vm_end end = uw2_vm_run(vm);
        uw2_vm_outcome oc = uw2_vm_result(vm);
        int advanced = 0;

        if (oc.next_section || oc.next_subsection) {
            uw2_vm_apply_advance(vm);
            advanced = 1;
        }
        story_write_state(h, ctx);
        if (out != NULL) {
            out->found = 1;
            out->end = (end == UW2_VM_END_OK) ? 1 : 0;
            out->advanced = advanced;
            out->stop_all = oc.stop_all;
            out->section = vm->section;
            out->subsection = vm->subsection;
            out->steps = vm->steps;
        }
    }
    h->active = NULL;
    ret = 1;
    return ret;
}

uint16_t uw2_story_get_var(const uw2_story *h, unsigned ctx, unsigned n)
{
    if (h == NULL || n >= UW2_VM_VARS) {
        return 0u;
    }
    return uw2_vm_var(story_vm_const(h, ctx), n);
}

int uw2_story_get_flag(const uw2_story *h, unsigned ctx, unsigned n)
{
    if (h == NULL || n >= UW2_VM_FLAG_BYTES * 8u) {
        return 0;
    }
    return uw2_vm_flag(story_vm_const(h, ctx), n);
}

/* ---------- message text ---------- */

const uw2_text_bank *uw2_story_messages(const uw2_story *h, unsigned ctx)
{
    const uw2_story_pair *p;

    if (h == NULL) {
        return NULL;
    }
    p = story_pair_const(h, ctx);
    if (!p->loaded) {
        return NULL;
    }
    return &p->bank;
}

static void story_player_name(const uw2_story *h, int surname, char *out,
                              size_t cap)
{
    size_t k = 0;
    const uint8_t *p;

    if (out == NULL || cap == 0u) {
        return;
    }
    out[0] = '\0';
    if (h->slot == NULL || h->hero >= UW2_SAVE_SAILORS) {
        return;
    }
    p = h->slot + UW2_SAVE_OFS_SAILORS +
        (size_t)h->hero * UW2_SAVE_SAILOR_SIZE + (surname ? 9u : 0u);
    while (k + 1u < cap && k < 9u && p[k] != 0u) {
        out[k] = (char)p[k];
        k++;
    }
    out[k] = '\0';
}

static void story_expand(const uw2_story *h, unsigned ctx, const char *src,
                         uint32_t len, char *dst, size_t cap)
{
    size_t out = 0;
    uint32_t pos = 0;
    const uw2_vm *vm = story_vm_const(h, ctx);

    if (dst == NULL || cap == 0u) {
        return;
    }
    if (len > 1u && src[0] == '|') {
        uint32_t close = 1;

        while (close < len && src[close] != '|') {
            close++;
        }
        if (close < len) {
            pos = close + 1u;
            if (pos < len && src[pos] == '\n') {
                pos++;
            }
        }
    }
    while (pos < len && out + 1u < cap) {
        const char ch = src[pos];

        if (ch == '$' && pos + 1u < len) {
            const char code = src[pos + 1u];

            if (code == 'n' || code == 's') {
                char name[16];
                size_t k;

                story_player_name(h, code == 's', name, sizeof name);
                for (k = 0; name[k] != '\0' && out + 1u < cap; k++) {
                    dst[out++] = name[k];
                }
                pos += 2u;
                continue;
            }
            if ((code == 'd' || code == 'r') && pos + 3u < len &&
                src[pos + 2u] >= '0' && src[pos + 2u] <= '9' &&
                src[pos + 3u] >= '0' && src[pos + 3u] <= '9') {
                const unsigned idx = (unsigned)(src[pos + 2u] - '0') * 10u +
                                     (unsigned)(src[pos + 3u] - '0');
                const uint16_t value = uw2_vm_var(vm, idx);

                if (code == 'd') {
                    char num[8];

                    (void)snprintf(num, sizeof num, "%u", (unsigned)value);
                    for (size_t k = 0; num[k] != '\0' && out + 1u < cap; k++) {
                        dst[out++] = num[k];
                    }
                    pos += 4u;
                    continue;
                }
                {
                    unsigned addr = (unsigned)value;

                    while (addr < UW2_VM_DS_SIZE &&
                           vm->ds[addr] != 0u && out + 1u < cap) {
                        dst[out++] = (char)vm->ds[addr];
                        addr++;
                    }
                }
                pos += 4u;
                continue;
            }
        }
        dst[out++] = ch;
        pos++;
    }
    dst[out] = '\0';
}

int uw2_story_message_text(const uw2_story *h, unsigned ctx, uint16_t mes,
                           char *out, size_t cap)
{
    const uw2_story_pair *p;
    const uw2_text_record *rec;
    const char *raw;
    uint32_t len;

    if (h == NULL || out == NULL || cap == 0u) {
        return 0;
    }
    p = story_pair_const(h, ctx);
    if (!p->loaded || mes >= p->bank.rec_count) {
        return 0;
    }
    rec = &p->bank.recs[mes];
    if (rec->count == 0u || rec->first >= p->bank.str_count) {
        return 0;
    }
    raw = uw2_text_at(&p->bank, mes, 0u);
    if (raw == NULL) {
        return 0;
    }
    len = p->bank.strs[rec->first].len;
    story_expand(h, ctx, raw, len, out, cap);
    return 1;
}

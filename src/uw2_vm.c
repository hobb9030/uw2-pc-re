/* UW2 VM — script interpreter. Port to C11; the model was reconstructed from
 * MAIN.EXE byte-for-byte (disassembly src/main/asm/seg3_mono.asm) and verified
 * on all game scripts. References in comments are Ghidra addresses (= offset
 * in the image + 0x10000). See notes/findings/vm-interpreter.md.
 *
 *   dispatcher                    0x4394F   families by the opcode's high 2 bits
 *   0x00-0x3F assignment          0x4313E
 *   0x40-0x7F arithmetic/bits     0x4333E
 *   0x80-0xBF compare+branch      0x43478
 *   0xC0-0xFF actions             0x43607   table of 64 words at 0x4362B
 *   read byte/word from stream    0x432B7 / 0x432CB (word is big-endian)
 *   operand resolution            0x4308B (source) / 0x430F7 (destination)
 *   route matching                0x43A85 (common) / 0x43BC6 (hero)
 *   execution error               0x4320F2 (code 0x170)
 */

#include "uw2_vm.h"

#include <string.h>

/* ---------- near data access (DS) ---------- */

static uint8_t rd8(const uw2_vm *vm, uint16_t a)
{
    return vm->ds[a];
}

static void wr8(uw2_vm *vm, uint16_t a, uint8_t v)
{
    vm->ds[a] = v;
}

/* Word in DS: low byte at the lower address. */
static uint16_t rd16(const uw2_vm *vm, uint16_t a)
{
    return (uint16_t)(vm->ds[a] | ((uint16_t)vm->ds[(uint16_t)(a + 1u)] << 8));
}

static void wr16(uw2_vm *vm, uint16_t a, uint16_t v)
{
    vm->ds[a] = (uint8_t)(v & 0xFFu);
    vm->ds[(uint16_t)(a + 1u)] = (uint8_t)(v >> 8);
}

/* ---------- script stream ---------- */

static uint8_t stream_byte(uw2_vm *vm)
{
    if (vm->script == NULL || vm->ip >= vm->script_len) {
        vm->halted = 1;
        return 0xFFu;
    }
    return vm->script[vm->ip++];
}

/* 0x432CB: word from the stream — high byte first. */
static uint16_t stream_word(uw2_vm *vm)
{
    uint16_t hi = stream_byte(vm);
    uint16_t lo = stream_byte(vm);
    return (uint16_t)((hi << 8) | lo);
}

/* ---------- operand resolution ---------- */

/* 0x4308B: source operand. Form 0 — direct variable (word), 1 — indirect
 * (the variable's value is a DS offset), 2 — flags bit (0xFFFF if
 * set, else 0), 3 — immediate 8-bit. Returns the DS address where the
 * value lives; for forms 2 and 3 this is the interpreter's scratch slot. */
static uint16_t src_addr(uw2_vm *vm, uint8_t form, uint8_t operand)
{
    switch (form) {
    case 0:
        return (uint16_t)(vm->vars_off + (uint16_t)(operand * 2u));
    case 1:
        return rd16(vm, (uint16_t)(vm->vars_off + (uint16_t)(operand * 2u)));
    case 2: {
        uint8_t byte = rd8(vm, (uint16_t)(vm->flags_off + (uint16_t)(operand >> 3)));
        uint8_t mask = (uint8_t)(1u << (operand & 7u));
        wr16(vm, UW2_VM_SLOT_A, ((byte & mask) != 0u) ? 0xFFFFu : 0u);
        return UW2_VM_SLOT_A;
    }
    default:
        wr16(vm, UW2_VM_SLOT_A, operand);
        return UW2_VM_SLOT_A;
    }
}

/* 0x430F7: destination operand. Form 0 — direct variable, 1 — indirect,
 * 2 — flags bit (mask 1<<bit is stored in the slot), 3 — invalid. */
static uint16_t dst_addr(uw2_vm *vm, uint8_t form, uint8_t operand)
{
    switch (form) {
    case 0:
        return (uint16_t)(vm->vars_off + (uint16_t)(operand * 2u));
    case 1:
        return rd16(vm, (uint16_t)(vm->vars_off + (uint16_t)(operand * 2u)));
    case 2:
        wr16(vm, UW2_VM_SLOT_B, (uint16_t)(1u << (operand & 7u)));
        return UW2_VM_SLOT_B;
    default:
        return UW2_VM_SLOT_B;
    }
}

/* ---------- initialization and state ---------- */

void uw2_vm_init(uw2_vm *vm, int protagonist)
{
    memset(vm, 0, sizeof(*vm));
    vm->flags_off = protagonist ? UW2_VM_PROTAG_FLAGS : UW2_VM_SHARED_FLAGS;
    vm->vars_off = protagonist ? UW2_VM_PROTAG_VARS : UW2_VM_SHARED_VARS;
    vm->max_steps = 1000000u;
    vm->seed = 0x1234u;
    vm->halted = 1;
}

void uw2_vm_set_script(uw2_vm *vm, const uint8_t *data, uint32_t len, uint32_t base,
                       uint8_t section, uint8_t subsection)
{
    /* ip is counted from the base of the mapped subsection (in the original the buffer
     * is loaded at address V + L, ip = 0) — so we shift the pointer immediately. */
    vm->script = (len > base) ? (data + base) : NULL;
    vm->map_base = base;
    vm->script_len = (len > base) ? (len - base) : 0;
    vm->section = section;
    vm->subsection = subsection;
    vm->ip = 0;
    vm->halted = 0;
    vm->next_section = 0;
    vm->next_subsection = 0;
    vm->stop_all = 0;
    vm->steps = 0;
}

uint16_t uw2_vm_var(const uw2_vm *vm, unsigned n)
{
    if (n >= UW2_VM_VARS) {
        return 0;
    }
    return rd16(vm, (uint16_t)(vm->vars_off + n * 2u));
}

void uw2_vm_set_var(uw2_vm *vm, unsigned n, uint16_t v)
{
    if (n < UW2_VM_VARS) {
        wr16(vm, (uint16_t)(vm->vars_off + n * 2u), v);
    }
}

int uw2_vm_flag(const uw2_vm *vm, unsigned n)
{
    uint8_t byte;
    if (n >= UW2_VM_FLAG_BYTES * 8u) {
        return 0;
    }
    byte = rd8(vm, (uint16_t)(vm->flags_off + (n >> 3)));
    return ((byte & (uint8_t)(1u << (n & 7u))) != 0u) ? 1 : 0;
}

void uw2_vm_set_flag(uw2_vm *vm, unsigned n, int on)
{
    uint16_t a;
    uint8_t mask;
    if (n >= UW2_VM_FLAG_BYTES * 8u) {
        return;
    }
    a = (uint16_t)(vm->flags_off + (n >> 3));
    mask = (uint8_t)(1u << (n & 7u));
    if (on) {
        wr8(vm, a, (uint8_t)(rd8(vm, a) | mask));
    } else {
        wr8(vm, a, (uint8_t)(rd8(vm, a) & (uint8_t)~mask));
    }
}

uint16_t uw2_vm_random(uw2_vm *vm, uint16_t bound)
{
    vm->seed = vm->seed * 1103515245u + 12345u;
    if (bound == 0u) {
        return 0;
    }
    return (uint16_t)(((vm->seed >> 16) & 0x7FFFu) % bound);
}

uw2_vm_outcome uw2_vm_result(const uw2_vm *vm)
{
    uw2_vm_outcome o;
    o.next_section = vm->next_section;
    o.next_subsection = vm->next_subsection;
    o.stop_all = vm->stop_all;
    return o;
}

void uw2_vm_apply_advance(uw2_vm *vm)
{
    if (vm->next_subsection) {
        vm->subsection = (uint8_t)(vm->subsection + 1u);
    }
    if (vm->next_section) {
        /* 0x439EC: section++, subsection = 0, four flag bytes are cleared */
        vm->section = (uint8_t)(vm->section + 1u);
        vm->subsection = 0;
        memset(&vm->ds[vm->flags_off], 0, 4u);
    }
    vm->next_section = 0;
    vm->next_subsection = 0;
}

/* ---------- opcode lengths and names ---------- */

unsigned uw2_vm_opcode_len(uint8_t opcode)
{
    uint8_t fam = (uint8_t)(opcode >> 6);
    if (fam == 0) {
        /* 0x431C7: 4 bytes if the source is immediate (form 3),
         * the destination is not a flag (form != 2), and variant 0 (word). */
        if (((opcode >> 2) & 3u) == 3u && ((opcode >> 4) & 3u) != 2u
            && (opcode & 3u) == 0u) {
            return 4;
        }
        return 3;
    }
    if (fam == 1) {
        return 3;
    }
    if (fam == 2) {
        /* 0x43478: 4 bytes when comparing with a flag on the right and a NON-flag on the left
         * (the source is not form 2), otherwise 5. */
        if (((opcode >> 4) & 3u) == 2u && ((opcode >> 2) & 3u) != 2u) {
            return 4;
        }
        return 5;
    }
    switch (opcode) {
    case 0xC0: case 0xC5: case 0xCA: case 0xCD: case 0xD1: case 0xE4:
    case 0xE6: case 0xE7: case 0xE8: case 0xE9: case 0xEA: case 0xEC:
    case 0xED: case 0xEE: case 0xFB:
        return 2;
    case 0xC8: case 0xCC: case 0xD4: case 0xD9: case 0xE2: case 0xE3:
    case 0xF9: case 0xFC:
        return 3;
    case 0xC9: case 0xEB: case 0xFA:
        return 4;
    case 0xD0: case 0xDC:
        return 5;
    case 0xCB:
        return 6;
    case 0xC3: case 0xC4: case 0xC7: case 0xF0: case 0xF1: case 0xF2:
    case 0xF4: case 0xF8: case 0xFF:
        return 1;
    case 0xFE:
        return 3;
    default:
        return 0;   /* handler vm_action_invalid (0x436AB) */
    }
}

const char *uw2_vm_opcode_name(uint8_t opcode)
{
    uint8_t fam = (uint8_t)(opcode >> 6);
    if (fam == 0) {
        static const char *const names[4] = {"assign", "assign_byte",
                                             "assign_bad", "sysval"};
        return names[opcode & 3u];
    }
    if (fam == 1) {
        return "arith";
    }
    if (fam == 2) {
        return "compare";
    }
    switch (opcode) {
    case 0xC0: return "panel_open";
    case 0xC3: return "panel_close";
    case 0xC4: return "panels_close_all";
    case 0xC5: return "panel_select";
    case 0xC7: return "wait_key";
    case 0xC8: return "show_text";
    case 0xC9: return "menu";
    case 0xCA: return "set_position";
    case 0xCB: return "window";
    case 0xCC: return "show_line";
    case 0xCD: return "show_line_var";
    case 0xD0: return "compute_deref";
    case 0xD1: return "fleet_course";
    case 0xD4: return "show_text2";
    case 0xD9: return "guild_line";
    case 0xDC: return "compute";
    case 0xE2: return "sys2";
    case 0xE3: return "sys3";
    case 0xE4: return "gold_set";
    case 0xE6: return "gold_add";
    case 0xE7: return "gold_sub";
    case 0xE8: return "sys8";
    case 0xE9: return "question";
    case 0xEA: return "gold_ingots";
    case 0xEB: return "random";
    case 0xEC: return "sys12";
    case 0xED: return "sys13";
    case 0xEE: return "free_cargo";
    case 0xF0: return "next_subsection";
    case 0xF1: return "next_section";
    case 0xF2: return "stop";
    case 0xF4: return "ending";
    case 0xF8: return "stop_all";
    case 0xF9: return "ship_create";
    case 0xFA: return "ship_commission";
    case 0xFB: return "mate_add";
    case 0xFC: return "sys28";
    case 0xFE: return "goto";
    case 0xFF: return "end_block";
    default:   return "invalid";
    }
}

/* ---------- execution error ---------- */

static int vm_error(uw2_vm *vm, uint16_t code)
{
    if (vm->hooks.error != NULL) {
        vm->hooks.error(vm->hooks.user, vm->opcode, code);
    }
    vm->halted = 1;
    return 0;
}

/* ---------- family 0x00-0x3F: assignment (0x4313E) ---------- */

static int vm_family_assign(uw2_vm *vm)
{
    uint8_t op = vm->opcode;
    uint8_t variant = (uint8_t)(op & 3u);        /* 0 word, 1 byte, 3 system value */
    uint8_t src_form = (uint8_t)((op >> 2) & 3u);
    uint8_t dst_form = (uint8_t)((op >> 4) & 3u);
    uint8_t b1;
    uint8_t b2;
    uint16_t src;
    uint16_t dst;

    /* encoding checks: 0x43184..0x431C4 */
    if (variant == 2u || dst_form == 3u) {
        return vm_error(vm, 0x170u);
    }
    if (src_form == 2u && dst_form < 2u) {
        return vm_error(vm, 0x170u);
    }
    if (dst_form == 2u && (src_form == 0u || variant != 0u)) {
        return vm_error(vm, 0x170u);
    }

    b1 = stream_byte(vm);           /* destination operand */
    b2 = stream_byte(vm);           /* source operand */
    src = src_addr(vm, src_form, b2);

    if (dst_form != 2u && variant == 0u && src_form == 3u) {
        /* 16-bit immediate: (b2 << 8) | b3 — 0x43293 */
        uint8_t b3 = stream_byte(vm);
        wr16(vm, src, (uint16_t)(((uint16_t)b2 << 8) | b3));
    }

    dst = dst_addr(vm, dst_form, b1);

    if (variant == 3u) {
        /* system value: table of 8 entries at 0x431ED, index in b2.
         * For sysval 0 the destination must be indirect (form 1, string). */
        uint16_t sv;
        if (b2 > 7u) {
            return vm_error(vm, 0x170u);
        }
        if (b2 == 0u && dst_form != 1u) {
            return vm_error(vm, 0x170u);
        }
        sv = (vm->hooks.sysval != NULL)
                 ? vm->hooks.sysval(vm->hooks.user, b2, b1)
                 : 0u;
        if (b2 != 0u) {
            wr16(vm, (uint16_t)(vm->vars_off + (uint16_t)(b1 * 2u)), sv);
        }
        /* sysval 0 — string via a pointer from a variable: the caller copies it
         * (in the original — from DS:0x620 into the memory at the pointer). */
    } else if (dst_form == 0u) {
        wr16(vm, dst, (variant != 0u) ? (uint16_t)rd8(vm, src) : rd16(vm, src));
    } else if (dst_form == 1u) {
        if (variant != 0u) {
            wr8(vm, dst, rd8(vm, src));
        } else {
            wr16(vm, dst, rd16(vm, src));
        }
    } else {
        /* dst_form == 2: writing a flags bit (0x432F5):
         * byte = (byte & ~mask) | (value & mask), value is "non-zero" → 0xFFFF */
        uint8_t mask = rd8(vm, dst);
        uint16_t byi = (uint16_t)(b1 >> 3);
        uint8_t val;
        wr16(vm, src, (rd16(vm, src) != 0u) ? 0xFFFFu : 0u);
        wr8(vm, (uint16_t)(vm->flags_off + byi),
            (uint8_t)(rd8(vm, (uint16_t)(vm->flags_off + byi)) & (uint8_t)~mask));
        val = (uint8_t)(rd8(vm, src) & mask);
        wr8(vm, (uint16_t)(vm->flags_off + byi),
            (uint8_t)(rd8(vm, (uint16_t)(vm->flags_off + byi)) | val));
    }

    return vm->halted ? 0 : 1;
}

/* ---------- family 0x40-0x7F: arithmetic and bits (0x4333E) ---------- */

static int vm_family_arith(uw2_vm *vm)
{
    uint8_t op = vm->opcode;
    uint8_t sel = (uint8_t)(op & 0x23u);      /* 0..3: + - * /  0x20..: | & >> << */
    uint8_t src_form = (uint8_t)((op >> 2) & 3u);
    uint8_t byte_mode = (uint8_t)((op >> 4) & 1u);
    uint8_t b1 = stream_byte(vm);             /* destination (first in the stream) */
    uint8_t b2 = stream_byte(vm);             /* source */
    uint16_t src = src_addr(vm, src_form, b2);
    uint16_t dst = dst_addr(vm, byte_mode, b1);
    uint16_t a;
    uint16_t b;

    if (src_form == 2u && sel != 0x20u && sel != 0x21u) {
        /* 0x433CA: the flag is normalized to 0/1 before arithmetic */
        wr8(vm, src, (uint8_t)((rd8(vm, src) != 0u) ? 1u : 0u));
    }

    a = (src_form != 0u) ? (uint16_t)rd8(vm, src) : rd16(vm, src);
    b = (byte_mode != 0u) ? (uint16_t)rd8(vm, dst) : rd16(vm, dst);

    switch (sel) {
    case 0x00:
        b = (uint16_t)(b + a);
        break;
    case 0x01:
        b = (uint16_t)(b - a);
        break;
    case 0x02:
        b = (uint16_t)(b * a);
        break;
    case 0x03:
        if (a == 0u) {
            b = 0xFFFFu;
            (void)vm_error(vm, 0x170u);
        } else {
            b = (uint16_t)(b / a);
        }
        break;
    case 0x20:
        b = (uint16_t)(b | a);
        break;
    case 0x21:
        b = (uint16_t)(b & a);
        break;
    case 0x22:
        b = (uint16_t)(b >> (a & 7u));
        break;
    default:
        b = (uint16_t)(b << (a & 7u));
        break;
    }

    if (byte_mode != 0u) {
        wr8(vm, dst, (uint8_t)(b & 0xFFu));
    } else {
        wr16(vm, dst, b);
    }
    return vm->halted ? 0 : 1;
}

/* ---------- family 0x80-0xBF: compare and branch (0x43478) ---------- */

static int vm_family_compare(uw2_vm *vm)
{
    uint8_t op = vm->opcode;
    uint8_t cond = (uint8_t)(op & 3u);        /* 0 ==, 1 !=, 2 <=, 3 >= */
    uint8_t a_form = (uint8_t)((op >> 2) & 3u);
    uint8_t b_form = (uint8_t)((op >> 4) & 3u);
    int result;
    uint16_t target;

    if (b_form == 3u) {
        return vm_error(vm, 0x170u);
    }
    /* 0x434BE: when comparing with a flag on the right, the left operand must be a flag
     * or an immediate (form >= 2), and the condition may only be == or !=. */
    if (b_form == 2u && (a_form < 2u || cond >= 2u)) {
        return vm_error(vm, 0x170u);
    }

    if (b_form == 2u) {
        /* Comparison with a flag on the right (0x434D8..0x4354E):
         *   left is not a flag: expected = cond & 1, length 4 bytes;
         *   left is also a flag: two flags are compared, length 5 bytes. */
        uint8_t b1 = stream_byte(vm);
        int flag_b = (int)((rd8(vm, (uint16_t)(vm->flags_off + (uint16_t)(b1 >> 3)))
                            >> (b1 & 7u)) & 1u);
        if (a_form == 2u) {
            uint8_t b2 = stream_byte(vm);
            int flag_a = (int)((rd8(vm, (uint16_t)(vm->flags_off + (uint16_t)(b2 >> 3)))
                                >> (b2 & 7u)) & 1u);
            result = (flag_a == flag_b) ? 1 : 0;
        } else {
            result = ((int)(cond & 1u) == flag_b) ? 1 : 0;
        }
        target = stream_word(vm);
        if (result == 0) {
            vm->ip = target;
            vm->ip_absolute = 1;
        }
        return vm->halted ? 0 : 1;
    }

    {
        uint8_t b1 = stream_byte(vm);        /* right operand */
        uint8_t b2 = stream_byte(vm);        /* left operand */
        uint16_t a_ptr = src_addr(vm, a_form, b2);
        uint16_t b_ptr = dst_addr(vm, b_form, b1);
        uint16_t a = rd16(vm, a_ptr);
        uint16_t b = rd16(vm, b_ptr);

        switch (cond) {
        case 0:
            result = (a == b) ? 1 : 0;
            break;
        case 1:
            result = (a != b) ? 1 : 0;
            break;
        case 2:
            result = (a <= b) ? 1 : 0;
            break;
        default:
            result = (a >= b) ? 1 : 0;
            break;
        }
        target = stream_word(vm);
        if (result == 0) {
            vm->ip = target;
            vm->ip_absolute = 1;
        }
    }
    return vm->halted ? 0 : 1;
}

/* ---------- family 0xC0-0xFF: actions (0x43607) ---------- */

static int vm_family_action(uw2_vm *vm)
{
    uint8_t op = vm->opcode;
    uw2_vm_hooks *h = &vm->hooks;
    void *u = vm->hooks.user;
    uint8_t b1;
    uint8_t b2;

    switch (op) {
    case 0xC0:                       /* panel: make current (clearing the text) */
        b1 = stream_byte(vm);
        if (h->panel_open != NULL) { h->panel_open(u, b1); }
        break;
    case 0xC3:                       /* close the last panel */
        if (h->panel_close_last != NULL) { h->panel_close_last(u); }
        break;
    case 0xC4:                       /* close all panels */
        if (h->panel_close_all != NULL) { h->panel_close_all(u); }
        break;
    case 0xC5:                       /* return to the open panel */
        b1 = stream_byte(vm);
        if (h->panel_select != NULL) { h->panel_select(u, b1); }
        break;
    case 0xC7:                       /* wait for a key (SEG1 0x14278) */
        if (h->wait_key != NULL) { h->wait_key(u); }
        break;
    case 0xC8:                       /* show MES text with substitution parsing */
        b1 = stream_byte(vm);
        b2 = stream_byte(vm);
        if (h->show_text != NULL) {
            h->show_text(u, (uint16_t)(((uint16_t)b1 << 8) | b2));
        }
        break;
    case 0xC9: {                     /* forced menu from MES strings */
        uint8_t var = stream_byte(vm);
        uint16_t mes = stream_word(vm);
        if (h->menu != NULL) { h->menu(u, var, mes, 0u); }
        break;
    }
    case 0xCA:                       /* position in the dialog */
        b1 = stream_byte(vm);
        if (h->set_position != NULL) { h->set_position(u, b1); }
        break;
    case 0xCB: {                     /* window: u16, u16, u8 */
        uint16_t a = stream_word(vm);
        uint16_t b = stream_word(vm);
        uint8_t c = stream_byte(vm);
        if (h->window != NULL) { h->window(u, a, b, c); }
        break;
    }
    case 0xCC:                       /* MES string */
        b1 = stream_byte(vm);
        b2 = stream_byte(vm);
        if (h->show_line != NULL) {
            h->show_line(u, (uint16_t)(((uint16_t)b1 << 8) | b2));
        }
        break;
    case 0xCD:                       /* MES string, number in a variable */
        b1 = stream_byte(vm);
        if (h->show_line_var != NULL) {
            h->show_line_var(u, uw2_vm_var(vm, b1));
        }
        break;
    case 0xD0:                       /* computation with dereferencing of the third operand */
    case 0xDC: {                     /* same without dereferencing */
        uint8_t dst_var = stream_byte(vm);
        uint8_t a = stream_byte(vm);
        uint8_t b = stream_byte(vm);
        uint8_t c = stream_byte(vm);
        uint16_t res = 0;
        if (op == 0xD0u) {
            /* low byte of the variable with number b */
            b = rd8(vm, (uint16_t)(vm->vars_off + (uint16_t)(b * 2u)));
        }
        if (h->compute != NULL) { res = h->compute(u, op, a, b, c); }
        wr16(vm, (uint16_t)(vm->vars_off + (uint16_t)(dst_var * 2u)), res);
        break;
    }
    case 0xD1:                       /* fleet heading recalculation */
        b1 = stream_byte(vm);
        if (h->fleet_course != NULL) { h->fleet_course(u, b1); }
        break;
    case 0xD4:                       /* MES text (like C8, but a different parsing path) */
        b1 = stream_byte(vm);
        b2 = stream_byte(vm);
        if (h->show_text != NULL) {
            h->show_text(u, (uint16_t)(((uint16_t)b1 << 8) | b2));
        }
        break;
    case 0xD9:                       /* close panels, Guild/royal string */
        b1 = stream_byte(vm);
        b2 = stream_byte(vm);
        if (h->panel_close_all != NULL) { h->panel_close_all(u); }
        if (h->guild_line != NULL) { h->guild_line(u, b1, b2); }
        break;
    case 0xE2:
        b1 = stream_byte(vm);
        b2 = stream_byte(vm);
        if (h->sys2 != NULL) { h->sys2(u, b1, b2); }
        break;
    case 0xE3:
        b1 = stream_byte(vm);
        b2 = stream_byte(vm);
        if (h->sys3 != NULL) { h->sys3(u, b1, b2); }
        break;
    case 0xE4:
        b1 = stream_byte(vm);
        if (h->gold_set != NULL) { h->gold_set(u, b1); }
        break;
    case 0xE6:
        b1 = stream_byte(vm);
        if (h->gold_add != NULL) { h->gold_add(u, b1); }
        break;
    case 0xE7:
        b1 = stream_byte(vm);
        if (h->gold_sub != NULL) { h->gold_sub(u, b1); }
        break;
    case 0xE8:
        b1 = stream_byte(vm);
        if (h->sys8 != NULL) { h->sys8(u, b1); }
        break;
    case 0xE9:                       /* question (replaces C7 in the choice branch) */
        b1 = stream_byte(vm);
        if (h->question != NULL) { h->question(u, b1); }
        break;
    case 0xEA:
        b1 = stream_byte(vm);
        if (h->gold_ingots != NULL) { h->gold_ingots(u, b1); }
        break;
    case 0xEB: {                     /* random 0..bound-1 */
        uint8_t var = stream_byte(vm);
        uint16_t bound = stream_word(vm);
        if (h->random != NULL) {
            h->random(u, var, bound);
        } else {
            uw2_vm_set_var(vm, var, uw2_vm_random(vm, bound));
        }
        break;
    }
    case 0xEC:
        b1 = stream_byte(vm);
        if (h->sys12 != NULL) { h->sys12(u, b1); }
        break;
    case 0xED:
        b1 = stream_byte(vm);
        if (h->sys13 != NULL) { h->sys13(u, b1); }
        break;
    case 0xEE:
        b1 = stream_byte(vm);
        if (h->free_cargo != NULL) { h->free_cargo(u, b1); }
        break;
    case 0xF0:                       /* "next subsection" flag (DS:0xBC92) */
        vm->next_subsection = 1;
        break;
    case 0xF1:                       /* "next section" flag (DS:0xBC90) */
        vm->next_section = 1;
        break;
    case 0xF2:                       /* stop: si = 0 */
        vm->halted = 1;
        return 0;
    case 0xF4:                       /* finale: darken the palette, go to END.EXE */
        b1 = stream_byte(vm);
        if (h->ending != NULL) { h->ending(u, b1); }
        /* original's gotcha: the handler does ip += 1, not += 2 (0x438DC) */
        return vm->halted ? 0 : 1;
    case 0xF8:                       /* "stop completely": return 0 outward, the script proceeds */
        vm->stop_all = 1;
        break;
    case 0xF9:
        b1 = stream_byte(vm);
        b2 = stream_byte(vm);
        if (h->ship_create != NULL) { h->ship_create(u, b1, b2); }
        break;
    case 0xFA: {
        uint8_t unused = stream_byte(vm);
        uint16_t mes = stream_word(vm);
        if (h->ship_commission != NULL) { h->ship_commission(u, unused, mes); }
        break;
    }
    case 0xFB:
        b1 = stream_byte(vm);
        if (h->mate_add != NULL) { h->mate_add(u, b1); }
        break;
    case 0xFC:
        b1 = stream_byte(vm);
        b2 = stream_byte(vm);
        if (h->sys28 != NULL) { h->sys28(u, b1, b2); }
        break;
    case 0xFE: {                     /* jump by absolute address */
        uint16_t t = stream_word(vm);
        vm->ip = t;
        vm->ip_absolute = 1;
        return vm->halted ? 0 : 1;
    }
    case 0xFF:                       /* end of block */
        break;
    default:                         /* invalid opcodes: vm_action_invalid */
        return vm_error(vm, 0x170u);
    }
    return vm->halted ? 0 : 1;
}

/* ---------- route matching (0x43A85 / 0x43BC6) ---------- */

int uw2_vm_route_match(uw2_vm *vm, uint8_t selector, uint8_t qualifier)
{
    /* Entries start at the current ip: (selector, qualifier, u16 target);
     * the terminator is 0xFF in the selector. The target is counted from the buffer base
     * (verified: see notes/findings/vm-interpreter.md §4). */
    while (vm->ip + 3u < vm->script_len) {
        uint8_t sel = vm->script[vm->ip];
        uint8_t qual;
        uint16_t dest;
        if (sel == 0xFFu) {
            return 0;
        }
        qual = vm->script[(uint16_t)(vm->ip + 1u)];
        dest = (uint16_t)(((uint16_t)vm->script[(uint16_t)(vm->ip + 2u)] << 8)
                          | vm->script[(uint16_t)(vm->ip + 3u)]);
        vm->ip = (uint16_t)(vm->ip + 4u);
        if (sel != selector) {
            if (selector >= 0x82u) {
                continue;            /* 0x433AFB: cmp al,0x82 / jae — skip */
            }
            if (sel != 0xA3u) {
                continue;
            }
        }
        if (qual != qualifier && qual != 0xFFu) {
            continue;
        }
        vm->ip = dest;
        return 1;
    }
    return 0;
}

/* ---------- run loop (0x4394F) ---------- */

uw2_vm_end uw2_vm_run(uw2_vm *vm)
{
    int si = 1;

    vm->halted = 0;
    vm->next_section = 0;
    vm->next_subsection = 0;
    vm->stop_all = 0;
    vm->steps = 0;

    while (si != 0) {
        if (++vm->steps > vm->max_steps) {
            break;                   /* port guard: in the original the limit is the game itself */
        }
        vm->opcode_ip = vm->ip;
        vm->ip_absolute = 0;
        vm->opcode = stream_byte(vm);
        if (vm->halted) {
            break;
        }
        if (vm->hooks.step != NULL) {
            vm->hooks.step(vm->hooks.user, vm->opcode_ip, vm->opcode);
        }
        switch (vm->opcode >> 6) {
        case 0:
            si = vm_family_assign(vm);
            break;
        case 1:
            si = vm_family_arith(vm);
            break;
        case 2:
            si = vm_family_compare(vm);
            break;
        default:
            si = vm_family_action(vm);
            break;
        }
        /* ip is normalized by the opcode length (like `add [614h],N` in the handlers),
         * if the handler did not take a branch. */
        if (si != 0 && vm->ip_absolute == 0) {
            vm->ip = (uint16_t)(vm->opcode_ip + uw2_vm_opcode_len(vm->opcode));
        }
    }

    /* Epilogue 0x439A1: close panels, then apply the branches. */
    if (vm->hooks.panel_close_all != NULL) {
        vm->hooks.panel_close_all(vm->hooks.user);
    }
    return vm->stop_all ? UW2_VM_END_SCRIPT : UW2_VM_END_OK;
}

/* ------------------------------------------------------------------ */
/* Parsing the script file SNR*.DAT                                      */
/* ------------------------------------------------------------------ */
/* The same three functions that used to live in port/vmrun.c: now they are used by
 * both the driver (vmrun) and the port (--play), so that the tables are read identically.
 * Format: notes/findings/vm-interpreter.md §2 (magic SNDT, section table
 * u32 BE from 0x10 to 0xFFFFFFFF, table 1 of subsections, table 2 of routes
 * as pairs "u16 key, u16 target"). */

static unsigned vm_u16be(const uint8_t *b, size_t off)
{
    return (unsigned)(((unsigned)b[off] << 8) | (unsigned)b[off + 1]);
}

static uint32_t vm_u32be(const uint8_t *b, size_t off)
{
    return ((uint32_t)b[off] << 24) | ((uint32_t)b[off + 1] << 16)
           | ((uint32_t)b[off + 2] << 8) | (uint32_t)b[off + 3];
}

size_t uw2_vm_sections(const uint8_t *b, size_t len, uint32_t *out, size_t max)
{
    size_t n = 0;
    size_t off = 0x10;

    if (b == NULL || out == NULL) {
        return 0;
    }
    while (off + 4 <= len && n < max) {
        const uint32_t v = vm_u32be(b, off);

        if (v == 0xFFFFFFFFu) {
            break;
        }
        out[n++] = v;
        off += 4;
    }
    return n;
}

int uw2_vm_table_base(const uint8_t *b, size_t len, uint32_t v, unsigned sub,
                      uint32_t *base)
{
    unsigned tlen;
    uint32_t b2;

    if (b == NULL || base == NULL || (size_t)v + 2 > len) {
        return 0;
    }
    tlen = vm_u16be(b, v);
    b2 = v + tlen;
    if (sub == 0) {
        *base = b2;
        return (b2 < len) ? 1 : 0;
    }
    {
        const size_t off = (size_t)v + 2u + 2u * (size_t)(sub - 1u);

        if (off + 2u > len || off + 2u > (size_t)v + tlen) {
            return 0;
        }
        *base = v + vm_u16be(b, off);
        return (*base < len) ? 1 : 0;
    }
}

size_t uw2_vm_routes(const uint8_t *b, size_t len, uint32_t base, uw2_vm_route *out,
                     size_t max)
{
    size_t n = 0;
    size_t off = base;

    if (b == NULL || out == NULL) {
        return 0;
    }
    while (off + 4 <= len && n < max) {
        const unsigned key = vm_u16be(b, off);
        const unsigned dest = vm_u16be(b, off + 2);

        if (key == 0xFFFFu && dest == 0xFFFFu) {
            break;
        }
        out[n].key = key;
        out[n].dest = dest;
        out[n].pos = (unsigned)off;
        n++;
        off += 4;
    }
    return n;
}

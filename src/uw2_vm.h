/* UW2 VM — script interpreter (SNR*.DAT), C11 port.
 *
 * The model was reconstructed from the golden binary (MAIN.EXE, SEG3) and verified on all
 * game scripts: 745 routes, 22,743 instructions, 0 invalid opcodes
 * (tools/vmdecode.py). Details, addresses and disassembly quotes —
 * notes/findings/vm-interpreter.md.
 *
 * VM state in the original (DS offsets):
 *   DS:0x060E section           DS:0x060F subsection
 *   DS:0x0610 pointer to the flag array (bytes, bits)
 *   DS:0x0612 pointer to the variable array (words)
 *   DS:0x0614 instruction offset (ip)
 *   DS:0x0616/0x0618 DAT/MES handles
 *   DS:0x061A/0x061C far pointer for stream reading
 *   DS:0xBC7E current opcode     DS:0xBC90 «next section» (F1)
 *   DS:0xBC92 «next subsection» (F0)
 *   hero:      flags DS:0x0E5A, variables DS:0x0E62 (64 words)
 *   common:    flags DS:0x0EE4, variables DS:0x0EEC (64 words)
 *
 * The port keeps the entire near data segment (DS) as a 64 KB array: then indirect
 * addressing (form 1 — the variable holds a DS offset) works as in the original,
 * rather than "approximately".
 */
#ifndef UW2_VM_H
#define UW2_VM_H

#include <stdint.h>

#define UW2_VM_DS_SIZE    0x10000u
#define UW2_VM_VARS       64u    /* words in the variable array */
#define UW2_VM_FLAG_BYTES 8u     /* 64 flags = 8 bytes */

/* Hero flags/variables (DS:0x0E5A / 0x0E62) and common-script ones (0x0EE4 / 0x0EEC). */
#define UW2_VM_PROTAG_FLAGS 0x0E5Au
#define UW2_VM_PROTAG_VARS  0x0E62u
#define UW2_VM_SHARED_FLAGS 0x0EE4u
#define UW2_VM_SHARED_VARS  0x0EECu

/* Interpreter work slots (in the original — frame local variables).
 * They are placed at the end of the DS image, beyond the game data (BSS up to DS:0xC790). */
#define UW2_VM_SLOT_A 0xCFF0u
#define UW2_VM_SLOT_B 0xCFF2u

/* Run outcome (return value of vm_dispatcher, Ghidra 0x4394F). */
typedef enum {
    UW2_VM_END_SCRIPT = 0,   /* si == 0: F2, invalid opcode, F8 */
    UW2_VM_END_OK     = 1
} uw2_vm_end;

/* What the dispatcher does after the script stops. */
typedef struct {
    int next_section;     /* F1: advance section, reset subsection, clear flags */
    int next_subsection;  /* F0: advance subsection */
    int stop_all;         /* F8: return 0 outward (the caller stops work) */
} uw2_vm_outcome;

/* Hooks into game subsystems. Each corresponds to a call from an opcode handler;
 * by default (NULL) — "not implemented": the VM continues, the call is considered done.
 * Return — the value the original receives from the game function (where it is
 * used: 0xD0/0xD1, 0xC9). */
typedef struct uw2_vm_hooks {
    void *user;
    /* presentation (see port/uw2_dialog.c) */
    void (*panel_open)(void *user, uint8_t panel);
    void (*panel_close_last)(void *user);
    void (*panel_close_all)(void *user);
    void (*panel_select)(void *user, uint8_t panel);
    void (*wait_key)(void *user);                    /* C7 */
    void (*show_text)(void *user, uint16_t mes);     /* C8  */
    void (*show_line)(void *user, uint16_t mes);     /* CC, D4 */
    void (*show_line_var)(void *user, uint16_t mes); /* CD */
    void (*menu)(void *user, uint8_t var, uint16_t mes, uint8_t lines); /* C9 */
    void (*set_position)(void *user, uint8_t pos);   /* CA */
    void (*window)(void *user, uint16_t a, uint16_t b, uint8_t c); /* CB */
    void (*guild_line)(void *user, uint8_t table, uint8_t selector); /* D9 */
    void (*question)(void *user, uint8_t var);       /* E9 */
    void (*ending)(void *user, uint8_t ending);      /* F4 */
    /* game computations: return the value the original writes into the variable */
    uint16_t (*compute)(void *user, uint8_t op, uint8_t a, uint8_t b, uint8_t c); /* D0 */
    void (*fleet_course)(void *user, uint8_t var);   /* D1 */
    void (*sys2)(void *user, uint8_t var, uint8_t n);  /* E2 */
    void (*sys3)(void *user, uint8_t var, uint8_t n);  /* E3 */
    void (*gold_set)(void *user, uint8_t var);       /* E4 */
    void (*gold_add)(void *user, uint8_t var);       /* E6 */
    void (*gold_sub)(void *user, uint8_t var);       /* E7 */
    void (*sys8)(void *user, uint8_t var);           /* E8 */
    void (*gold_ingots)(void *user, uint8_t var);    /* EA */
    void (*random)(void *user, uint8_t var, uint16_t bound); /* EB */
    void (*sys12)(void *user, uint8_t var);          /* EC */
    void (*sys13)(void *user, uint8_t var);          /* ED */
    void (*free_cargo)(void *user, uint8_t var);     /* EE */
    void (*ship_create)(void *user, uint8_t type, uint8_t unused); /* F9 */
    void (*ship_commission)(void *user, uint8_t unused, uint16_t mes); /* FA */
    void (*mate_add)(void *user, uint8_t sailor);    /* FB */
    void (*sys28)(void *user, uint8_t a, uint8_t b); /* FC */
    /* system values for opcodes with variant 3 (var = sys(idx)) */
    uint16_t (*sysval)(void *user, uint8_t index, uint8_t operand);
    /* runtime error (invalid opcode, division by 0): the original calls 0x320F2 */
    void (*error)(void *user, uint8_t opcode, uint16_t code);
    /* every executed opcode (for tracing and cross-checks; may be NULL) */
    void (*step)(void *user, uint16_t ip, uint8_t opcode);
} uw2_vm_hooks;

typedef struct {
    /* near game data (DS). The flag and variable arrays live inside. */
    uint8_t  ds[UW2_VM_DS_SIZE];
    uint16_t flags_off;
    uint16_t vars_off;

    uint8_t  section;      /* DS:0x060E */
    uint8_t  subsection;   /* DS:0x060F */
    uint16_t ip;           /* DS:0x0614, relative to the subsection buffer base */
    uint16_t opcode_ip;    /* position of the current opcode (for normalizing ip) */
    int      ip_absolute;  /* the handler has already set ip (jump/branch) */
    uint8_t  opcode;       /* DS:0xBC7E */

    /* mapped subsection: pointer to the whole file + base */
    const uint8_t *script;
    uint32_t script_len;   /* how many bytes are available from the base */
    uint32_t map_base;     /* base offset in the file (for reports) */

    int halted;            /* si == 0: script stopped */
    int next_section;      /* DS:0xBC90 */
    int next_subsection;   /* DS:0xBC92 */
    int stop_all;          /* F8 */

    uint32_t steps;        /* executed instruction counter (loop protection) */
    uint32_t max_steps;

    uw2_vm_hooks hooks;
    uint32_t seed;         /* PRNG for EB (see uw2_vm_random) */
} uw2_vm;

/* Initialization: zeroes DS, sets the hero or common-script flags/variables. */
void uw2_vm_init(uw2_vm *vm, int protagonist);

/* Map a subsection: data = the whole file, base = offset of the route table. */
void uw2_vm_set_script(uw2_vm *vm, const uint8_t *data, uint32_t len, uint32_t base,
                       uint8_t section, uint8_t subsection);

/* Access to variables and flags (values as in the original: word/bit). */
uint16_t uw2_vm_var(const uw2_vm *vm, unsigned n);
void     uw2_vm_set_var(uw2_vm *vm, unsigned n, uint16_t v);
int      uw2_vm_flag(const uw2_vm *vm, unsigned n);
void     uw2_vm_set_flag(uw2_vm *vm, unsigned n, int on);

/* Route-key matching (Ghidra 0x43A85/0x43BC6): iterates entries
 * (u16 key, u16 destination) from the current ip; qualifier 0xFF — template,
 * selector 0xA3 — «any regular port». Returns 1 if found; in that case
 * ip is set to the code of the found route (base + destination).
 * Returns 0 — no route (ip stays on the terminator, the script is untouched). */
int uw2_vm_route_match(uw2_vm *vm, uint8_t selector, uint8_t qualifier);

/* Execute the script from the current ip until it stops (vm_dispatcher, Ghidra 0x4394F).
 * Returns UW2_VM_END_OK if it reached F2/FF, otherwise UW2_VM_END_SCRIPT. */
uw2_vm_end uw2_vm_run(uw2_vm *vm);

/* Outcome of the last run (check after uw2_vm_run). */
uw2_vm_outcome uw2_vm_result(const uw2_vm *vm);

/* Apply the transition from the outcome (as the dispatcher epilogue, Ghidra 0x439EC):
 * F0 — subsection++, F1 — section++, subsection = 0 and clearing the first four
 * bytes of the flags. Loading the new subsection (vm_load_section) is done by the caller:
 * uw2_vm_set_script after this function. */
void uw2_vm_apply_advance(uw2_vm *vm);

/* Opcode length in bytes (including the opcode byte); 0 — invalid opcode;
 * 3 for FE (opcode + jump address). */
unsigned uw2_vm_opcode_len(uint8_t opcode);

/* Opcode name for reports/tracing (not "semantics", but the label from the map). */
const char *uw2_vm_opcode_name(uint8_t opcode);

/* PRNG: the original calls a random number for EB through a game function (0x3294F).
 * The port has its own linear congruential generator with an explicit seed. */
uint16_t uw2_vm_random(uw2_vm *vm, uint16_t bound);

/* ------------------------------------------------------------------ */
/* Parsing of the SNR*.DAT script file (shared by vmrun and the port)       */
/* ------------------------------------------------------------------ */
/* Sections: a u32 big-endian table starting at 0x10, up to 0xFFFFFFFF. */
size_t uw2_vm_sections(const uint8_t *b, size_t len, uint32_t *out, size_t max);

/* Base of table 2 (the route table) of section v for subsection sub. */
int uw2_vm_table_base(const uint8_t *b, size_t len, uint32_t v, unsigned sub,
                      uint32_t *base);

/* Route: key (selector << 8 | qualifier), destination from the table base
 * and the position of the pair in the file. */
typedef struct {
    unsigned key;
    unsigned dest;
    unsigned pos;
} uw2_vm_route;

size_t uw2_vm_routes(const uint8_t *b, size_t len, uint32_t base, uw2_vm_route *out,
                     size_t max);

#endif /* UW2_VM_H */

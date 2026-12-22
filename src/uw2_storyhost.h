/* uw2_storyhost.h - interactive story-script host core (SNR*.DAT/MES).
 *
 * The host owns the two persistent script contexts (protagonist and shared),
 * loads the corresponding SNR pair, dispatches a route in the current
 * section/subsection, runs the VM with application callbacks and mirrors the
 * story state to the save slot.  Text/choice presentation stays in the
 * caller; this module provides the stable VM <-> host seam.
 *
 * Slot mapping (save-relative, derived from DS = slot + 0x0E28):
 *   hero:   section 0x30, subsection 0x31, flags 0x32 (4 B), vars 0x3A (128 B)
 *   shared: section 0xBA, subsection 0xBB, flags 0xBC (4 B), vars 0xC4 (128 B)
 *
 * New documentation is in English.
 */
#ifndef UW2_STORYHOST_H
#define UW2_STORYHOST_H

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_text.h"
#include "uw2_vm.h"

#define UW2_STORY_CTX_HERO    0u
#define UW2_STORY_CTX_SHARED  1u

#define UW2_STORY_OFS_HERO_SECTION    0x30u
#define UW2_STORY_OFS_HERO_SUBSECTION 0x31u
#define UW2_STORY_OFS_HERO_FLAGS      0x32u
#define UW2_STORY_OFS_HERO_VARS       0x3Au
#define UW2_STORY_OFS_SHARED_SECTION    0xBAu
#define UW2_STORY_OFS_SHARED_SUBSECTION 0xBBu
#define UW2_STORY_OFS_SHARED_FLAGS      0xBCu
#define UW2_STORY_OFS_SHARED_VARS       0xC4u

/* Application callbacks.  Menu returns the zero-based item and the host stores
 * it into the VM variable.  Question returns 0/1 and the host applies the E9
 * story-flag rule.  Unset callbacks are safe. */
typedef struct uw2_story_ui {
    void *user;
    void (*panel_open)(void *user, uint8_t panel);
    void (*panel_close_last)(void *user);
    void (*panel_close_all)(void *user);
    void (*panel_select)(void *user, uint8_t panel);
    void (*show_text)(void *user, uint16_t mes);
    void (*show_line)(void *user, uint16_t mes);
    void (*show_line_var)(void *user, uint16_t mes);
    void (*wait_key)(void *user);
    unsigned (*menu)(void *user, uint8_t var, uint16_t mes);
    unsigned (*question)(void *user, uint8_t var);
    void (*set_position)(void *user, uint8_t pos);
    void (*window)(void *user, uint16_t a, uint16_t b, uint8_t c);
    uint16_t (*compute)(void *user, uint8_t op, uint8_t a, uint8_t b, uint8_t c);
    uint16_t (*sysval)(void *user, uint8_t index, uint8_t operand);
} uw2_story_ui;

typedef struct {
    int found;          /* route matched and executed */
    int end;            /* UW2_VM_END_OK */
    int advanced;       /* F0/F1 applied */
    int stop_all;       /* F8 */
    uint8_t section;
    uint8_t subsection;
    uint32_t steps;
} uw2_story_result;

typedef struct {
    uw2_buf dat;
    uw2_text_bank bank;
    uint32_t secs[64];
    size_t nsec;
    int loaded;
} uw2_story_pair;

typedef struct {
    uw2_vm vm;          /* protagonist context */
    uw2_vm shared_vm;   /* shared SNR0 context */
    uw2_story_pair hero_story;
    uw2_story_pair shared_story;
    uint8_t *slot;      /* optional 0x7CC8-byte save slot (not owned) */
    unsigned hero;
    uw2_story_ui ui;
    uw2_vm *active;
} uw2_story;

void uw2_story_init(uw2_story *h, uint8_t *slot, unsigned hero);
void uw2_story_free(uw2_story *h);

/* Load one pair.  MES is parsed as width 4 / scenario (SNR*.MES). */
int uw2_story_load_hero(uw2_story *h, const char *dat_path,
                        const char *mes_path, uw2_err *err);
int uw2_story_load_shared(uw2_story *h, const char *dat_path,
                          const char *mes_path, uw2_err *err);
void uw2_story_set_ui(uw2_story *h, const uw2_story_ui *ui);

/* Run the route selected by (selector, qualifier) in the current section /
 * subsection of ctx.  Returns 1 if a route ran, 0 if none matched, -1 on a
 * structural error.  State is mirrored to the slot before/after the run. */
int uw2_story_run(uw2_story *h, unsigned ctx, uint8_t selector,
                  uint8_t qualifier, uw2_story_result *out, uw2_err *err);

uint16_t uw2_story_get_var(const uw2_story *h, unsigned ctx, unsigned n);
int uw2_story_get_flag(const uw2_story *h, unsigned ctx, unsigned n);
/* E9 result: YES sets bit n; NO clears bits n&~7..n in the same flag byte. */
void uw2_story_question_flag(uw2_vm *vm, unsigned flag, int yes);

/* Raw/expanded message access.  Expansion handles |speaker| stripping, $n/$s,
 * $dNN (decimal VM variable) and $rNN (NUL string at DS address in the VM). */
int uw2_story_message_text(const uw2_story *h, unsigned ctx, uint16_t mes,
                           char *out, size_t cap);
const uw2_text_bank *uw2_story_messages(const uw2_story *h, unsigned ctx);

#endif /* UW2_STORYHOST_H */

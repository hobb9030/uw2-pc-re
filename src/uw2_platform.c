/* uw2_platform.c - keyboard and tick for the UW2 port (C11, no SDL
 * dependencies in this file: numbers already arrive here, so the layer is testable without a window). */
#include "uw2_platform.h"

#include <string.h>

#define UW2_KEY_QUEUE 32
#define UW2_TICK_HZ 18.2

static uint16_t queue[UW2_KEY_QUEUE];
static int queue_head;
static int queue_tail;
static unsigned char flags17;
static double tick_accum;
static int tick_count;

void uw2_plat_init(void) {
    memset(queue, 0, sizeof queue);
    queue_head = 0;
    queue_tail = 0;
    flags17 = 0;
    tick_accum = 0.0;
    tick_count = 0;
}

int uw2_plat_pending(void) {
    const int n = queue_head - queue_tail;
    return n < 0 ? n + UW2_KEY_QUEUE : n;
}

void uw2_plat_push_bios(uint16_t ax) {
    const int next = (queue_head + 1) % UW2_KEY_QUEUE;
    if (next == queue_tail) return;   /* queue is full - the key is lost, as in the BIOS */
    queue[queue_head] = ax;
    queue_head = next;
}

uint16_t uw2_bios_kbd(int ah, int *has) {
    const int empty = (queue_head == queue_tail);
    if (has) *has = empty ? 0 : 1;
    if (ah == 1 || empty) return 0;    /* poll: AX unchanged */
    const uint16_t ax = queue[queue_tail];
    queue_tail = (queue_tail + 1) % UW2_KEY_QUEUE;
    return ax;
}

void uw2_bios_kbd_flags_or(unsigned char mask) {
    flags17 = (unsigned char)(flags17 | mask);
}

unsigned char uw2_plat_flags17(void) {
    return flags17;
}

void uw2_plat_tick_advance(double seconds) {
    tick_accum += seconds;
    const double step = 1.0 / UW2_TICK_HZ;
    while (tick_accum >= step) {
        tick_accum -= step;
        ++tick_count;
    }
}

int uw2_plat_tick_count(void) {
    return tick_count;
}

/* Table "SDL scancode -> PC scancode (set 1)" for keys the game needs:
   top-row digits/letters, Enter/Esc/Space, F1..F10, arrows, Ins/Del/Home/End. */
typedef struct {
    int sdl;
    int bios;
} uw2_scancode_pair;

static const uw2_scancode_pair kScancodes[] = {
    /* SDL_SCANCODE_* (USB HID) -> PC set 1 */
    {4, 0x1E}, {5, 0x30}, {6, 0x2E}, {7, 0x20}, {8, 0x12}, {9, 0x21},
    {10, 0x22}, {11, 0x23}, {12, 0x17}, {13, 0x24}, {14, 0x25}, {15, 0x26},
    {16, 0x32}, {17, 0x31}, {18, 0x18}, {19, 0x19}, {20, 0x10}, {21, 0x13},
    {22, 0x1F}, {23, 0x14}, {24, 0x16}, {25, 0x2F}, {26, 0x11}, {27, 0x2D},
    {28, 0x15}, {29, 0x2C}, {40, 0x1C}, {41, 0x01}, {44, 0x39}, {45, 0x0C},
    {46, 0x0D}, {42, 0x0E}, {43, 0x0F}, {39, 0x27}, {47, 0x1A}, {48, 0x1B},
    {49, 0x28}, {51, 0x2B}, {52, 0x29}, {53, 0x29 + 100}, {57, 0x3A},
    {58, 0x3B}, {59, 0x3C}, {60, 0x3D}, {61, 0x3E}, {62, 0x3F}, {63, 0x40},
    {64, 0x41}, {65, 0x42}, {66, 0x43}, {67, 0x44},
    /* arrows and special keys - the PC reports them as extended (E0), here is the scancode */
    {79, 0x53},   /* Insert,  E0 52 - see note below */
    {80, 0x47},   /* Home */
    {81, 0x49},   /* PageUp */
    {82, 0x53},   /* Delete */
    {83, 0x4F},   /* End */
    {84, 0x51},   /* PageDown */
    {85, 0x4D},   /* Right */
    {86, 0x4B},   /* Left */
    {87, 0x50},   /* Down */
    {88, 0x48},   /* Up */
};

int uw2_plat_bios_scancode(int sdl_scancode) {
    const size_t n = sizeof kScancodes / sizeof kScancodes[0];
    for (size_t i = 0; i < n; ++i) {
        if (kScancodes[i].sdl == sdl_scancode) {
            const int bios = kScancodes[i].bios;
            return bios > 0xFF ? 0 : bios;
        }
    }
    return 0;
}

int uw2_plat_bios_ascii(int sdl_keycode, int shift, int caps) {
    if (sdl_keycode >= 'a' && sdl_keycode <= 'z') {
        const int upper = shift ^ caps;
        return upper ? (sdl_keycode - 'a' + 'A') : sdl_keycode;
    }
    if (sdl_keycode >= '0' && sdl_keycode <= '9') {
        if (!shift) return sdl_keycode;
        switch (sdl_keycode) {
            case '1': return '!';
            case '2': return '@';
            case '3': return '#';
            case '4': return '$';
            case '5': return '%';
            case '6': return '^';
            case '7': return '&';
            case '8': return '*';
            case '9': return '(';
            case '0': return ')';
            default: return sdl_keycode;
        }
    }
    switch (sdl_keycode) {
        case ' ': return ' ';
        case 13: return 13;
        case 8: return 8;
        case 9: return 9;
        case '-': return shift ? '_' : '-';
        case '=': return shift ? '+' : '=';
        case '[': return shift ? '{' : '[';
        case ']': return shift ? '}' : ']';
        case ';': return shift ? ':' : ';';
        case '\'': return shift ? '"' : '\'';
        case ',': return shift ? '<' : ',';
        case '.': return shift ? '>' : '.';
        case '/': return shift ? '?' : '/';
        case '\\': return shift ? '|' : '\\';
        case '`': return shift ? '~' : '`';
        default: return 0;
    }
}

void uw2_plat_push_sdl(int sdl_scancode, int sdl_keycode) {
    const int bios = uw2_plat_bios_scancode(sdl_scancode);
    if (!bios) return;
    const int ascii = uw2_plat_bios_ascii(sdl_keycode, 0, 0);
    const uint16_t ax = (ascii != 0) ? (uint16_t)(ascii & 0xFF)
                                     : (uint16_t)((bios & 0xFF) << 8);
    uw2_plat_push_bios(ax);
}

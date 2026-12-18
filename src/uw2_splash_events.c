/* uw2_splash_events.c - GENERATED file, do not edit by hand.
 *
 * The script of the 13 intro scenes: each iteration of the scene LOOP
 * is expanded into a separate event (drawing a frame its own way,
 * erasing a rectangle, pause, wait). It is obtained
 * by EXECUTING the scene code with a mini 8086 interpreter:
 *   & $PY tools\openanim.py --emit-events port\uw2_splash_events.c
 * Analysis: notes/findings/splash-sprites.md §1-2, §7-8.
 */
#include "uw2_splash.h"

/* scene 0 (0x05202): 18 events */
static const uw2_splash_event scene0[] = {
    {UW2_SPLASH_EV_CLEAR_SCREEN, 0, 0, 0, 0, 0, 0, 0},   /* 0x0520D 0x808 screen clear */
    {UW2_SPLASH_EV_BLIT, 0, 0, 0, 216, 96, 208, 112},   /* 0x0527A 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 0, 1, 0, 216, 224, 208, 24},   /* 0x052CF 0x3CE mode 0 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 9, 0, 0, 0, 0},   /* 0x052DB palette -> record 9 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 10, 0, 0, 0, 0},   /* 0x052DB palette -> record 10 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 11, 0, 0, 0, 0},   /* 0x052E6 palette -> record 11 */
    {UW2_SPLASH_EV_CLEAR_SCREEN, 0, 0, 0, 0, 0, 0, 0},   /* 0x052EB 0x808 screen clear */
    {UW2_SPLASH_EV_BLIT, 0, 2, 0, 120, 188, 400, 24},   /* 0x0533D 0x3CE mode 0 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 9, 0, 0, 0, 0},   /* 0x05344 palette -> record 9 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 10, 0, 0, 0, 0},   /* 0x05344 palette -> record 10 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 11, 0, 0, 0, 0},   /* 0x0534F palette -> record 11 */
    {UW2_SPLASH_EV_CLEAR_SCREEN, 0, 0, 0, 0, 0, 0, 0},   /* 0x05354 0x808 screen clear */
    {UW2_SPLASH_EV_BLIT, 0, 3, 0, 248, 120, 144, 56},   /* 0x053A6 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 0, 4, 0, 128, 192, 384, 40},   /* 0x053F9 0x3CE mode 0 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 9, 0, 0, 0, 0},   /* 0x05400 palette -> record 9 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 10, 0, 0, 0, 0},   /* 0x05400 palette -> record 10 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 11, 0, 0, 0, 0},   /* 0x0540B palette -> record 11 */
    {UW2_SPLASH_EV_CLEAR_SCREEN, 0, 0, 0, 0, 0, 0, 0},   /* 0x05417 0x808 screen clear */
};

/* scene 1 (0x05419): 238 events */
static const uw2_splash_event scene1[] = {
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x0542E pause 4 */
    {UW2_SPLASH_EV_BLIT, 1, 0, 0, 120, 88, 400, 224},   /* 0x0549C 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x054D1 wait */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x054E5 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 5, 0, 0, 0, 0},   /* 0x0553E palette -> record 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 5, 0, 0, 0, 0},   /* 0x0553E palette -> record 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 5, 0, 0, 0, 0},   /* 0x0553E palette -> record 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 5, 0, 0, 0, 0},   /* 0x0553E palette -> record 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 5, 0, 0, 0, 0},   /* 0x0553E palette -> record 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 5, 0, 0, 0, 0},   /* 0x0553E palette -> record 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 5, 0, 0, 0, 0},   /* 0x0553E palette -> record 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 5, 0, 0, 0, 0},   /* 0x0553E palette -> record 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 5, 0, 0, 0, 0},   /* 0x0553E palette -> record 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 5, 0, 0, 0, 0},   /* 0x0553E palette -> record 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 5, 0, 0, 0, 0},   /* 0x0553E palette -> record 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 5, 0, 0, 0, 0},   /* 0x0553E palette -> record 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 5, 0, 0, 0, 0},   /* 0x0553E palette -> record 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 5, 0, 0, 0, 0},   /* 0x0553E palette -> record 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 5, 0, 0, 0, 0},   /* 0x0553E palette -> record 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x054EF pause 5 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 5, 0, 0, 0, 0},   /* 0x0553E palette -> record 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05542 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x0555A pause 4 */
    {UW2_SPLASH_EV_BLIT, 1, 2, 0, 120, 88, 400, 224},   /* 0x055AA 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x055B1 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 6, 0, 0, 0, 0},   /* 0x055C4 palette -> record 6 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 11, 0, 0, 0, 0},   /* 0x0560E palette -> record 11 */
    {UW2_SPLASH_EV_BLIT, 1, 3, 0, 104, 80, 424, 232},   /* 0x0563A 0x3CE mode 0 */
};

/* scene 2 (0x0564A): 191 events */
static const uw2_splash_event scene2[] = {
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 180, 0},   /* 0x05654 pause 180 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05696 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 120, 0},   /* 0x056A8 pause 120 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x056D9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 120, 0},   /* 0x056EB pause 120 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0571C wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 11, 0, 0, 0, 0},   /* 0x0572A palette -> record 11 */
    {UW2_SPLASH_EV_CLEAR_SCREEN, 0, 0, 0, 0, 0, 0, 0},   /* 0x05739 0x808 screen clear */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 12, 0},   /* 0x05756 pause 12 */
    {UW2_SPLASH_EV_OPAQUE, 3, 0, 0, 0, 100, 640, 200},   /* 0x0576F 0x5063 by planes */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05773 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 12, 0},   /* 0x05782 pause 12 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x057E1 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_BLIT, 15, 0, 0, 96, 330, 440, 40},   /* 0x05814 0x3CE mode 0 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 11, 0, 0, 0, 0},   /* 0x05876 palette -> record 11 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 11, 0, 0, 0, 0},   /* 0x05876 palette -> record 11 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 11, 0, 0, 0, 0},   /* 0x05876 palette -> record 11 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 11, 0, 0, 0, 0},   /* 0x05876 palette -> record 11 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 11, 0, 0, 0, 0},   /* 0x05876 palette -> record 11 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 11, 0, 0, 0, 0},   /* 0x05876 palette -> record 11 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 11, 0, 0, 0, 0},   /* 0x05876 palette -> record 11 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 11, 0, 0, 0, 0},   /* 0x05876 palette -> record 11 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 11, 0, 0, 0, 0},   /* 0x05876 palette -> record 11 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 11, 0, 0, 0, 0},   /* 0x05876 palette -> record 11 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 11, 0, 0, 0, 0},   /* 0x05876 palette -> record 11 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 11, 0, 0, 0, 0},   /* 0x05876 palette -> record 11 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 11, 0, 0, 0, 0},   /* 0x05876 palette -> record 11 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 11, 0, 0, 0, 0},   /* 0x05876 palette -> record 11 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 11, 0, 0, 0, 0},   /* 0x05876 palette -> record 11 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x0581F pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05861 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 11, 0, 0, 0, 0},   /* 0x05876 palette -> record 11 */
    {UW2_SPLASH_EV_CLEAR_SCREEN, 0, 0, 0, 0, 0, 0, 0},   /* 0x0588D 0x808 screen clear */
};

/* scene 3 (0x05890): 376 events */
static const uw2_splash_event scene3[] = {
    {UW2_SPLASH_EV_PALETTE, 0, 0, 0, 0, 0, 0, 0},   /* 0x058AB palette -> record 0 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 60, 0},   /* 0x058C0 pause 60 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0599E wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x059D4 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 0, 0, 32, 32},   /* 0x059F9 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 0, 72, 24, 32, 32},   /* 0x05A25 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05A52 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x059D4 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 72, 24, 32, 32},   /* 0x059F9 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 0, 80, 32, 32, 32},   /* 0x05A25 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05A52 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x059D4 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 80, 32, 32, 32},   /* 0x059F9 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 0, 96, 48, 32, 32},   /* 0x05A25 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05A52 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x059D4 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 96, 48, 32, 32},   /* 0x059F9 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 0, 120, 64, 32, 32},   /* 0x05A25 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05A52 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x059D4 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 120, 64, 32, 32},   /* 0x059F9 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 0, 144, 80, 32, 32},   /* 0x05A25 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05A52 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x059D4 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 144, 80, 32, 32},   /* 0x059F9 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 0, 168, 96, 32, 32},   /* 0x05A25 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05A52 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x059D4 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 168, 96, 32, 32},   /* 0x059F9 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 0, 208, 112, 32, 32},   /* 0x05A25 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05A52 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x059D4 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 208, 112, 32, 32},   /* 0x059F9 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 0, 256, 128, 32, 32},   /* 0x05A25 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05A52 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 256, 128, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05A6F pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05A94 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 0, 336, 136, 32, 32},   /* 0x05AC0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05AE3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05AFE pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05B02 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05B14 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 136, 32, 32},   /* 0x05B29 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05B30 wait */
    {UW2_SPLASH_EV_OPAQUE, 12, 0, 0, 88, 48, 464, 280},   /* 0x05B87 0x5063 by planes */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05B8F pause 2 */
    {UW2_SPLASH_EV_GRAB, 255, 255, 0, 48, 64, 240, 208},   /* 0x05BB0 0x29C6 screen snapshot */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05BD9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 8, 128, 48, 64, 240, 208},   /* 0x05C4A 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 8, 128, 48, 64, 240, 208},   /* 0x05C4A 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 8, 128, 48, 64, 240, 208},   /* 0x05C4A 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 8, 128, 48, 64, 240, 208},   /* 0x05C4A 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 8, 128, 48, 64, 240, 208},   /* 0x05C4A 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 8, 128, 48, 64, 240, 208},   /* 0x05C4A 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 8, 128, 48, 64, 240, 208},   /* 0x05C4A 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 8, 128, 48, 64, 240, 208},   /* 0x05C4A 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_BLIT, 12, 1, 0, 368, 120, 48, 16},   /* 0x05C8B 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_BLIT, 12, 2, 0, 368, 120, 48, 16},   /* 0x05C8B 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_BLIT, 12, 3, 0, 368, 120, 48, 16},   /* 0x05C8B 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_BLIT, 12, 2, 0, 368, 120, 48, 16},   /* 0x05C8B 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_BLIT, 12, 1, 0, 368, 120, 48, 16},   /* 0x05C8B 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_BLIT, 12, 1, 0, 368, 120, 48, 16},   /* 0x05C8B 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_BLIT, 12, 2, 0, 368, 120, 48, 16},   /* 0x05C8B 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_BLIT, 12, 3, 0, 368, 120, 48, 16},   /* 0x05C8B 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_BLIT, 12, 2, 0, 368, 120, 48, 16},   /* 0x05C8B 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_BLIT, 12, 1, 0, 368, 120, 48, 16},   /* 0x05C8B 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05C21 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05C92 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 540, 0},   /* 0x05CAD pause 540 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05CE5 wait */
    {UW2_SPLASH_EV_RESTORE, 255, 255, 0, 48, 64, 240, 208},   /* 0x05D06 restore screen region from snapshot */
    {UW2_SPLASH_EV_OPAQUE, 12, 4, 0, 304, 72, 160, 144},   /* 0x05D20 0x5063 by planes */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 60, 0},   /* 0x05D28 pause 60 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05D2C wait */
};

/* scene 4 (0x05D32): 377 events */
static const uw2_splash_event scene4[] = {
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 60, 0},   /* 0x05D42 pause 60 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05DB1 wait */
    {UW2_SPLASH_EV_BLACK_CLEAR, 0, 0, 0, 0, 0, 0, 0},   /* 0x05DBF 0x51E6 to black + clear */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 60, 0},   /* 0x05DC7 pause 60 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 2, 0, 0, 0, 0},   /* 0x05DD0 palette -> record 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05E49 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 0, 0, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 1, 3, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 1, 19, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 1, 35, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 1, 51, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 2, 3, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 2, 19, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 2, 35, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 2, 51, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 1, 3, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 1, 19, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 1, 35, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 1, 51, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 2, 3, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 2, 19, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 2, 35, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 2, 51, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 1, 3, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 1, 19, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 1, 35, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 1, 51, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 2, 3, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 2, 19, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 2, 35, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 2, 51, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05E61 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05E7D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 1, 3, 304, 32, 168, 168},   /* 0x05EBF 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05ED9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05EF6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 168, 168},   /* 0x05F12 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 1, 19, 304, 64, 168, 168},   /* 0x05F5D 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05F80 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05EF6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 64, 168, 168},   /* 0x05F12 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 1, 35, 296, 96, 168, 168},   /* 0x05F5D 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05F80 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05EF6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 296, 96, 168, 168},   /* 0x05F12 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 1, 51, 280, 120, 168, 168},   /* 0x05F5D 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05F80 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05EF6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 280, 120, 168, 168},   /* 0x05F12 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 2, 3, 256, 136, 168, 168},   /* 0x05F5D 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05F80 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05EF6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 256, 136, 168, 168},   /* 0x05F12 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 2, 19, 216, 144, 168, 168},   /* 0x05F5D 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05F80 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05EF6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 216, 144, 168, 168},   /* 0x05F12 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 2, 35, 184, 136, 168, 168},   /* 0x05F5D 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05F80 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05EF6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 184, 136, 168, 168},   /* 0x05F12 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 2, 51, 176, 120, 168, 168},   /* 0x05F5D 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05F80 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05EF6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 176, 120, 168, 168},   /* 0x05F12 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 1, 3, 168, 104, 168, 168},   /* 0x05F5D 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05F80 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05EF6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 168, 104, 168, 168},   /* 0x05F12 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 1, 19, 168, 96, 168, 168},   /* 0x05F5D 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05F80 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05EF6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 168, 96, 168, 168},   /* 0x05F12 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 1, 35, 168, 80, 168, 168},   /* 0x05F5D 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05F80 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05EF6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 168, 80, 168, 168},   /* 0x05F12 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 1, 51, 168, 72, 168, 168},   /* 0x05F5D 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05F80 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x05EF6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 168, 72, 168, 168},   /* 0x05F12 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 2, 3, 168, 64, 168, 168},   /* 0x05F5D 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x05F80 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x05F9D pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 168, 64, 168, 168},   /* 0x05FBA 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 2, 19, 168, 56, 168, 168},   /* 0x05FFD 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06017 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x05F9D pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 168, 56, 168, 168},   /* 0x05FBA 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 2, 35, 168, 56, 168, 168},   /* 0x05FFD 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06017 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x05F9D pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 168, 56, 168, 168},   /* 0x05FBA 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 2, 51, 168, 56, 168, 168},   /* 0x05FFD 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06017 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x05F9D pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 168, 56, 168, 168},   /* 0x05FBA 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 6, 1, 3, 168, 56, 168, 168},   /* 0x05FFD 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06017 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x06032 pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 168, 56, 168, 168},   /* 0x0604F 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 6, 0, 0, 168, 56, 168, 168},   /* 0x06071 0x3CE mode 0 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 0, 0, 0, 0, 0},   /* 0x0607D palette -> record 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06085 wait */
    {UW2_SPLASH_EV_OPAQUE, 6, 3, 0, 88, 48, 464, 280},   /* 0x060A9 0x5063 by planes */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 120, 0},   /* 0x060B1 pause 120 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0614A wait */
    {UW2_SPLASH_EV_OPAQUE, 6, 4, 0, 192, 48, 336, 232},   /* 0x0616B 0x5063 by planes */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 2, 128, 48, 64, 288, 168},   /* 0x061A6 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 2, 128, 48, 64, 288, 168},   /* 0x061A6 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 2, 128, 48, 64, 288, 168},   /* 0x061A6 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 2, 128, 48, 64, 288, 168},   /* 0x061A6 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 2, 128, 48, 64, 288, 168},   /* 0x061A6 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 2, 128, 48, 64, 288, 168},   /* 0x061A6 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 2, 128, 48, 64, 288, 168},   /* 0x061A6 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 2, 128, 48, 64, 288, 168},   /* 0x061A6 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_BLIT, 6, 5, 0, 432, 120, 48, 24},   /* 0x061F1 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_BLIT, 6, 6, 0, 432, 120, 48, 24},   /* 0x061F1 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_BLIT, 6, 7, 0, 432, 120, 48, 24},   /* 0x061F1 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_BLIT, 6, 6, 0, 432, 120, 48, 24},   /* 0x061F1 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_BLIT, 6, 5, 0, 432, 120, 48, 24},   /* 0x061F1 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_BLIT, 6, 5, 0, 432, 120, 48, 24},   /* 0x061F1 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_BLIT, 6, 6, 0, 432, 120, 48, 24},   /* 0x061F1 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_BLIT, 6, 7, 0, 432, 120, 48, 24},   /* 0x061F1 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_BLIT, 6, 6, 0, 432, 120, 48, 24},   /* 0x061F1 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_BLIT, 6, 5, 0, 432, 120, 48, 24},   /* 0x061F1 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0617D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x061F8 wait */
};

/* scene 5 (0x06209): 623 events */
static const uw2_splash_event scene5[] = {
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 540, 0},   /* 0x06219 pause 540 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x062E7 wait */
    {UW2_SPLASH_EV_BLACK_CLEAR, 0, 0, 0, 0, 0, 0, 0},   /* 0x062F5 0x51E6 to black + clear */
    {UW2_SPLASH_EV_CLEAR_SCREEN, 0, 0, 0, 0, 0, 0, 0},   /* 0x062FA 0x808 screen clear */
    {UW2_SPLASH_EV_PLANE, 5, 5, 3, 88, 48, 464, 280},   /* 0x0631F 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 0, 0, 0, 0, 0},   /* 0x0634E palette -> record 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0635C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 0, 0, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 0, 0, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 128, 312, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 0, 0, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 200, 312, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 0, 0, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 264, 312, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 0, 0, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 304, 312, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 0, 0, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 0, 0, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 0, 0, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 128, 312, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 144, 287, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 200, 312, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 216, 291, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 264, 312, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 280, 294, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 312, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 320, 296, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 0, 0, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 344, 312, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 0, 0, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 0, 0, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 144, 287, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 160, 262, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 216, 291, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 232, 269, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 280, 294, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 296, 275, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 320, 296, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 336, 280, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 344, 312, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 360, 297, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 0, 0, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 0, 0, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 160, 262, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 176, 236, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 232, 269, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 248, 247, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 296, 275, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 312, 256, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 280, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 352, 264, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 360, 297, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 376, 282, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 0, 0, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 400, 312, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 0, 0, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 176, 236, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 3, 192, 211, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 248, 247, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 3, 264, 225, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 312, 256, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 3, 328, 237, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 352, 264, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 3, 368, 248, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 376, 282, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 3, 392, 267, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 400, 312, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 3, 416, 297, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 0, 0, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 192, 211, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 208, 185, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 264, 225, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 280, 203, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 328, 237, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 344, 218, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 368, 248, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 384, 232, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 392, 267, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 408, 252, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 416, 297, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 432, 282, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 0, 0, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 80, 216, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 208, 185, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 224, 160, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 280, 203, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 296, 182, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 344, 218, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 360, 199, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 232, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 400, 216, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 408, 252, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 424, 236, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 432, 282, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 448, 267, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 80, 216, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 96, 180, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 224, 160, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 240, 134, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 296, 182, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 312, 160, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 360, 199, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 376, 180, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 400, 216, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 416, 200, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 424, 236, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 440, 221, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 448, 267, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 464, 252, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 96, 180, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 112, 143, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 240, 134, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 256, 109, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 312, 160, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 328, 138, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 376, 180, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 392, 161, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 416, 200, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 432, 184, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 440, 221, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 456, 206, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 252, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 480, 237, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 112, 143, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 128, 106, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 256, 109, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 272, 83, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 328, 138, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 344, 116, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 392, 161, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 408, 142, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 432, 184, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 448, 168, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 456, 206, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 472, 191, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 480, 237, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 496, 222, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 128, 106, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 144, 69, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 272, 83, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 288, 58, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 344, 116, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 360, 94, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 408, 142, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 424, 123, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 448, 168, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 464, 152, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 472, 191, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 488, 176, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 496, 222, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 512, 207, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 144, 69, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 160, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 288, 58, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 304, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 360, 94, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 376, 72, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 424, 123, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 440, 104, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 152, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 480, 136, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 488, 176, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 504, 160, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 512, 207, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 528, 192, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 160, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 3, 160, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 3, 304, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 376, 72, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 3, 376, 72, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 440, 104, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 3, 440, 104, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 480, 136, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 3, 480, 136, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 504, 160, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 3, 504, 160, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 528, 192, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 3, 528, 192, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 2, 0, 0, 0, 0},   /* 0x06471 palette -> record 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 160, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 160, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 304, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 376, 72, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 376, 72, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 440, 104, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 440, 104, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 480, 136, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 480, 136, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 504, 160, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 504, 160, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 528, 192, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 528, 192, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 2, 0, 0, 0, 0},   /* 0x06471 palette -> record 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 160, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 160, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 304, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 376, 72, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 376, 72, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 440, 104, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 440, 104, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 480, 136, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 480, 136, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 504, 160, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 504, 160, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 528, 192, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 528, 192, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 2, 0, 0, 0, 0},   /* 0x06471 palette -> record 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 160, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 160, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 304, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 376, 72, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 376, 72, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 440, 104, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 440, 104, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 480, 136, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 480, 136, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 504, 160, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 504, 160, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 528, 192, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 528, 192, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 2, 0, 0, 0, 0},   /* 0x06471 palette -> record 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 160, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 160, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 304, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 376, 72, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 376, 72, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 440, 104, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 440, 104, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 480, 136, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 480, 136, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 504, 160, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 504, 160, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 528, 192, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 528, 192, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 2, 0, 0, 0, 0},   /* 0x06471 palette -> record 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 160, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 160, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 304, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 376, 72, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 376, 72, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 440, 104, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 440, 104, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 480, 136, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 480, 136, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 504, 160, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 504, 160, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 528, 192, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 528, 192, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 2, 0, 0, 0, 0},   /* 0x06471 palette -> record 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 160, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 160, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 304, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 376, 72, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 376, 72, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 440, 104, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 440, 104, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 480, 136, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 480, 136, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 504, 160, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 504, 160, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 528, 192, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 528, 192, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 2, 0, 0, 0, 0},   /* 0x06471 palette -> record 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 160, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 160, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 304, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 376, 72, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 376, 72, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 440, 104, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 440, 104, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 480, 136, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 480, 136, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 504, 160, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 504, 160, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 528, 192, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 528, 192, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 2, 0, 0, 0, 0},   /* 0x06471 palette -> record 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 160, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 3, 160, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 3, 304, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 376, 72, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 3, 376, 72, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 440, 104, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 3, 440, 104, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 480, 136, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 3, 480, 136, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 504, 160, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 3, 504, 160, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 528, 192, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 4, 3, 528, 192, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 2, 0, 0, 0, 0},   /* 0x06471 palette -> record 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 160, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 160, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 304, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 376, 72, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 376, 72, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 440, 104, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 440, 104, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 480, 136, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 480, 136, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 504, 160, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 504, 160, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 528, 192, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 1, 3, 528, 192, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 2, 0, 0, 0, 0},   /* 0x06471 palette -> record 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 160, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 160, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 304, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 376, 72, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 376, 72, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 440, 104, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 440, 104, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 480, 136, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 480, 136, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 504, 160, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 504, 160, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 528, 192, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 2, 3, 528, 192, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 2, 0, 0, 0, 0},   /* 0x06471 palette -> record 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 160, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 160, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 304, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 376, 72, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 376, 72, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 440, 104, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 440, 104, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 480, 136, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 480, 136, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 504, 160, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 504, 160, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 528, 192, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 3, 3, 528, 192, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 2, 0, 0, 0, 0},   /* 0x06471 palette -> record 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06373 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 160, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 160, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 304, 32, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 376, 72, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 376, 72, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 440, 104, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 440, 104, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 480, 136, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 480, 136, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 504, 160, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 504, 160, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 528, 192, 32, 32},   /* 0x06394 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 0, 3, 528, 192, 32, 32},   /* 0x06434 0x3CE mode 3 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 2, 0, 0, 0, 0},   /* 0x06471 palette -> record 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06475 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 20, 0},   /* 0x06493 pause 20 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 160, 32, 32, 32},   /* 0x064B4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 32, 32, 32},   /* 0x064B4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 376, 72, 32, 32},   /* 0x064B4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 440, 104, 32, 32},   /* 0x064B4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 480, 136, 32, 32},   /* 0x064B4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 504, 160, 32, 32},   /* 0x064B4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 528, 192, 32, 32},   /* 0x064B4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 5, 5, 0, 88, 48, 464, 280},   /* 0x064DF 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0651A wait */
    {UW2_SPLASH_EV_OPAQUE, 5, 6, 0, 88, 48, 464, 280},   /* 0x0653E 0x5063 by planes */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 120, 0},   /* 0x06546 pause 120 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 0, 0, 0, 0, 0},   /* 0x0654F palette -> record 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x065F5 wait */
    {UW2_SPLASH_EV_OPAQUE, 5, 7, 0, 152, 64, 96, 120},   /* 0x06616 0x5063 by planes */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 1, 128, 288, 64, 320, 168},   /* 0x06651 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 1, 128, 288, 64, 320, 168},   /* 0x06651 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 1, 128, 288, 64, 320, 168},   /* 0x06651 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 1, 128, 288, 64, 320, 168},   /* 0x06651 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 1, 128, 288, 64, 320, 168},   /* 0x06651 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 1, 128, 288, 64, 320, 168},   /* 0x06651 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 1, 128, 288, 64, 320, 168},   /* 0x06651 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 1, 128, 288, 64, 320, 168},   /* 0x06651 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_BLIT, 5, 8, 0, 184, 104, 56, 24},   /* 0x0669B 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_BLIT, 5, 9, 0, 184, 104, 56, 24},   /* 0x0669B 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_BLIT, 5, 10, 0, 184, 104, 56, 24},   /* 0x0669B 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_BLIT, 5, 9, 0, 184, 104, 56, 24},   /* 0x0669B 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_BLIT, 5, 8, 0, 184, 104, 56, 24},   /* 0x0669B 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_BLIT, 5, 8, 0, 184, 104, 56, 24},   /* 0x0669B 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_BLIT, 5, 9, 0, 184, 104, 56, 24},   /* 0x0669B 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_BLIT, 5, 10, 0, 184, 104, 56, 24},   /* 0x0669B 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_BLIT, 5, 9, 0, 184, 104, 56, 24},   /* 0x0669B 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_BLIT, 5, 8, 0, 184, 104, 56, 24},   /* 0x0669B 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06628 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x066A2 wait */
};

/* scene 6 (0x066B3): 317 events */
static const uw2_splash_event scene6[] = {
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 540, 0},   /* 0x066C3 pause 540 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06732 wait */
    {UW2_SPLASH_EV_BLACK_CLEAR, 0, 0, 0, 0, 0, 0, 0},   /* 0x06740 0x51E6 to black + clear */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 60, 0},   /* 0x06748 pause 60 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 2, 0, 0, 0, 0},   /* 0x06751 palette -> record 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x067CA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 0, 0, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 1, 51, 472, 8, 96, 96},   /* 0x06865 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 472, 8, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 1, 51, 472, 32, 96, 96},   /* 0x06865 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 472, 32, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 2, 3, 464, 56, 96, 96},   /* 0x06865 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 56, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 2, 3, 448, 80, 96, 96},   /* 0x06865 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 448, 80, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 2, 19, 424, 104, 96, 96},   /* 0x06865 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 424, 104, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 2, 19, 376, 128, 96, 96},   /* 0x06865 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 376, 128, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 2, 35, 320, 144, 96, 96},   /* 0x06865 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 320, 144, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 2, 35, 248, 152, 96, 96},   /* 0x06865 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 248, 152, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 2, 35, 208, 144, 96, 96},   /* 0x06865 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 208, 144, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 2, 35, 184, 136, 96, 96},   /* 0x06865 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 184, 136, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 2, 51, 168, 120, 96, 96},   /* 0x06865 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 168, 120, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 1, 3, 168, 112, 96, 96},   /* 0x06865 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 168, 112, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 1, 19, 176, 104, 96, 96},   /* 0x06865 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 176, 104, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 1, 35, 176, 112, 96, 96},   /* 0x06865 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 176, 112, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 1, 51, 168, 120, 96, 96},   /* 0x06865 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 168, 120, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 2, 3, 160, 128, 96, 96},   /* 0x06865 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 160, 128, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 2, 19, 128, 136, 96, 96},   /* 0x06865 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 128, 136, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 2, 35, 104, 136, 96, 96},   /* 0x06865 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 104, 136, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 2, 51, 72, 112, 96, 96},   /* 0x06865 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 72, 112, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 1, 3, 56, 96, 96, 96},   /* 0x06865 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 56, 96, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 1, 3, 56, 96, 96, 96},   /* 0x06865 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 56, 96, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 1, 3, 56, 96, 96, 96},   /* 0x06865 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 56, 96, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 1, 3, 56, 96, 96, 96},   /* 0x06865 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 56, 96, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 1, 3, 56, 96, 96, 96},   /* 0x06865 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 56, 96, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 1, 3, 56, 168, 96, 96},   /* 0x06865 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x067EC pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 56, 168, 96, 96},   /* 0x06826 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 7, 1, 3, 56, 232, 96, 96},   /* 0x06865 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06892 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x068AD pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 56, 232, 96, 96},   /* 0x068CA 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 7, 0, 0, 56, 232, 96, 96},   /* 0x068EF 0x3CE mode 0 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 0, 0, 0, 0, 0},   /* 0x068FB palette -> record 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0690C wait */
    {UW2_SPLASH_EV_OPAQUE, 7, 3, 0, 88, 48, 464, 280},   /* 0x06930 0x5063 by planes */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 120, 0},   /* 0x06938 pause 120 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x069D1 wait */
    {UW2_SPLASH_EV_OPAQUE, 7, 4, 0, 184, 64, 120, 120},   /* 0x069F2 0x5063 by planes */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 3, 128, 336, 80, 272, 192},   /* 0x06A2D 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 3, 128, 336, 80, 272, 192},   /* 0x06A2D 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 3, 128, 336, 80, 272, 192},   /* 0x06A2D 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 3, 128, 336, 80, 272, 192},   /* 0x06A2D 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 3, 128, 336, 80, 272, 192},   /* 0x06A2D 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 3, 128, 336, 80, 272, 192},   /* 0x06A2D 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 3, 128, 336, 80, 272, 192},   /* 0x06A2D 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 3, 128, 336, 80, 272, 192},   /* 0x06A2D 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_BLIT, 7, 5, 0, 208, 112, 48, 16},   /* 0x06A78 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_BLIT, 7, 6, 0, 208, 112, 48, 16},   /* 0x06A78 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_BLIT, 7, 7, 0, 208, 112, 48, 16},   /* 0x06A78 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_BLIT, 7, 6, 0, 208, 112, 48, 16},   /* 0x06A78 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_BLIT, 7, 5, 0, 208, 112, 48, 16},   /* 0x06A78 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_BLIT, 7, 5, 0, 208, 112, 48, 16},   /* 0x06A78 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_BLIT, 7, 6, 0, 208, 112, 48, 16},   /* 0x06A78 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_BLIT, 7, 7, 0, 208, 112, 48, 16},   /* 0x06A78 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_BLIT, 7, 6, 0, 208, 112, 48, 16},   /* 0x06A78 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_BLIT, 7, 5, 0, 208, 112, 48, 16},   /* 0x06A78 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06A04 pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06A7F wait */
};

/* scene 7 (0x06A90): 389 events */
static const uw2_splash_event scene7[] = {
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 540, 0},   /* 0x06AA0 pause 540 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06B0F wait */
    {UW2_SPLASH_EV_BLACK_CLEAR, 0, 0, 0, 0, 0, 0, 0},   /* 0x06B1D 0x51E6 to black + clear */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 60, 0},   /* 0x06B25 pause 60 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 2, 0, 0, 0, 0},   /* 0x06B2E palette -> record 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06BA7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06BC9 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 0, 0, 56, 64},   /* 0x06C03 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 19, 240, 0, 56, 64},   /* 0x06C42 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06C6F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06BC9 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 240, 0, 56, 64},   /* 0x06C03 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 35, 240, 96, 56, 64},   /* 0x06C42 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06C6F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06BC9 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 240, 96, 56, 64},   /* 0x06C03 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 51, 240, 184, 56, 64},   /* 0x06C42 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06C6F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06BC9 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 240, 184, 56, 64},   /* 0x06C03 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 3, 240, 272, 56, 64},   /* 0x06C42 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06C6F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06BC9 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 240, 272, 56, 64},   /* 0x06C03 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 2, 19, 272, 224, 56, 64},   /* 0x06C42 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06C6F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06BC9 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 272, 224, 56, 64},   /* 0x06C03 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 2, 35, 288, 176, 56, 64},   /* 0x06C42 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06C6F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06BC9 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 288, 176, 56, 64},   /* 0x06C03 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 2, 51, 304, 144, 56, 64},   /* 0x06C42 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06C6F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06BC9 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 304, 144, 56, 64},   /* 0x06C03 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 2, 3, 328, 136, 56, 64},   /* 0x06C42 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06C6F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06BC9 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 328, 136, 56, 64},   /* 0x06C03 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 2, 19, 344, 128, 56, 64},   /* 0x06C42 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06C6F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06BC9 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 344, 128, 56, 64},   /* 0x06C03 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 2, 35, 368, 144, 56, 64},   /* 0x06C42 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06C6F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06BC9 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 368, 144, 56, 64},   /* 0x06C03 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 2, 51, 392, 176, 56, 64},   /* 0x06C42 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06C6F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06BC9 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 392, 176, 56, 64},   /* 0x06C03 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 2, 3, 400, 216, 56, 64},   /* 0x06C42 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06C6F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06BC9 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 400, 216, 56, 64},   /* 0x06C03 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 2, 19, 416, 248, 56, 64},   /* 0x06C42 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06C6F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06BC9 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 416, 248, 56, 64},   /* 0x06C03 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 2, 35, 424, 272, 56, 64},   /* 0x06C42 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06C6F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06BC9 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 424, 272, 56, 64},   /* 0x06C03 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 51, 440, 232, 56, 64},   /* 0x06C42 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06C6F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06BC9 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 440, 232, 56, 64},   /* 0x06C03 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 3, 456, 192, 56, 64},   /* 0x06C42 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06C6F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06BC9 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 456, 192, 56, 64},   /* 0x06C03 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 19, 464, 176, 56, 64},   /* 0x06C42 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06C6F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06BC9 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06C03 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 35, 464, 176, 56, 64},   /* 0x06C42 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06C6F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06BC9 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06C03 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 51, 464, 176, 56, 64},   /* 0x06C42 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06C6F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06C98 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 3, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06C98 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 19, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06C98 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 35, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06C98 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 51, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 1, 0},   /* 0x06C98 pause 1 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 3, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 1, 0},   /* 0x06C98 pause 1 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 19, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 1, 0},   /* 0x06C98 pause 1 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 35, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 1, 0},   /* 0x06C98 pause 1 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 51, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06C98 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 3, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06C98 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 19, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06C98 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 35, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x06C98 pause 3 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 51, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x06C98 pause 5 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 3, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x06C98 pause 5 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 19, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x06C98 pause 5 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 35, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x06C98 pause 5 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 51, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 7, 0},   /* 0x06C98 pause 7 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 3, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 7, 0},   /* 0x06C98 pause 7 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 19, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 7, 0},   /* 0x06C98 pause 7 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 35, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 7, 0},   /* 0x06C98 pause 7 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 51, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 9, 0},   /* 0x06C98 pause 9 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 3, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 9, 0},   /* 0x06C98 pause 9 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 19, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 9, 0},   /* 0x06C98 pause 9 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 35, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 9, 0},   /* 0x06C98 pause 9 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 51, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 11, 0},   /* 0x06C98 pause 11 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06CB4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 8, 1, 3, 464, 176, 56, 64},   /* 0x06CE0 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06CFA wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x06D15 pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 464, 176, 56, 64},   /* 0x06D32 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 8, 0, 0, 464, 176, 56, 64},   /* 0x06D57 0x3CE mode 0 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 0, 0, 0, 0, 0},   /* 0x06D63 palette -> record 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06D74 wait */
    {UW2_SPLASH_EV_OPAQUE, 8, 3, 0, 88, 48, 464, 280},   /* 0x06D98 0x5063 by planes */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 120, 0},   /* 0x06DA0 pause 120 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06E39 wait */
    {UW2_SPLASH_EV_OPAQUE, 8, 4, 0, 360, 80, 96, 120},   /* 0x06E5A 0x5063 by planes */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 4, 128, 48, 64, 320, 168},   /* 0x06E95 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 4, 128, 48, 64, 320, 168},   /* 0x06E95 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 4, 128, 48, 64, 320, 168},   /* 0x06E95 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 4, 128, 48, 64, 320, 168},   /* 0x06E95 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 4, 128, 48, 64, 320, 168},   /* 0x06E95 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 4, 128, 48, 64, 320, 168},   /* 0x06E95 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 4, 128, 48, 64, 320, 168},   /* 0x06E95 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 4, 128, 48, 64, 320, 168},   /* 0x06E95 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_BLIT, 8, 5, 0, 376, 128, 48, 16},   /* 0x06EE0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_BLIT, 8, 6, 0, 376, 128, 48, 16},   /* 0x06EE0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_BLIT, 8, 7, 0, 376, 128, 48, 16},   /* 0x06EE0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_BLIT, 8, 6, 0, 376, 128, 48, 16},   /* 0x06EE0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_BLIT, 8, 5, 0, 376, 128, 48, 16},   /* 0x06EE0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_BLIT, 8, 5, 0, 376, 128, 48, 16},   /* 0x06EE0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_BLIT, 8, 6, 0, 376, 128, 48, 16},   /* 0x06EE0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_BLIT, 8, 7, 0, 376, 128, 48, 16},   /* 0x06EE0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_BLIT, 8, 6, 0, 376, 128, 48, 16},   /* 0x06EE0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_BLIT, 8, 5, 0, 376, 128, 48, 16},   /* 0x06EE0 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x06E6C pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06EE7 wait */
};

/* scene 8 (0x06EF8): 437 events */
static const uw2_splash_event scene8[] = {
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 540, 0},   /* 0x06F08 pause 540 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x06F77 wait */
    {UW2_SPLASH_EV_BLACK_CLEAR, 0, 0, 0, 0, 0, 0, 0},   /* 0x06F85 0x51E6 to black + clear */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 60, 0},   /* 0x06F8D pause 60 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 2, 0, 0, 0, 0},   /* 0x06F96 palette -> record 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0700F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 0, 0, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 3, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 19, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 35, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 51, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 3, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 19, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 35, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 51, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 3, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 19, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 35, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 51, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 3, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 19, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 35, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 51, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 3, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 19, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 35, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 51, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 3, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 19, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 35, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 51, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07031 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x0704D 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 3, 384, 16, 136, 136},   /* 0x0708F 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x070A9 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 384, 16, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 19, 312, 8, 136, 136},   /* 0x0713F 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 312, 8, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 35, 256, 8, 136, 136},   /* 0x0713F 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 256, 8, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 51, 184, 8, 136, 136},   /* 0x0713F 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 184, 8, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 3, 120, 16, 136, 136},   /* 0x0713F 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 120, 16, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 19, 80, 32, 136, 136},   /* 0x0713F 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 80, 32, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 35, 40, 64, 136, 136},   /* 0x0713F 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 40, 64, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 51, 16, 104, 136, 136},   /* 0x0713F 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 16, 104, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 3, 8, 152, 136, 136},   /* 0x0713F 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 8, 152, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 19, 0, 192, 136, 136},   /* 0x0713F 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 0, 192, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 35, 8, 216, 136, 136},   /* 0x0713F 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 8, 216, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 51, 16, 224, 136, 136},   /* 0x0713F 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 16, 224, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 3, 32, 240, 136, 136},   /* 0x0713F 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 32, 240, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 19, 72, 232, 136, 136},   /* 0x0713F 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 72, 232, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 35, 104, 240, 136, 136},   /* 0x0713F 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 104, 240, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 51, 128, 240, 136, 136},   /* 0x0713F 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 128, 240, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 3, 136, 224, 136, 136},   /* 0x0713F 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 136, 224, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 19, 136, 208, 136, 136},   /* 0x0713F 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 136, 208, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 35, 128, 184, 136, 136},   /* 0x0713F 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 128, 184, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 51, 104, 160, 136, 136},   /* 0x0713F 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 104, 160, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 3, 88, 144, 136, 136},   /* 0x0713F 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 88, 144, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 19, 80, 136, 136, 136},   /* 0x0713F 0x28BB: source plane 1 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 80, 136, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 35, 80, 136, 136, 136},   /* 0x0713F 0x28BB: source plane 2 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 80, 136, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 2, 51, 72, 152, 136, 136},   /* 0x0713F 0x28BB: source plane 3 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 72, 152, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 3, 72, 160, 136, 136},   /* 0x0713F 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 72, 160, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 3, 72, 160, 136, 136},   /* 0x0713F 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 72, 160, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 3, 72, 160, 136, 136},   /* 0x0713F 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 72, 160, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 3, 72, 160, 136, 136},   /* 0x0713F 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 72, 160, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 3, 72, 160, 136, 136},   /* 0x0713F 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 72, 160, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 3, 72, 160, 136, 136},   /* 0x0713F 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 72, 160, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 3, 112, 200, 136, 136},   /* 0x0713F 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x070C6 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 112, 200, 136, 136},   /* 0x07100 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_PLANE, 9, 1, 3, 144, 232, 136, 136},   /* 0x0713F 0x28BB: source plane 0 -> destination 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0716C wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x07187 pause 4 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 144, 232, 136, 136},   /* 0x071A4 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 9, 0, 0, 144, 232, 136, 136},   /* 0x071C9 0x3CE mode 0 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 0, 0, 0, 0, 0},   /* 0x071D5 palette -> record 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x071E3 wait */
    {UW2_SPLASH_EV_OPAQUE, 9, 3, 0, 88, 48, 464, 296},   /* 0x07207 0x5063 by planes */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 120, 0},   /* 0x0720F pause 120 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x072A8 wait */
    {UW2_SPLASH_EV_OPAQUE, 9, 4, 0, 160, 48, 104, 128},   /* 0x072C9 0x5063 by planes */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 5, 128, 368, 64, 264, 192},   /* 0x07304 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 5, 128, 368, 64, 264, 192},   /* 0x07304 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 5, 128, 368, 64, 264, 192},   /* 0x07304 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 5, 128, 368, 64, 264, 192},   /* 0x07304 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 5, 128, 368, 64, 264, 192},   /* 0x07304 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 5, 128, 368, 64, 264, 192},   /* 0x07304 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 5, 128, 368, 64, 264, 192},   /* 0x07304 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 5, 128, 368, 64, 264, 192},   /* 0x07304 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_BLIT, 9, 5, 0, 200, 88, 48, 16},   /* 0x0734F 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_BLIT, 9, 6, 0, 200, 88, 48, 16},   /* 0x0734F 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_BLIT, 9, 7, 0, 200, 88, 48, 16},   /* 0x0734F 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_BLIT, 9, 6, 0, 200, 88, 48, 16},   /* 0x0734F 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_BLIT, 9, 5, 0, 200, 88, 48, 16},   /* 0x0734F 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_BLIT, 9, 5, 0, 200, 88, 48, 16},   /* 0x0734F 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_BLIT, 9, 6, 0, 200, 88, 48, 16},   /* 0x0734F 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_BLIT, 9, 7, 0, 200, 88, 48, 16},   /* 0x0734F 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_BLIT, 9, 6, 0, 200, 88, 48, 16},   /* 0x0734F 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_BLIT, 9, 5, 0, 200, 88, 48, 16},   /* 0x0734F 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x072DB pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07356 wait */
};

/* scene 9 (0x07367): 382 events */
static const uw2_splash_event scene9[] = {
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 540, 0},   /* 0x07377 pause 540 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07405 wait */
    {UW2_SPLASH_EV_BLACK_CLEAR, 0, 0, 0, 0, 0, 0, 0},   /* 0x07413 0x51E6 to black + clear */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 60, 0},   /* 0x0741B pause 60 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 0, 0, 0, 0, 0},   /* 0x07424 palette -> record 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07463 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 0, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 360, 176, 64, 64},   /* 0x07524 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 424, 88, 64, 64},   /* 0x0757C 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 1, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 360, 176, 64, 64},   /* 0x07524 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 424, 88, 64, 64},   /* 0x0757C 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 2, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 360, 176, 64, 64},   /* 0x07524 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 424, 88, 64, 64},   /* 0x0757C 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 3, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 360, 176, 64, 64},   /* 0x07524 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 424, 88, 64, 64},   /* 0x0757C 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 4, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 360, 176, 64, 64},   /* 0x07524 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 424, 88, 64, 64},   /* 0x0757C 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 1, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 360, 176, 64, 64},   /* 0x07524 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 424, 88, 64, 64},   /* 0x0757C 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 2, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 360, 176, 64, 64},   /* 0x07524 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 424, 88, 64, 64},   /* 0x0757C 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 3, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 360, 176, 64, 64},   /* 0x07524 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 424, 88, 64, 64},   /* 0x0757C 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 0, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 0, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 424, 88, 64, 64},   /* 0x0757C 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 1, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 1, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 424, 88, 64, 64},   /* 0x0757C 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 2, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 2, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 424, 88, 64, 64},   /* 0x0757C 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 3, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 3, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 424, 88, 64, 64},   /* 0x0757C 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 4, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 4, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 424, 88, 64, 64},   /* 0x0757C 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 1, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 1, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 424, 88, 64, 64},   /* 0x0757C 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 2, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 2, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 424, 88, 64, 64},   /* 0x0757C 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 3, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 3, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 424, 88, 64, 64},   /* 0x0757C 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 0, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 0, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 0, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 1, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 1, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 1, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 2, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 2, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 2, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 3, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 3, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 3, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 4, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 4, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 4, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 1, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 1, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 1, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 2, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 2, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 2, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 3, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 3, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 3, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 0, 0, 336, 96, 64, 64},   /* 0x074B2 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 0, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 0, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 96, 64, 64},   /* 0x074CC 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 10, 1, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 1, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 96, 64, 64},   /* 0x074CC 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 10, 2, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 2, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 96, 64, 64},   /* 0x074CC 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 10, 3, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 3, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 96, 64, 64},   /* 0x074CC 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 10, 4, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 4, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 96, 64, 64},   /* 0x074CC 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 10, 1, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 1, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 96, 64, 64},   /* 0x074CC 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 10, 2, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 2, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 96, 64, 64},   /* 0x074CC 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 10, 3, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 3, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 96, 64, 64},   /* 0x074CC 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 10, 0, 0, 360, 176, 64, 64},   /* 0x0750A 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 0, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 96, 64, 64},   /* 0x074CC 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 360, 176, 64, 64},   /* 0x07524 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 10, 1, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 96, 64, 64},   /* 0x074CC 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 360, 176, 64, 64},   /* 0x07524 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 10, 2, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 96, 64, 64},   /* 0x074CC 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 360, 176, 64, 64},   /* 0x07524 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 10, 3, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 96, 64, 64},   /* 0x074CC 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 360, 176, 64, 64},   /* 0x07524 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 10, 4, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 96, 64, 64},   /* 0x074CC 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 360, 176, 64, 64},   /* 0x07524 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 10, 1, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 96, 64, 64},   /* 0x074CC 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 360, 176, 64, 64},   /* 0x07524 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 10, 2, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 96, 64, 64},   /* 0x074CC 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 360, 176, 64, 64},   /* 0x07524 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 10, 3, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 96, 64, 64},   /* 0x074CC 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 360, 176, 64, 64},   /* 0x07524 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_BLIT, 10, 0, 0, 424, 88, 64, 64},   /* 0x07562 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x07477 pause 2 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 336, 96, 64, 64},   /* 0x074CC 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 360, 176, 64, 64},   /* 0x07524 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_CLEAR, 255, 255, 0, 424, 88, 64, 64},   /* 0x0757C 0x2A26/0x2A77 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07583 wait */
    {UW2_SPLASH_EV_OPAQUE, 10, 5, 0, 88, 48, 464, 280},   /* 0x075B0 0x5063 by planes */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 80, 0},   /* 0x075B8 pause 80 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07664 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 6, 128, 80, 176, 160, 40},   /* 0x076A6 0x273D by mask */
    {UW2_SPLASH_EV_BLIT, 10, 6, 0, 344, 120, 48, 16},   /* 0x076E6 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 6, 128, 80, 176, 160, 40},   /* 0x076A6 0x273D by mask */
    {UW2_SPLASH_EV_BLIT, 10, 7, 0, 344, 120, 48, 16},   /* 0x076E6 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 6, 128, 80, 176, 160, 40},   /* 0x076A6 0x273D by mask */
    {UW2_SPLASH_EV_BLIT, 10, 8, 0, 344, 120, 48, 16},   /* 0x076E6 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 6, 128, 80, 176, 160, 40},   /* 0x076A6 0x273D by mask */
    {UW2_SPLASH_EV_BLIT, 10, 7, 0, 344, 120, 48, 16},   /* 0x076E6 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 12, 0, 440, 112, 48, 16},   /* 0x07768 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 6, 128, 80, 176, 160, 40},   /* 0x076A6 0x273D by mask */
    {UW2_SPLASH_EV_BLIT, 10, 6, 0, 344, 120, 48, 16},   /* 0x076E6 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 10, 13, 0, 440, 112, 48, 16},   /* 0x07768 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 6, 128, 80, 176, 160, 40},   /* 0x076A6 0x273D by mask */
    {UW2_SPLASH_EV_BLIT, 10, 14, 0, 440, 112, 48, 16},   /* 0x07768 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 6, 128, 80, 176, 160, 40},   /* 0x076A6 0x273D by mask */
    {UW2_SPLASH_EV_BLIT, 10, 13, 0, 440, 112, 48, 16},   /* 0x07768 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_MASK, 15, 6, 128, 80, 176, 160, 40},   /* 0x076A6 0x273D by mask */
    {UW2_SPLASH_EV_BLIT, 10, 12, 0, 440, 112, 48, 16},   /* 0x07768 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 9, 0, 368, 192, 48, 24},   /* 0x07727 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 10, 0, 368, 192, 48, 24},   /* 0x07727 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 11, 0, 368, 192, 48, 24},   /* 0x07727 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 10, 0, 368, 192, 48, 24},   /* 0x07727 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 9, 0, 368, 192, 48, 24},   /* 0x07727 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 6, 0, 344, 120, 48, 16},   /* 0x076E6 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 7, 0, 344, 120, 48, 16},   /* 0x076E6 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 8, 0, 344, 120, 48, 16},   /* 0x076E6 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 7, 0, 344, 120, 48, 16},   /* 0x076E6 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 6, 0, 344, 120, 48, 16},   /* 0x076E6 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 12, 0, 440, 112, 48, 16},   /* 0x07768 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 13, 0, 440, 112, 48, 16},   /* 0x07768 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 14, 0, 440, 112, 48, 16},   /* 0x07768 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 13, 0, 440, 112, 48, 16},   /* 0x07768 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_BLIT, 10, 12, 0, 440, 112, 48, 16},   /* 0x07768 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 2, 0},   /* 0x0767D pause 2 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x0776F wait */
};

/* scene 10 (0x07780): 155 events */
static const uw2_splash_event scene10[] = {
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 8, 0},   /* 0x07790 pause 8 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07863 wait */
    {UW2_SPLASH_EV_BLACK_CLEAR, 0, 0, 0, 0, 0, 0, 0},   /* 0x07871 0x51E6 to black + clear */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 60, 0},   /* 0x07879 pause 60 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 3, 0, 0, 0, 0},   /* 0x07882 palette -> record 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x078C4 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x078D8 pause 4 */
    {UW2_SPLASH_EV_BLIT, 11, 0, 0, 216, 72, 72, 40},   /* 0x07917 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07949 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x078D8 pause 4 */
    {UW2_SPLASH_EV_BLIT, 11, 1, 0, 216, 72, 72, 40},   /* 0x07917 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07949 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x078D8 pause 4 */
    {UW2_SPLASH_EV_BLIT, 11, 2, 0, 216, 72, 72, 40},   /* 0x07917 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07949 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x078D8 pause 4 */
    {UW2_SPLASH_EV_BLIT, 11, 2, 0, 216, 72, 72, 40},   /* 0x07917 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07949 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x078D8 pause 4 */
    {UW2_SPLASH_EV_BLIT, 11, 2, 0, 216, 72, 72, 40},   /* 0x07917 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 11, 5, 0, 136, 200, 80, 48},   /* 0x07942 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07949 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x078D8 pause 4 */
    {UW2_SPLASH_EV_BLIT, 11, 3, 0, 216, 72, 72, 40},   /* 0x07917 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 11, 6, 0, 136, 200, 80, 48},   /* 0x07942 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07949 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x078D8 pause 4 */
    {UW2_SPLASH_EV_BLIT, 11, 4, 0, 216, 72, 72, 40},   /* 0x07917 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 11, 7, 0, 136, 200, 80, 48},   /* 0x07942 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07949 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x078D8 pause 4 */
    {UW2_SPLASH_EV_BLIT, 11, 3, 0, 216, 72, 72, 40},   /* 0x07917 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 11, 7, 0, 136, 200, 80, 48},   /* 0x07942 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07949 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x078D8 pause 4 */
    {UW2_SPLASH_EV_BLIT, 11, 2, 0, 216, 72, 72, 40},   /* 0x07917 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 11, 7, 0, 136, 200, 80, 48},   /* 0x07942 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07949 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x078D8 pause 4 */
    {UW2_SPLASH_EV_BLIT, 11, 2, 0, 216, 72, 72, 40},   /* 0x07917 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 11, 8, 0, 136, 200, 80, 48},   /* 0x07942 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07949 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x078D8 pause 4 */
    {UW2_SPLASH_EV_BLIT, 11, 1, 0, 216, 72, 72, 40},   /* 0x07917 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 11, 9, 0, 136, 200, 80, 48},   /* 0x07942 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07949 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x078D8 pause 4 */
    {UW2_SPLASH_EV_BLIT, 11, 0, 0, 216, 72, 72, 40},   /* 0x07917 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 11, 8, 0, 136, 200, 80, 48},   /* 0x07942 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07949 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x078D8 pause 4 */
    {UW2_SPLASH_EV_BLIT, 11, 0, 0, 216, 72, 72, 40},   /* 0x07917 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 11, 7, 0, 136, 200, 80, 48},   /* 0x07942 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07949 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x078D8 pause 4 */
    {UW2_SPLASH_EV_BLIT, 11, 0, 0, 216, 72, 72, 40},   /* 0x07917 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 11, 7, 0, 136, 200, 80, 48},   /* 0x07942 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07949 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x078D8 pause 4 */
    {UW2_SPLASH_EV_BLIT, 11, 0, 0, 216, 72, 72, 40},   /* 0x07917 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 11, 6, 0, 136, 200, 80, 48},   /* 0x07942 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07949 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x078D8 pause 4 */
    {UW2_SPLASH_EV_BLIT, 11, 0, 0, 216, 72, 72, 40},   /* 0x07917 0x3CE mode 0 */
    {UW2_SPLASH_EV_BLIT, 11, 5, 0, 136, 200, 80, 48},   /* 0x07942 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07949 wait */
    {UW2_SPLASH_EV_OPAQUE, 11, 10, 0, 88, 48, 464, 280},   /* 0x07973 0x5063 by planes */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_MASK, 15, 7, 128, 352, 144, 184, 64},   /* 0x079AB 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_MASK, 15, 7, 128, 352, 144, 184, 64},   /* 0x079AB 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_MASK, 15, 7, 128, 352, 144, 184, 64},   /* 0x079AB 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_MASK, 15, 7, 128, 352, 144, 184, 64},   /* 0x079AB 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_MASK, 15, 7, 128, 352, 144, 184, 64},   /* 0x079AB 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_MASK, 15, 7, 128, 352, 144, 184, 64},   /* 0x079AB 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_MASK, 15, 7, 128, 352, 144, 184, 64},   /* 0x079AB 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_MASK, 15, 7, 128, 352, 144, 184, 64},   /* 0x079AB 0x273D by mask */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 3, 0},   /* 0x07982 pause 3 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x079B2 wait */
};

/* scene 11 (0x079C2): 155 events */
static const uw2_splash_event scene11[] = {
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 60, 0},   /* 0x079CC pause 60 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07A97 wait */
    {UW2_SPLASH_EV_BLACK_CLEAR, 0, 0, 0, 0, 0, 0, 0},   /* 0x07AA5 0x51E6 to black + clear */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 60, 0},   /* 0x07AAD pause 60 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 11, 0, 0, 0, 0},   /* 0x07ABF palette -> record 11 */
    {UW2_SPLASH_EV_BLIT, 13, 0, 0, 0, 100, 640, 200},   /* 0x07AEB 0x3CE mode 0 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 1, 0, 0, 0, 0},   /* 0x07B00 palette -> record 1 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07B0E wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 60, 0},   /* 0x07B1D pause 60 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07B4E wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_BLIT, 15, 9, 0, 72, 330, 496, 24},   /* 0x07B86 0x3CE mode 0 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 12, 0, 0, 0, 0},   /* 0x07BE8 palette -> record 12 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 12, 0, 0, 0, 0},   /* 0x07BE8 palette -> record 12 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 12, 0, 0, 0, 0},   /* 0x07BE8 palette -> record 12 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 12, 0, 0, 0, 0},   /* 0x07BE8 palette -> record 12 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 12, 0, 0, 0, 0},   /* 0x07BE8 palette -> record 12 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 12, 0, 0, 0, 0},   /* 0x07BE8 palette -> record 12 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 12, 0, 0, 0, 0},   /* 0x07BE8 palette -> record 12 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 12, 0, 0, 0, 0},   /* 0x07BE8 palette -> record 12 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 12, 0, 0, 0, 0},   /* 0x07BE8 palette -> record 12 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 12, 0, 0, 0, 0},   /* 0x07BE8 palette -> record 12 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 12, 0, 0, 0, 0},   /* 0x07BE8 palette -> record 12 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 12, 0, 0, 0, 0},   /* 0x07BE8 palette -> record 12 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 12, 0, 0, 0, 0},   /* 0x07BE8 palette -> record 12 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 12, 0, 0, 0, 0},   /* 0x07BE8 palette -> record 12 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 12, 0, 0, 0, 0},   /* 0x07BE8 palette -> record 12 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 5, 0},   /* 0x07B91 pause 5 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07BD3 wait */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 12, 0, 0, 0, 0},   /* 0x07BE8 palette -> record 12 */
};

/* scene 12 (0x07BEF): 10 events */
static const uw2_splash_event scene12[] = {
    {UW2_SPLASH_EV_PALETTE, 0, 0, 11, 0, 0, 0, 0},   /* 0x07C09 palette -> record 11 */
    {UW2_SPLASH_EV_CLEAR_SCREEN, 0, 0, 0, 0, 0, 0, 0},   /* 0x07C12 0x808 screen clear */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 4, 0},   /* 0x07C1A pause 4 */
    {UW2_SPLASH_EV_BLIT, 2, 0, 0, 64, 54, 504, 256},   /* 0x07C8A 0x3CE mode 0 */
    {UW2_SPLASH_EV_WAIT, 0, 0, 0, 0, 0, 0, 0},   /* 0x07CED wait */
    {UW2_SPLASH_EV_BLIT, 2, 1, 0, 160, 350, 320, 40},   /* 0x07D0C 0x3CE mode 0 */
    {UW2_SPLASH_EV_PALETTE, 0, 0, 13, 0, 0, 0, 0},   /* 0x07D18 palette -> record 13 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 120, 0},   /* 0x07D24 pause 120 */
    {UW2_SPLASH_EV_BLIT, 2, 2, 0, 168, 310, 320, 40},   /* 0x07D58 0x3CE mode 0 */
    {UW2_SPLASH_EV_PAUSE, 0, 0, 0, 0, 0, 120, 0},   /* 0x07D69 pause 120 */
};

static const struct {
    const uw2_splash_event *ev;
    unsigned count;
} scenes[UW2_SPLASH_SCENES] = {
    { scene0, 18u },
    { scene1, 238u },
    { scene2, 191u },
    { scene3, 376u },
    { scene4, 377u },
    { scene5, 623u },
    { scene6, 317u },
    { scene7, 389u },
    { scene8, 437u },
    { scene9, 382u },
    { scene10, 155u },
    { scene11, 155u },
    { scene12, 10u },
};

const uw2_splash_event *uw2_splash_scene_events(int scene, size_t *count)
{
    if (scene < 0 || scene >= UW2_SPLASH_SCENES) {
        if (count != NULL) {
            *count = 0;
        }
        return NULL;
    }
    if (count != NULL) {
        *count = scenes[scene].count;
    }
    return scenes[scene].ev;
}

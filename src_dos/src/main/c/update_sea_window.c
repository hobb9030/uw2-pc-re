/*
 * Recovered C source: MAIN.EXE sea-window update from the fleet position
 *   update_sea_window  image 0x16438, 94 B
 *
 * Reads the fleet position from current_fleet, computes the 0x2d0-wide band,
 * sets window_x = x - 11 clamped to that band (+0x2b8 max), and sets
 * window_y = y - 11 clamped to 0..0x420.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

extern char *current_fleet;
extern int window_x;
extern int window_y;

void _fastcall update_sea_window(void)
{
    int x;
    int band;

    x = *(int *)current_fleet;
    band = (x / 0x2d0) * 0x2d0;
    window_x = x - 11;
    window_y = *((int *)current_fleet + 1) - 11;
    if (window_x < band)
        window_x = band;
    else if (window_x >= band + 0x2b8)
        window_x = band + 0x2b8;
    if (window_y < 0)
        window_y = 0;
    else if (window_y >= 0x420)
        window_y = 0x420;
}

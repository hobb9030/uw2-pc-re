/*
 * Recovered C source: MAIN.EXE panel/message helper
 *   show_panel_message  image 0x27F50, 67 B
 *
 * Sets the text bounds from x/w, positions text at y+8, draws a panel with
 * FUN_1000_707b(x, y, w, h, 0), and displays message 0x56D.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

extern void _fastcall FUN_1000_44ce(int x, int y);
extern void _fastcall FUN_1000_707b(int col, int y, int w, int h, int style);
extern void FUN_4000_3d36(int msg);
extern int text_left;
extern int text_right;

void _fastcall show_panel_message(int x, int y, int w, int h)
{
    text_right = x + w - 2;
    text_left = x + 1;
    FUN_1000_44ce(text_left, y + 8);
    FUN_1000_707b(x, y, w, h, 0);
    FUN_4000_3d36(0x56d);
}

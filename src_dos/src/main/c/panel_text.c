/*
 * Recovered C source: MAIN.EXE dialog panel text helpers
 *   print_panel_marker image 0x32151, 10 B  print the marker string at DS:0xBC98
 *   fill_panel         image 0x3215B, 29 B  fill the current panel rectangle
 *   set_panel_bounds   image 0x32178, 41 B  bounds from the panel record
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * The three functions share one module: set_panel_bounds calls fill_panel and
 * print_panel_marker with push-cs/near calls.  The panel record is reached
 * through the pointer at DS:0xBC78 (x/y/w/h at +0x10/+0x12/+0x14/+0x16).
 * Semantics cross-checked with port/uw2_dialog.c (loc_32178, loc_3215B).
 *
 * Verification: tools/ccheck.py against MAIN.EXE; all three codegen-match.
 */

extern void FUN_1000_0906(int x, int y, int w, int h, int color);
extern void _fastcall FUN_1000_41c7(char *p);
extern char *panel_record_ptr;          /* DS:0xBC78 */
extern char panel_marker_string[];      /* DS:0xBC98 */
extern int text_left, text_right;
extern void _fastcall FUN_1000_44ce(int x, int y);

void _fastcall print_panel_marker(void)
{
    FUN_1000_41c7(panel_marker_string);
}

void _fastcall fill_panel(void)
{
    char *p = panel_record_ptr;

    FUN_1000_0906(*(int *)(p + 0x10), *(int *)(p + 0x12),
                  *(int *)(p + 0x14), *(int *)(p + 0x16), 7);
}

void _fastcall set_panel_bounds(void)
{
    char *p = panel_record_ptr;

    text_left = *(int *)(p + 0x10);
    text_right = *(int *)(p + 0x14) + *(int *)(p + 0x10) - 2;
    FUN_1000_44ce(text_left, *(int *)(p + 0x12));
    fill_panel();
    print_panel_marker();
}

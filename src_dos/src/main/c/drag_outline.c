/*
 * Recovered C source: MAIN.EXE list drag outline
 *   drag_outline  image 0x14E7A, 73 B
 *
 * Reads the current list geometry record (10-byte records at DS:0x122C)
 * selected by word_c1d8 and draws the XOR outline through FUN_3000_1f14:
 *   x1 = col * 8
 *   y1 = y
 *   x2 = (v2 + col) * 8 + 0x1f
 *   y2 = (v3 << 4) + y + 0x27
 *   color = 0x0f
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

extern void FUN_1000_4cbb(void);
extern void _fastcall FUN_3000_1f14(int x1, int y1, int x2, int y2, int color);
extern void FUN_1000_4ca3(void);
extern int word_c1d8;
struct list_geom { int v0, v1, v2, v3, v4; };
extern struct list_geom list_geom_table[];

void _fastcall drag_outline(int col, int y)
{
    FUN_1000_4cbb();
    FUN_3000_1f14(col * 8, y,
                  (list_geom_table[word_c1d8].v2 + col) * 8 + 0x1f,
                  (list_geom_table[word_c1d8].v3 << 4) + y + 0x27, 0x0f);
    FUN_1000_4ca3();
}

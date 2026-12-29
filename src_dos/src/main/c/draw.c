/*
 * Recovered C source: MAIN.EXE SEG1 draw-call wrappers
 *   draw_graph_record  image 0x10456, 22 B  draws GRAPH.DAT record at (120, 32)
 *   draw_frame_pair    image 0x1048E, 21 B  two far calls with the same pointer
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Calling convention: `_fastcall`.
 * 0x58B7 is the GRAPH.DAT frame blitter (its arguments are x in AX, y in DX,
 * record in BX; the wrapper takes the record in AX and forwards it).
 *
 * Verification: tools/ccheck.py against MAIN.EXE; both codegen-match.
 */

extern void _fastcall FUN_1000_58b7(int x, int y, int record);

void _fastcall draw_graph_record(int record)
{
    FUN_1000_58b7(0x78, 0x20, record);
}

extern void _fastcall FUN_4000_21f4(char *p);
extern void _fastcall FUN_4000_240b(char *p);

void _fastcall draw_frame_pair(char *p)
{
    FUN_4000_21f4(p);
    FUN_4000_240b(p);
}

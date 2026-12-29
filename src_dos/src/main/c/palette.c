/*
 * Recovered C source: MAIN.EXE SEG1 palette slot lookup
 *   palette_slot_for_tick  image 0x193A0, 20 B
 *
 * time_tick (DS:0x737) / 12 selects one of the six palette slots in
 * palette_slot_table (DS:0xA88A: 00 01 02 02 03 00); see
 * notes/findings/palette-fade.md.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */

extern unsigned char time_tick;
extern unsigned char palette_slot_table[6];

int _fastcall palette_slot_for_tick(void)
{
    return palette_slot_table[time_tick / 12];
}

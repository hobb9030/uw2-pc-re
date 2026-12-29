/*
 * Recovered C source: MAIN.EXE long arithmetic wrappers
 *   div_gold       image 0x32925, 42 B  ptr_612[i] = gold / 10000L
 *   shift_scenario image 0x329C1, 37 B  ptr_612[i] = scenario_value >> 8
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * The compiler calls the MSC runtime helpers: long division uses __aFldiv
 * (image 0x036F2) and the 32-bit right shift uses __aFlshr (image 0x038EA,
 * added to notes/rt-match.csv).
 *
 * Verification: tools/ccheck.py against MAIN.EXE; both codegen-match.
 */

extern long gold;
extern int *ptr_612;
extern long scenario_value;
void _fastcall div_gold(unsigned char i)
{
    ptr_612[i] = gold / 10000L;
}
void _fastcall shift_scenario(unsigned char i)
{
    ptr_612[i] = (int)(scenario_value >> 8);
}

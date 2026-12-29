/*
 * Recovered C source: MAIN.EXE SEG1 date/time validity check
 *   time_invalid  image 0x1B00E, 28 B
 *
 * Returns 1 when any of the date/time bytes is 0xF0 or more:
 * cur_month (DS:0x735), cur_day (DS:0x736), time_tick (DS:0x737).
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */

extern unsigned char cur_month, cur_day, time_tick;

int _fastcall time_invalid(void)
{
    if (cur_month >= 0xf0 || cur_day >= 0xf0 || time_tick >= 0xf0)
        return 1;
    return 0;
}

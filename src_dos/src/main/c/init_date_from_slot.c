/*
 * Recovered C source: MAIN.EXE image 0x15C61, 47 B
 *   init_date_from_slot
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern int _fastcall FUN_2000_b00e(void);
extern unsigned char saved_year, saved_month, saved_day, saved_tick;
extern unsigned char cur_year, cur_month, cur_day, time_tick;
extern unsigned char byte_5ec;
int _fastcall init_date_from_slot(void)
{
    if (FUN_2000_b00e()) {
        cur_year = saved_year;
        cur_month = saved_month;
        cur_day = saved_day;
        time_tick = saved_tick;
    }
    if (byte_5ec)
        return 0;
    return 1;
}

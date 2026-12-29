/*
 * Recovered C source: MAIN.EXE SEG0 port text helpers
 *   show_text_right_4f  image 0x06EA6, 45 B  right-aligned text at x+0x4f
 *   show_year_value     image 0x06ED3, 25 B  show cur_year + 1500
 *   show_currency_table image 0x06EEC, 42 B  show current month table
 *   show_day_value      image 0x06F16, 21 B  show cur_day
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * show_year_value and show_day_value call show_text_right_4f inside the same
 * module (push cs; call near), so all four functions share one translation
 * unit.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; all four codegen-match.
 */


extern void _fastcall FUN_1000_44ce(int x, int y);
extern int FUN_1000_4977(char *fmt, ...);
extern unsigned char current_port;
extern int text_right;
extern unsigned char cur_month;
extern unsigned short table_8ed0[];
void _fastcall show_text_right_4f(int a, int b)
{
    if (current_port == 0xff) {
        text_right = 0x4f;
        FUN_1000_44ce(a, 0x10);
        FUN_1000_4977((char *)0x8f1a, b + 1);
    }
}

extern unsigned char cur_year;

void _fastcall show_year_value(void)
{
    if (current_port == 0xff)
        show_text_right_4f(0x45, cur_year + 0x5dc);
}

void _fastcall show_currency_table(void)
{
    if (current_port == 0xff) {
        FUN_1000_44ce(0x3e, 0x10);
        FUN_1000_4977((char *)0x8f24, table_8ed0[cur_month]);
    }
}

extern unsigned char cur_day;

void _fastcall show_day_value(void)
{
    if (current_port == 0xff)
        show_text_right_4f(0x42, cur_day);
}

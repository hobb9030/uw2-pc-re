/*
 * Recovered C source: MAIN.EXE image 0x1BBC1, 45 B
 *   show_port_message
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Message 0x16D with port_record(current_port) + 4, then 0x4169 / 0x7690.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern void FUN_1000_8f64(void);
extern char * _fastcall port_record(unsigned char i);
extern void FUN_4000_3d36(int id, ...);
extern int _fastcall FUN_2000_4169(void);
extern void FUN_1000_7690(void);
extern unsigned char current_port;
int _fastcall show_port_message(void)
{
    int r;
    FUN_1000_8f64();
    FUN_4000_3d36(0x16d, port_record(current_port) + 4);
    r = FUN_2000_4169();
    FUN_1000_7690();
    return r;
}

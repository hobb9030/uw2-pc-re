/*
 * Recovered C source: MAIN.EXE window-geometry wrappers around 0x756C
 *   message_window          image 0x1E872, 23 B   window (16, 160, 36, h 72, style 1)
 *   question_window         image 0x1ED89, 23 B   window (30, 288, 28, h 104, style 1)
 *   scrap_question_window   image 0x1F3D6, 23 B   window (16, 160, 36, h 128, style 1)
 *   narrow_window           image 0x1F59E, 27 B   window (col, y, 22, h 208, style 1)
 *   item_msg_window         image 0x29D6F, 22 B   window (18, 48, 28, h 96, style 0)
 *   window_31024            image 0x31024, 22 B   window (16, 160, 36, h 128, style 0)
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Calling convention: `_fastcall`; 0x756C takes col/y/w in AX/DX/BX and the
 * last two words on the stack.  MSC pushes the 4th argument before the 5th,
 * and the image pushes h first then style, so the recovered prototype order
 * is (col, y, w, h, style).  (notes/findings/port-screen.md describes the
 * geometry as (col, y, w, style, h).)
 *
 * Verification: tools/ccheck.py against MAIN.EXE; all six codegen-match.
 */

extern void _fastcall FUN_1000_756c(int col, int y, int w, int h, int style);

void _fastcall message_window(void)
{
    FUN_1000_756c(0x10, 0xa0, 0x24, 0x48, 1);
}

void _fastcall question_window(void)
{
    FUN_1000_756c(0x1e, 0x120, 0x1c, 0x68, 1);
}

void _fastcall scrap_question_window(void)
{
    FUN_1000_756c(0x10, 0xa0, 0x24, 0x80, 1);
}

void _fastcall narrow_window(int col, int y)
{
    FUN_1000_756c(col, y, 0x16, 0xd0, 1);
}

void _fastcall item_msg_window(void)
{
    FUN_1000_756c(0x12, 0x30, 0x1c, 0x60, 0);
}

void _fastcall window_31024(void)
{
    FUN_1000_756c(0x10, 0xa0, 0x24, 0x80, 0);
}


extern unsigned char weather_flags;
extern void FUN_4000_3d36(int msg);
extern void FUN_2000_4278(void);
extern void FUN_1000_7690(void);

void _fastcall use_rats(void)
{
    item_msg_window();
    if ((weather_flags & 0x10) == 0x10) {
        weather_flags &= 0xef;
        FUN_4000_3d36(0x172);
    } else {
        FUN_4000_3d36(0x173);
    }
    FUN_2000_4278();
    FUN_1000_7690();
}

void _fastcall use_scurvy(void)
{
    item_msg_window();
    if ((weather_flags & 0x20) == 0x20) {
        weather_flags &= 0xdf;
        FUN_4000_3d36(0x177);
    } else {
        FUN_4000_3d36(0x178);
    }
    FUN_2000_4278();
    FUN_1000_7690();
}


extern unsigned char hero_index;
extern char * _fastcall ship_slot(unsigned char i);
extern unsigned char * _fastcall provisions_record(unsigned char i);

int _fastcall hero_commands_ship(void)
{
    char *p = ship_slot(0);
    unsigned char i;

    for (i = 0; i < 10; i++, p += 9) {
        if (((unsigned char)p[8] & 0x30) == 0x10) {
            unsigned char *q = provisions_record(i);
            if (q[0x1b] == hero_index)
                return 1;
        }
    }
    message_window();
    FUN_4000_3d36(0xe2);
    FUN_2000_4278();
    FUN_1000_7690();
    return 0;
}

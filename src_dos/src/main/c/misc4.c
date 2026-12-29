/*
 * Recovered C source: MAIN.EXE gameplay/palette/UI helpers (session 34 batch 6)
 *   goods_category image 0x24894, 35 B  first DS:0x986[i] > goods, else 0
 *   copy_palette   image 0x097BC, 27 B  copy 48 bytes from BX to DS:0x9052
 *   adjust_shares  image 0x1F264, 51 B  +/- shares[3] with borrow/carry
 *   closed_window  image 0x1B203, 52 B  frame (28,48,20,48,0) + message 765 + face
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; all four codegen-match.
 */

extern unsigned char goods_thresholds[];
int _fastcall goods_category(unsigned char goods)
{
    int i;
    for (i = 0; i < 10; i++)
        if (goods_thresholds[i] > goods)
            return i;
    return 0;
}
void _fastcall copy_palette(char *src)
{
    char *dst = (char *)0x9052;
    int i;
    for (i = 0; i < 0x30; i++)
        *dst++ = *src++;
}
void _fastcall adjust_shares(unsigned char cell, unsigned char *p)
{
    if (cell & 1) {
        if (p[0] < 0x64) {
            p[0]++;
            if (p[1] != 0)
                p[1]--;
            else
                p[2]--;
        }
    } else {
        if (p[0] != 0) {
            p[0]--;
            p[1]++;
        }
    }
}
extern void FUN_1000_4cbb(void);
extern void _fastcall FUN_1000_756c(int col, int y, int w, int h, int style);
extern void FUN_4000_3d36(int msg);
extern void FUN_2000_4278(void);
extern void FUN_1000_7690(void);
extern void FUN_1000_4ca3(void);
void _fastcall closed_window(void)
{
    FUN_1000_4cbb();
    FUN_1000_756c(0x1c, 0x30, 0x14, 0x30, 0);
    FUN_4000_3d36(0x2fd);
    FUN_2000_4278();
    FUN_1000_7690();
    FUN_1000_4ca3();
}

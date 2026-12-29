/*
 * Recovered C source: MAIN.EXE port/UI helpers (session 34 batch 5)
 *   find_port_record   image 0x1B7C2, 58 B  find a 0x14-stride port entry by two words
 *   refresh_capacity   image 0x197E0, 48 B  call 0x5ADF for active ship slots
 *   show_hero_face     image 0x264CB, 47 B  hero record +0x29 & 0xF -> message 0x19A+
 *   building_message   image 0x27A6C, 36 B  building record +0xC > 0x50 selects message
 *   set_drive_letters  image 0x15B3C, 55 B  default drive letter into the filename list
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * MSC notes: the loop increment order in find_port_record/refresh_capacity must
 * be `p += step, i++` (not `i++, p += step`) to match the image; building_message
 * must use two if/else calls (MSC merges them into one shared call).
 *
 * Verification: tools/ccheck.py against MAIN.EXE; all five codegen-match.
 */

extern char * _fastcall port_record(unsigned char i);
extern char * _fastcall provisions_record(unsigned char i);
extern char * _fastcall ship_slot(unsigned char i);
extern int _fastcall FUN_1000_5adf(int slot);
extern char *hero_record_ptr;
extern void FUN_1000_7c8f(void);
extern void FUN_4000_3d36(int msg);
extern void FUN_2000_4278(void);
extern char *building_ptr;
extern unsigned char current_port;
extern void FUN_1000_7d57(int msg);
extern int FUN_1000_2a56(void);
extern char *filename_list[];
extern unsigned char flag_5d6, drive_letter_8d6, drive_letter_c1c;

int _fastcall find_port_record(int a, int b)
{
    char *p = port_record(0);
    int i;
    for (i = 0; i < 0x82; p += 0x14, i++) {
        if (*(int *)p == a && *(int *)(p + 2) == b)
            return i;
    }
    return -1;
}

void _fastcall refresh_capacity(void)
{
    char *p;
    int i;
    provisions_record(0);
    p = ship_slot(0);
    for (i = 0; i < 10; p += 9, i++) {
        if (((unsigned char)p[8] & 0x30) == 0x10)
            FUN_1000_5adf(i);
    }
}

void _fastcall show_hero_face(void)
{
    char *p = hero_record_ptr;
    unsigned char v = (unsigned char)(p[0x29] & 0x0f);
    FUN_1000_7c8f();
    FUN_4000_3d36(v + 0x19a);
    FUN_2000_4278();
}

void _fastcall building_message(void)
{
    if ((unsigned char)building_ptr[0xc] > 0x50)
        FUN_1000_7d57(current_port + 0x282);
    else
        FUN_1000_7d57(0x193);
    FUN_2000_4278();
}

void _fastcall set_drive_letters(void)
{
    unsigned char c;
    char **p;
    flag_5d6 = 1;
    c = FUN_1000_2a56() + 0x41;
    for (p = filename_list; *p; p++)
        **p = c;
    drive_letter_8d6 = c;
    drive_letter_c1c = c;
}

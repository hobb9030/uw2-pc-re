/*
 * Recovered C source: mixed MAIN.EXE helpers (session 34 batch 3)
 *   input_type               image 0x1303E, 27 B  mouse button -> 1, key -> 2, else 0
 *   draw_frame_pair_2        image 0x0F6FD, 21 B  same two far calls as 0x1048E
 *   set_hero_pointers        image 0x15D4E, 25 B  hero_record_ptr / current_fleet
 *   add_gold                 image 0x25C23, 45 B  gold += amount, cap 600000000, refresh
 *   show_msg_3ac             image 0x15FF4, 41 B  window 0x721A + message 0x3AC + redraw
 *   enter_game               image 0x16D25, 19 B  current_port == 0xFF ? 0x8276 : 0x8B01
 *   redraw_panel_portrait    image 0x323EA, 33 B  panel -> 0x79FE
 *   redraw_panel_sprite      image 0x3240B, 25 B  panel -> 0x7A5A
 *   show_hero_stat           image 0x2DD54, 31 B  hero[0x1B]/25 + 0x12E -> 0x8D95
 *   max_name_length          image 0x136D3, 51 B  max str_len over [list_count]
 *   print_ship_name_s        image 0x1435D, 49 B
 *   print_ship_name          image 0x14421, 42 B
 *   print_mate_name          image 0x1444B, 50 B
 *   print_mate_name_2        image 0x1452A, 50 B
 *   print_port_name          image 0x1450F, 27 B
 *   print_instance_name_14   image 0x143FD, 36 B
 *   print_goods_name         image 0x1471A, 29 B
 *   print_wood_name          image 0x14765, 29 B
 *   print_ship_type_name     image 0x14782, 29 B
 *   print_weapon_name        image 0x1479F, 29 B
 *   print_item_name          image 0x14737, 46 B
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * The source order below is the order that reproduces the image with MSC
 * 6.00A's compiler-state quirk (the mate-name helpers swap DI/SI when moved);
 * it is a free parameter, not proof of module order.
 * Strings are declared as char[] so MSC emits their addresses directly.
 * print_item_name uses if/else calls (not a ternary) so MSC merges the two
 * calls into one shared lcall with lea (46 B instead of the 44 B ternary form).
 * table_990/table_9ce/table_aa0/table_aac are arrays of near char pointers.
 * print_instance_name_14 uses the DS:0x5624 ship_table (stride 0x18).
 *
 * Session-34 batch 4 additions (same tested order):
 *   scrap_ship 0x1F484, capital_nation 0x1B08C, show_graph_22 0x1B1D2,
 *   print_number_3d 0x2B7D3, gold_action 0x2A39E, waitress_timers 0x19336,
 *   waitress_stat 0x32C8F, call_driver_15 0x32380, set_view_flag 0x21175,
 *   draw_world_hero 0x1AE18, draw_world_hero_fade 0x20CE2,
 *   lock_view_a/b/c/d 0x10F44/0x10F73/0x10FA2/0x10FD1.
 *   reset_input      0x1306F, 22 B (same file as input_type)
 *   get_command      0x13098, 71 B (switch input; same file as input_type)
 *
 * Verification: tools/ccheck.py against MAIN.EXE; all 38 codegen-match.
 */

extern int FUN_1000_4e52(void);
extern int kbd_poll(void);
char _fastcall input_type(void)
{
    if (FUN_1000_4e52())
        return 1;
    if (kbd_poll())
        return 2;
    return 0;
}

extern void _fastcall FUN_4000_21f4(char *p);
extern void _fastcall FUN_4000_240b(char *p);
void _fastcall draw_frame_pair_2(char *p)
{
    FUN_4000_21f4(p);
    FUN_4000_240b(p);
}

extern char * _fastcall hero_record(unsigned char i);
extern char * _fastcall fleet_record(unsigned char i);
extern unsigned char hero_index;
extern char *hero_record_ptr;
extern char *current_fleet;
void _fastcall set_hero_pointers(void)
{
    char *h = hero_record(hero_index);
    hero_record_ptr = h;
    current_fleet = fleet_record((unsigned char)h[0x24]);
}

extern long gold;
extern void FUN_1000_8745(void);
void _fastcall add_gold(int amount)
{
    gold += amount;
    if (gold > 600000000L)
        gold = 600000000L;
    FUN_1000_8745();
}

extern void _fastcall FUN_1000_721a(int col, int y, int w, int h, char style);
extern void FUN_4000_3d36(int msg);
extern void FUN_4000_0fce(void);
extern void FUN_1000_7690(void);
void _fastcall show_msg_3ac(void)
{
    FUN_1000_721a(0x28, 0x30, 0x28, 0x60, 1);
    FUN_4000_3d36(0x3ac);
    FUN_4000_0fce();
    FUN_1000_7690();
}

extern unsigned char current_port;
extern void FUN_1000_8276(void);
extern void FUN_1000_8b01(void);
void _fastcall enter_game(void)
{
    if (current_port == 0xff)
        FUN_1000_8276();
    else
        FUN_1000_8b01();
}

extern char *panel_record_ptr;
extern void _fastcall FUN_1000_79fe(int x, int y, int hero);
void _fastcall redraw_panel_portrait(int hero)
{
    if (panel_record_ptr != 0) {
        char *p = panel_record_ptr;
        FUN_1000_79fe(*(int *)(p + 8), *(int *)(p + 0xa), hero);
    }
}

extern void _fastcall FUN_1000_7a5a(int x, int y, char *p);
void _fastcall redraw_panel_sprite(char *p)
{
    if (panel_record_ptr != 0) {
        char *q = panel_record_ptr;
        FUN_1000_7a5a(*(int *)(q + 8), *(int *)(q + 0xa), p);
    }
}

extern void FUN_1000_8d95(int a);
extern void FUN_2000_4278(void);
void _fastcall show_hero_stat(void)
{
    char *p = hero_record_ptr;
    unsigned n = (unsigned char)p[0x1b] / 0x19;
    FUN_1000_8d95(n + 0x12e);
    FUN_2000_4278();
}

extern unsigned _fastcall str_len(char *s);
extern int list_count;
int _fastcall max_name_length(char **names)
{
    int i, best = 0;
    for (i = 0; i < list_count; i++) {
        int len = str_len(*names++);
        if (len > best)
            best = len;
    }
    return best;
}

extern void _fastcall FUN_1000_41c7(char *p);
extern char * _fastcall ship_slot(unsigned char i);
extern char * _fastcall ship_record(unsigned char i);
extern void FUN_1000_4977(char *fmt, ...);
extern char * _fastcall port_record(unsigned char i);
extern char * _fastcall hero_record(unsigned char i);
extern char * _fastcall item_record(unsigned char i);
extern char fmt_s[];
extern char fmt_s_s_a[];
extern char fmt_s_s_b[];
extern char str_c2c0[];
extern char str_space[];
extern char *table_990[];
extern char *table_9ce[];
extern char *table_aa0[];
extern char *table_aac[];
extern char ship_table[];

int _fastcall print_ship_name_s(unsigned char i)
{
    char *p = ship_slot(i);
    FUN_1000_4977((char *)fmt_s, ship_record((unsigned char)p[7]));
    return str_len(ship_record((unsigned char)p[7])) + 2;
}

int _fastcall print_ship_name(unsigned char i)
{
    char *p = ship_slot(i);
    FUN_1000_41c7(ship_record((unsigned char)p[7]));
    return str_len(ship_record((unsigned char)p[7]));
}

int _fastcall print_mate_name(unsigned char i)
{
    char *p = hero_record(i);
    FUN_1000_4977((char *)fmt_s_s_a, p, p + 9);
    return str_len(p) + str_len(p + 9) + 1;
}

int _fastcall print_mate_name_2(unsigned char i)
{
    char *p = hero_record(i);
    FUN_1000_4977((char *)fmt_s_s_b, p, p + 9);
    return str_len(p) + str_len(p + 9) + 1;
}

int _fastcall print_port_name(unsigned char i)
{
    char *p = port_record(i) + 4;
    FUN_1000_41c7(p);
    return str_len(p);
}

int _fastcall print_instance_name_14(int n)
{
    char *p = ship_table + n * 0x18;
    FUN_1000_41c7(p);
    return str_len(p);
}

int _fastcall print_goods_name(int i)
{
    FUN_1000_41c7(table_990[i]);
    return str_len(table_990[i]);
}
int _fastcall print_wood_name(int i)
{
    FUN_1000_41c7(table_aa0[i]);
    return str_len(table_aa0[i]);
}
int _fastcall print_ship_type_name(int i)
{
    FUN_1000_41c7(table_aac[i]);
    return str_len(table_aac[i]);
}
int _fastcall print_weapon_name(int i)
{
    FUN_1000_41c7(table_9ce[i]);
    return str_len(table_9ce[i]);
}

int _fastcall print_item_name(unsigned char i)
{
    char *p = item_record(i);
    if (p[0x15] & 0x10)
        FUN_1000_41c7(str_c2c0);
    else
        FUN_1000_41c7(str_space);
    FUN_1000_41c7(p);
    return str_len(p) + 1;
}

extern char * _fastcall ship_slot(unsigned char i);
extern void _fastcall FUN_1000_5b3f(unsigned char i);
void _fastcall scrap_ship(unsigned char i)
{
    char *p = ship_slot(i);
    FUN_1000_5b3f(i);
    p[8] = 0x10;
}

extern char * _fastcall country_record(unsigned char i);
extern unsigned char current_port;
int _fastcall capital_nation(void)
{
    unsigned char i;
    for (i = 0; i < 6; i++) {
        if ((unsigned char)country_record(i)[0xa] == current_port)
            return i | 0x8000;
    }
    return 0;
}

extern void _fastcall FUN_1000_58b7(int x, int y, int rec);
extern void _fastcall FUN_1000_41c7(char *p);
extern int text_left, text_right;
extern char str_a9f0[];
void _fastcall show_graph_22(void)
{
    FUN_1000_58b7(0x68, 0x88, 0x16);
    FUN_1000_41c7(str_a9f0);
    text_left = 0x0e;
    text_right = 0x3a;
}

extern void _fastcall FUN_1000_44ce(int x, int y);
extern void FUN_1000_4977(char *fmt, ...);
extern char fmt_b792[];
void _fastcall print_number_3d(unsigned char n)
{
    text_left = 0x1e;
    text_right = 0x39;
    FUN_1000_44ce(0x2b, 0xa8);
    FUN_1000_4977(fmt_b792, n);
}

extern long gold;
extern void FUN_1000_8d95(int a);
extern void FUN_2000_4278(void);
extern int FUN_2000_2f9c(void);
int _fastcall gold_action(void)
{
    if (gold == 0) {
        FUN_1000_8d95(0xec);
        FUN_2000_4278();
        return 0;
    }
    if (FUN_2000_2f9c() == 0x14) {
        FUN_1000_8d95(0xed);
        FUN_2000_4278();
        return 0;
    }
    return 1;
}

extern char * _fastcall waitress_record(unsigned char i);
void _fastcall waitress_timers(void)
{
    char *p = waitress_record(0);
    int i;
    for (i = 0; i < 0x1e; i++, p += 0x10) {
        if ((unsigned char)p[0xe] != 0xff && (unsigned char)p[0xe] != 0)
            p[0xe]--;
    }
}

extern unsigned _fastcall min(unsigned a, unsigned b);
void _fastcall waitress_stat(unsigned char slot, unsigned char delta)
{
    char *p = waitress_record(slot);
    p[0xc] = min((unsigned char)p[0xc] + delta, 0x64);
}

extern void _fastcall FUN_1000_952e(unsigned char a);
extern void _fastcall FUN_1000_95a9(unsigned char a);
void _fastcall call_driver_15(unsigned char a)
{
    FUN_1000_952e(a);
    if (a == 0x15)
        FUN_1000_95a9(0);
}

extern unsigned char flags_1189;
extern char *current_fleet;
extern void _fastcall FUN_1000_94b0(int a);
void _fastcall set_view_flag(int a)
{
    flags_1189 &= 0x5f;
    current_fleet[0x1a] = a;
    FUN_1000_94b0(a);
}

extern void FUN_1000_20d3(void);
extern void FUN_1000_1f7c(int a, int b, int c, int d);
extern void _fastcall FUN_1000_5e1d(int x, int y, int dir);
extern void FUN_1000_98a7(void);
extern void FUN_1000_3fee(void);
extern unsigned char byte_8f10;
extern int world_handle_off, word_c1fa, map_handle_off, view_offset_x, view_offset_y;
void _fastcall draw_world_hero(void)
{
    FUN_1000_20d3();
    FUN_1000_1f7c(map_handle_off, word_c1fa, world_handle_off, byte_8f10);
    FUN_1000_5e1d(view_offset_x, view_offset_y, 2);
}
void _fastcall draw_world_hero_fade(void)
{
    FUN_1000_20d3();
    FUN_1000_1f7c(map_handle_off, word_c1fa, world_handle_off, byte_8f10);
    FUN_1000_98a7();
    FUN_1000_3fee();
}

extern int _fastcall FUN_4000_642f(int handle);
extern void FUN_1000_229a(char *p, char *q, char *r, char *s, int a, int b);
extern int handle_a490, handle_a492, handle_a494, handle_a496;
void _fastcall lock_view_a(void)
{
    char *p = (char *)FUN_4000_642f(handle_a490);
    char *p1 = p + 0x2a3;
    char *p2 = p1 + 0x2a3;
    char *p3 = p2 + 0x2a3;
    FUN_1000_229a(p, p1, p2, p3, 0x5a, 0x78);
}
void _fastcall lock_view_b(void)
{
    char *p = (char *)FUN_4000_642f(handle_a492);
    char *p1 = p + 0x18c;
    char *p2 = p1 + 0x18c;
    char *p3 = p2 + 0x18c;
    FUN_1000_229a(p, p1, p2, p3, 0x48, 0x58);
}
void _fastcall lock_view_c(void)
{
    char *p = (char *)FUN_4000_642f(handle_a494);
    char *p1 = p + 0x18c;
    char *p2 = p1 + 0x18c;
    char *p3 = p2 + 0x18c;
    FUN_1000_229a(p, p1, p2, p3, 0x48, 0x58);
}
void _fastcall lock_view_d(void)
{
    char *p = (char *)FUN_4000_642f(handle_a496);
    char *p1 = p + 0x18c;
    char *p2 = p1 + 0x18c;
    char *p3 = p2 + 0x18c;
    FUN_1000_229a(p, p1, p2, p3, 0x48, 0x58);
}


extern void kbd_flush_buffer(void);

void _fastcall reset_input(void)
{
    while (input_type() != 0)
        kbd_flush_buffer();
}


extern int mouse_input_flag;
extern unsigned char _fastcall mouse_status(void);
extern char kbd_get_key(void);

/* The switch expression is zero-extended: target uses sub ah,ah, not cwde. */
char _fastcall get_command(void)
{
    unsigned char c;

    switch ((unsigned char)input_type()) {
    case 1:
        mouse_input_flag = 1;
        c = mouse_status();
        if (c == 0x81)
            return 0x0d;
        if (c == 0x82)
            return 0x1b;
        break;
    case 2:
        mouse_input_flag = 0;
        return kbd_get_key();
    }
    return 0;
}

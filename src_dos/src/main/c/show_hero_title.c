/*
 * Recovered C source: MAIN.EXE hero title message
 *   show_hero_title  image 0x2A71E, 64 B
 *
 * Calls port_record(current_port) (result unused in the target), then passes
 * ptr_c1fc[0x14] to FUN_1000_7b81.  It displays message 0x431 with the
 * 9-byte-record table entry selected by fame_record(hero_index)[0xD] and the
 * hero record string at hero_record_ptr + 9, then calls FUN_2000_4278.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

extern char * _fastcall port_record(unsigned char i);
extern char * _fastcall fame_record(unsigned char i);
extern void _fastcall FUN_1000_7b81(int v);
extern void FUN_1000_7cc9(int n, ...);
extern void FUN_2000_4278(void);
extern unsigned char current_port;
extern unsigned char hero_index;
extern unsigned char *hero_record_ptr;
extern char *ptr_c1fc;
extern char table_c710[];

void _fastcall show_hero_title(void)
{
    port_record(current_port);
    FUN_1000_7b81(*(int *)(ptr_c1fc + 0x14));
    FUN_1000_7cc9(0x431,
                  table_c710 + 9 * ((unsigned char *)fame_record(hero_index))[0x0d],
                  hero_record_ptr + 9);
    FUN_2000_4278();
}

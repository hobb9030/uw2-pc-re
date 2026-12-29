/*
 * Recovered C source: MAIN.EXE list-window screen save
 *   save_list_window  image 0x138BA, 44 B
 *
 * Reads the 12-byte list-state record selected by list_index (DS:0xA55E)
 * from the array at DS:0xA560 and calls the screen-save helper 0x4E98 with
 * (first_field / 8, second_field, 18 columns, 56 rows).
 *
 * Data symbols:
 *   list_index  DS:0xA55E
 *   list_count  DS:0xA560  start of the 12-byte list-state records
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

struct list_state { int count; int second; int third; int fourth; int fifth; int sixth; };

extern int list_index;
extern struct list_state list_count[];
extern void _fastcall FUN_1000_4e98(int a, int b, int c, int d);

void _fastcall save_list_window(void)
{
    FUN_1000_4e98(list_count[list_index].count / 8,
                  list_count[list_index].second, 0x12, 0x38);
}

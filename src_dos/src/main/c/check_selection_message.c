/*
 * Recovered C source: MAIN.EXE selection check/message helper
 *   check_selection_message  image 0x27073, 68 B
 *
 * Calls FUN_2000_2d2c; when it returns 0 or index_array[0] is 0xFF, selects
 * message 0x26/0x27 according to byte_b4d8, displays it through
 * FUN_4000_3d36, then calls FUN_2000_4278 and FUN_1000_7690 and returns 0.
 * Otherwise it returns the original value.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

extern int _fastcall FUN_2000_2d2c(void);
extern void FUN_1000_7b36(void);
extern void FUN_1000_8f64(void);
extern void FUN_4000_3d36(int msg);
extern void FUN_2000_4278(void);
extern void FUN_1000_7690(void);
extern unsigned short index_array[];
extern unsigned char byte_b4d8;

int _fastcall check_selection_message(void)
{
    int r;

    r = FUN_2000_2d2c();
    if (r == 0 || index_array[0] == 0xff) {
        if (byte_b4d8 >= 0x32) {
            FUN_1000_7b36();
            FUN_4000_3d36(0x26);
        } else {
            FUN_1000_8f64();
            FUN_4000_3d36(0x27);
        }
        FUN_2000_4278();
        FUN_1000_7690();
        r = 0;
    }
    return r;
}

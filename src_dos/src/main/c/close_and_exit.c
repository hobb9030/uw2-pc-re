/*
 * Recovered C source: MAIN.EXE close all handles and exit
 *   close_and_exit  image 0x11016, 15 B
 *
 * Closes the five resource handles (same helper as close_handles at
 * 0x15BAC) and terminates through the runtime _exit at image 0x3501.
 * The close call is a far call in the image (the linker's 90 0E E8 form).
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

extern void _fastcall close_handles(void);
extern void FUN_1000_3501(int status);

void _fastcall close_and_exit(void)
{
    close_handles();
    FUN_1000_3501(0);
}

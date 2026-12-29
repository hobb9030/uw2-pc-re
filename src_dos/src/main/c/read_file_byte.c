/*
 * Recovered C source: MAIN.EXE buffered file byte reader
 *   read_file_byte  image 0x35827, 61 B
 *
 * Reads one byte through the 0x400-byte buffer held in DS:0xC0BA.  The first
 * read fills the buffer with FUN_1000_0044(handle DS:0xC0BE, buffer, 0x400);
 * word_c0bc (DS:0xC0BC) is the remaining count and word_c0c4 the current
 * pointer.  A read failure returns -1.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

extern int FUN_1000_0044(int handle, unsigned char *buf, int count);
extern unsigned char *word_c0ba;
extern int word_c0bc;
extern int word_c0be;
extern unsigned char *word_c0c4;

int _fastcall read_file_byte(void)
{
    if (word_c0bc == 0) {
        word_c0bc = FUN_1000_0044(word_c0be, word_c0ba, 0x400);
        if (word_c0bc <= 0)
            return -1;
        word_c0c4 = word_c0ba;
    }
    word_c0bc--;
    return *word_c0c4++;
}

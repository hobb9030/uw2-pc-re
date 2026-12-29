/*
 * Recovered C source: MAIN.EXE image 0x2AAEF, 77 B
 *   count_ports_by_terrain
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern unsigned char * _fastcall FUN_1000_59ee(unsigned char port);
extern unsigned char current_port;
unsigned char _fastcall count_ports_by_terrain(void)
{
    unsigned char *p;
    unsigned char *q;
    unsigned char target;
    unsigned char count;
    unsigned char i;
    p = FUN_1000_59ee(current_port);
    target = p[0x13] & 7;
    q = FUN_1000_59ee(0);
    i = 0;
    count = 0;
    while (i < 0x64) {
        if ((q[0x13] & 7) == target)
            count++;
        q += 0x14;
        i++;
    }
    return count;
}

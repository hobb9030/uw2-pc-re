/*
 * Recovered C source: MAIN.EXE image 0x27D32, 64 B
 *   find_port_record2
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern unsigned char * _fastcall FUN_1000_5972(unsigned char port);
extern unsigned char *hero_record_ptr;
extern unsigned char current_port;
unsigned char * _fastcall find_port_record2(void)
{
    unsigned char *p;
    int i;
    if (hero_record_ptr[0x29] & 0x10)
        return 0;
    p = FUN_1000_5972(0);
    for (i = 0; i < 30; i++, p += 0x10) {
        if (p[0x0b] == current_port && (p[0x0f] & 8) && (p[0x0f] & 0x40))
            return p;
    }
    return 0;
}

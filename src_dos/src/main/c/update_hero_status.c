/*
 * Recovered C source: MAIN.EXE image 0x1A3D0, 78 B
 *   update_hero_status
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern unsigned char * _fastcall FUN_1000_5952(unsigned char slot);
extern int _fastcall FUN_1000_4b98(int range);
void _fastcall update_hero_status(unsigned char *p)
{
    unsigned char *q;
    p[0x29] &= 0xfe;
    q = FUN_1000_5952(p[0x2a]);
    q[0x26] = 0;
    q[0x24] = 0xff;
    if ((q[0x13] & 0xc0) == 0 && FUN_1000_4b98(10) != 0)
        q[0x25] = (unsigned char)FUN_1000_4b98(0x2a);
    else {
        q[0x25] = 0xff;
        q[0x29] &= 0xdf;
    }
    p[0x2a] = 0xff;
}

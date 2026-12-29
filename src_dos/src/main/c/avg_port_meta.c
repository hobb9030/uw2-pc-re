/*
 * Recovered C source: MAIN.EXE image 0x1B0C0, 36 B
 *   avg_port_meta
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Average of the ten bytes at portmeta_ptr + 0x0E..0x17.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern unsigned char *portmeta_ptr;
int _fastcall avg_port_meta(void)
{
    int sum;
    int i;
    i = 0;
    sum = 0;
    while (i < 10) {
        sum += portmeta_ptr[i + 0xe];
        i++;
    }
    return sum / 10;
}

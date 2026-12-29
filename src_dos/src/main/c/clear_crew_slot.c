/*
 * Recovered C source: MAIN.EXE image 0x28DC3, 78 B
 *   clear_crew_slot
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */


extern unsigned char * _fastcall FUN_1000_5952(unsigned char slot);
extern unsigned char current_port;
extern unsigned char crew_ids[30];
extern unsigned char crew_salary[30];
void _fastcall clear_crew_slot(unsigned char id)
{
    unsigned char i;
    unsigned char *q;
    for (i = 0; i < 30; i++) {
        if (crew_ids[i] == id) {
            crew_ids[i] = 0xff;
            crew_salary[i] = 0;
            break;
        }
    }
    q = FUN_1000_5952(id);
    q[0x26] = 0;
    q[0x24] = 0xff;
    q[0x25] = current_port;
}

/*
 * Recovered C source: MAIN.EXE add a crew member
 *   add_crew_member  image 0x32C39, 86 B
 *
 * Finds the first free (0xff) entry in crew_ids[30], stores id there, gets
 * the record through FUN_1000_5952(id), sets +0x26 to 6, and copies fields
 * +0x24/+0x25 from hero_record_ptr.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

extern unsigned char * _fastcall FUN_1000_5952(unsigned char slot);
extern unsigned char crew_ids[30];
extern unsigned char *hero_record_ptr;

void _fastcall add_crew_member(unsigned char id)
{
    unsigned char i;
    unsigned char *q;

    for (i = 0; i < 0x1e; i++) {
        if (crew_ids[i] == 0xff) {
            crew_ids[i] = id;
            break;
        }
    }
    q = FUN_1000_5952(id);
    q[0x26] = 6;
    q[0x24] = hero_record_ptr[0x24];
    q[0x25] = hero_record_ptr[0x25];
}

/*
 * Recovered C source: MAIN.EXE initialization of active discovery/item records
 *   init_active_records  image 0x163A2, 150 B
 *
 * Marks all 98 discovery records (7-byte stride) with bit 0x80, clears 50
 * randomly chosen ones, then copies 10 randomly chosen records with
 * byte +4 < 0x5A into ten 0x16-byte item records starting at index 0x50.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

extern char * _fastcall discovery_record(unsigned char i);
extern char * _fastcall item_record(unsigned char i);
extern int _fastcall rand_range(int range);

void _fastcall init_active_records(void)
{
    unsigned char count;
    unsigned char rnd;
    unsigned char *p;
    unsigned char *q;

    p = (unsigned char *)discovery_record(0);
    count = 0;
    while (count < 0x62) {
        p[6] |= 0x80;
        count++;
        p += 7;
    }
    count = 0;
    while (count < 0x32) {
        p = (unsigned char *)discovery_record(rand_range(0x62));
        if (p[6] & 0x80) {
            p[6] &= 0x7f;
            count++;
        }
    }
    q = (unsigned char *)item_record(0x50);
    count = 0;
    while (count < 0x0a) {
        rnd = rand_range(0x62);
        p = (unsigned char *)discovery_record(rnd);
        if (p[6] & 0x80) {
            if (p[4] < 0x5a) {
                p[4] = count + 0x5a;
                q[0x14] = rnd;
                count++;
                q += 0x16;
            }
        }
    }
}

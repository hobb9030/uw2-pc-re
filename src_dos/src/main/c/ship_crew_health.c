/*
 * Recovered C source: MAIN.EXE ship crew health/attrition pair
 *   damage_ship_crew   image 0x18B8E, 64 B
 *   decay_ship_health  image 0x18D30, 46 B
 *
 * damage_ship_crew reduces the crew count in ship_slot(i) by a percentage
 * derived from the provisions record's health byte (+0x1C):
 *     d = (0x14 - health) * crew / 0x64 + 1;
 *     crew -= min(crew, d);
 * decay_ship_health first lowers the health byte by min(0x10, health) and,
 * when it is below 0x14, calls damage_ship_crew(i) with a near call.
 *
 * The index parameter is a word (int), not a byte: the target saves the whole
 * AX into [bp-2] and reloads AX for the near call.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

extern char * _fastcall provisions_record(unsigned char i);
extern char * _fastcall ship_slot(unsigned char i);
extern unsigned _fastcall min(unsigned a, unsigned b);

void _fastcall damage_ship_crew(int i)
{
    unsigned char *p;
    int *q;
    int d;

    p = (unsigned char *)provisions_record(i);
    q = (int *)ship_slot(i);
    d = (0x14 - p[0x1c]) * *q / 0x64 + 1;
    *q -= min(*q, d);
}

void _fastcall decay_ship_health(int i)
{
    unsigned char *p;

    p = (unsigned char *)provisions_record(i);
    p[0x1c] -= min(0x10, p[0x1c]);
    if (p[0x1c] < 0x14)
        damage_ship_crew(i);
}

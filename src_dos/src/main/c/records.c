/*
 * Recovered C source: MAIN.EXE SEG0 data-table record accessors
 *   country_record     image 0x05938, 10 B   DS:0x12FE stride 0x20
 *   fame_record        image 0x05942, 16 B   DS:0x13DE stride 0x0E
 *   hero_record        image 0x05952, 16 B   DS:0x143A stride 0x2A
 *   npc_record         image 0x05962, 16 B   DS:0x27EA stride 0x18
 *   waitress_record    image 0x05972, 10 B   DS:0x29CA stride 0x10
 *   fleet_record       image 0x0597C, 16 B   DS:0x2C08 stride 0x85
 *   provisions_record  image 0x0598C, 16 B   DS:0x5066 stride 0x1E
 *   record_5516        image 0x0599C, 16 B   DS:0x5516 stride 0x09
 *   ship_slot          image 0x059AC, 34 B   fleet+0x2B (i<10) or DS:0x54BC
 *   ship_record        image 0x059CE, 16 B   DS:0x5624 stride 0x18
 *   shiptype_record    image 0x059DE, 16 B   DS:0x5C3C stride 0x0C
 *   port_record        image 0x059EE, 16 B   DS:0x5D68 stride 0x14
 *   portmeta_record    image 0x059FE, 16 B   DS:0x6790 stride 0x25
 *   market_record      image 0x05A0E, 10 B   DS:0x7604 stride 0x80
 *   warehouse_record   image 0x05A18, 10 B   DS:0x7C84 stride 0x08
 *   discovery_record   image 0x05A22, 16 B   DS:0x7C9C stride 0x07
 *   item_record        image 0x05A32, 16 B   DS:0x7F58 stride 0x16
 *   cargo              image 0x05A8A, 85 B   water/10+food/10+wood+cannonballs+goods
 *   capacity           image 0x05ADF, 38 B   cargo(slot)+byte[slot+6]+word[slot]
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Calling convention: `_fastcall` — the index arrives in AL (unsigned char),
 * the result returns in AX (near pointer); OMF publics are `@name`.
 * Strides that are powers of two compile to `shl ax,cl`; the others to
 * `mov al,stride; mul byte ptr [bp-2]` with a small frame.
 *
 * The table symbols are declared only as `extern char[]`; the linker-visible
 * base offsets are the DS addresses above, verified by ccheck as data fixups.
 * Semantics of the bases are documented in notes/findings/port-screen.md
 * (records, ships, ports, items) and notes/findings/new-game.md §14.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; all 19 functions are
 * codegen-match including their data fixups.
 */

extern char country_table[];            /* DS:0x12FE, 32-byte nation records */
extern char fame_table[];               /* DS:0x13DE, 14-byte fame records */
extern char hero_table[];               /* DS:0x143A, 42-byte hero records */
extern char npc_table[];                /* DS:0x27EA, 24-byte special NPCs */
extern char waitress_table[];           /* DS:0x29CA, 16-byte waitress records */
extern char fleet_table[];              /* DS:0x2C08, 0x85-byte fleets */
extern char provisions_table[];         /* DS:0x5066, 30-byte ship provisions */
extern char table_5516[];               /* DS:0x5516, 9-byte records */
extern char table_54bc[];               /* DS:0x54BC, 9-byte ship slots */
extern char ship_table[];               /* DS:0x5624, 24-byte ship instances */
extern char shiptype_table[];           /* DS:0x5C3C, 12-byte ship types */
extern char port_table[];               /* DS:0x5D68, 20-byte port names */
extern char portmeta_table[];           /* DS:0x6790, 37-byte port metadata */
extern char market_table[];             /* DS:0x7604, 128-byte market records */
extern char warehouse_table[];          /* DS:0x7C84, 8-byte used-goods records */
extern char discovery_table[];          /* DS:0x7C9C, 7-byte discovery records */
extern char item_table[];               /* DS:0x7F58, 22-byte item records */

extern char *current_fleet;             /* DS:0xC76E, active fleet pointer */

char * _fastcall country_record(unsigned char i)
{
    return country_table + i * 0x20;
}

char * _fastcall fame_record(unsigned char i)
{
    return fame_table + i * 0x0e;
}

char * _fastcall hero_record(unsigned char i)
{
    return hero_table + i * 0x2a;
}

char * _fastcall npc_record(unsigned char i)
{
    return npc_table + i * 0x18;
}

char * _fastcall waitress_record(unsigned char i)
{
    return waitress_table + i * 0x10;
}

char * _fastcall fleet_record(unsigned char i)
{
    return fleet_table + i * 0x85;
}

char * _fastcall provisions_record(unsigned char i)
{
    return provisions_table + i * 0x1e;
}

char * _fastcall record_5516(unsigned char i)
{
    return table_5516 + i * 9;
}

char * _fastcall ship_slot(unsigned char i)
{
    if (i < 10)
        return current_fleet + i * 9 + 0x2b;
    return table_54bc + i * 9;
}

char * _fastcall ship_record(unsigned char i)
{
    return ship_table + i * 0x18;
}

char * _fastcall shiptype_record(unsigned char i)
{
    return shiptype_table + i * 0x0c;
}

char * _fastcall port_record(unsigned char i)
{
    return port_table + i * 0x14;
}

char * _fastcall portmeta_record(unsigned char i)
{
    return portmeta_table + i * 0x25;
}

char * _fastcall market_record(unsigned char i)
{
    return market_table + i * 0x80;
}

char * _fastcall warehouse_record(unsigned char i)
{
    return warehouse_table + i * 8;
}

char * _fastcall discovery_record(unsigned char i)
{
    return discovery_table + i * 7;
}

char * _fastcall item_record(unsigned char i)
{
    return item_table + i * 0x16;
}


int _fastcall cargo(unsigned char slot)
{
    char *p = provisions_record(slot);
    int sum;
    unsigned char i;

    ship_slot(slot);
    sum = *(int *)(p + 2) / 10 + *(int *)(p + 4) + *(int *)(p + 6) + *(int *)p / 10;
    for (i = 0; i < 5; i++) {
        if ((unsigned char)p[0x16 + i] != 0xff)
            sum += *(int *)(p + 0xc + 2 * i);
    }
    return sum;
}

int _fastcall capacity(unsigned char slot)
{
    char *p = ship_slot(slot);
    int c = cargo(slot);

    c += (unsigned char)p[6];
    return c + *(int *)p;
}

/*
 * Recovered C source: hero name/surname buffer copies
 *   copy_hero_to_buffer  image 0x1601D, 42 B
 *   copy_buffer_to_hero  image 0x16047, 44 B
 *
 * Data symbols:
 *   name_buffer_far  DS:0x8CE (far pointer to the 26-byte interleaved buffer)
 *   hero_record_ptr  DS:0xC70E (near pointer to the hero record)
 *
 * The hero name and surname are at hero record offsets 0 and 9; 13 pairs
 * are copied between the record and the far buffer.
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; both codegen-match.
 */

extern unsigned char far *name_buffer_far;
extern unsigned char *hero_record_ptr;

void _fastcall copy_hero_to_buffer(void)
{
    int i;
    unsigned char far *p = name_buffer_far;
    for (i = 0; i < 13; i++) {
        *p++ = hero_record_ptr[i];
        *p++ = hero_record_ptr[i + 9];
    }
}

void _fastcall copy_buffer_to_hero(void)
{
    int i;
    unsigned char far *p = name_buffer_far;
    for (i = 0; i < 13; i++) {
        hero_record_ptr[i] = *p++;
        hero_record_ptr[i + 9] = *p++;
    }
}

/*
 * Recovered C source: hit test and Tax Free Permit check (session 34 batch 9)
 *   in_rect         image 0x0BD45, 49 B   hit rectangle 13 x 12
 *   tax_free_permit image 0x248B7, 44 B   item 0x23 + type in DS:0x2BE9
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; both codegen-match.
 */

extern unsigned char hit_x, hit_y;
extern unsigned char *ptr_c1e6;
extern unsigned char item_ids[];

int _fastcall in_rect(int x, int y)
{
    if (x >= hit_x && x < hit_x + 0xd && y >= hit_y && y < hit_y + 0xc)
        return 1;
    return 0;
}

int _fastcall tax_free_permit(void)
{
    int t;
    int i;
    t = ptr_c1e6[0x13] & 7;
    if (t >= 6)
        return 0;
    for (i = 0; i < 0x14; i++)
        if ((unsigned char)(item_ids[i] - t) == 0x23)
            return 1;
    return 0;
}

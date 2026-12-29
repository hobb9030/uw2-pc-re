/*
 * Recovered C source: MAIN.EXE VM source operand (forms 0..3)
 *   source_operand  image 0x3308B, 108 B
 *
 * form 0: p = &ptr_612[(unsigned char)var]
 * form 1: p = (int *)ptr_612[(unsigned char)var]
 * form 2: *p = (ptr_610[var >> 3] & (1 << (var & 7))) ? -1 : 0
 * form 3: *p = (unsigned char)var
 * Returns p.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

extern int *ptr_612;
extern unsigned char *ptr_610;

int * _fastcall source_operand(unsigned char form, unsigned char var, int *p)
{
    switch (form) {
    case 0:
        p = ptr_612 + (unsigned char)var;
        break;
    case 1:
        p = (int *)ptr_612[(unsigned char)var];
        break;
    case 2:
        *p = (ptr_610[var >> 3] & (1 << (var & 7))) ? -1 : 0;
        break;
    case 3:
        *p = (unsigned char)var;
        break;
    }
    return p;
}

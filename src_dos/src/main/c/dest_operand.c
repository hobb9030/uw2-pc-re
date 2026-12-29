/*
 * Recovered C source: MAIN.EXE VM destination operand (forms 0..2)
 *   dest_operand  image 0x330F7, 71 B
 *
 * form 0: p = &ptr_612[(unsigned char)var]
 * form 1: p = (int *)ptr_612[(unsigned char)var]
 * form 2: *p = 1 << (var & 7)
 * Returns p.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; pending.
 */

extern int *ptr_612;

int * _fastcall dest_operand(unsigned char form, unsigned char var, int *p)
{
    switch (form) {
    case 0:
        p = ptr_612 + (unsigned char)var;
        break;
    case 1:
        p = (int *)ptr_612[(unsigned char)var];
        break;
    case 2:
        *p = 1 << (var & 7);
        break;
    }
    return p;
}

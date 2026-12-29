/*
 * Recovered C source: linked-list value sum
 *   sum_node_values  image 0x0F307, 36 B
 *   set_node_field   image 0x0F3DC, 52 B  set node[0x0A] from a record byte
 *
 * Node layout used by the image:
 *   +0x02 child pointer, +0x08 next pointer, +0x0D flags (0x80 = abort)
 *   child +0x03 byte value
 *
 * The argument is a pointer to the head pointer.  A set 0x80 flag on the
 * head node returns 0; otherwise the child[3] bytes are summed over the
 * whole list.
 *
 * set_node_field takes a two-word structure (head at +0, record pointer at
 * +4); the value is ((5 * record[0x1A]) / 7) % 6 and is stored in node[0x0A].
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */

int _fastcall sum_node_values(unsigned char **head)
{
    unsigned char *p;
    unsigned char *q;
    int sum;

    p = *head;
    sum = 0;
    if (p[0x0d] & 0x80)
        return 0;
    while (p) {
        q = *(unsigned char **)(p + 2);
        sum += q[3];
        p = *(unsigned char **)(p + 8);
    }
    return sum;
}

void _fastcall set_node_field(unsigned char *t)
{
    unsigned char *p;
    unsigned char *r;
    unsigned char v;

    r = *(unsigned char **)(t + 4);
    v = (5 * r[0x1a]) / 7 % 6;
    p = *(unsigned char **)t;
    while (p) {
        p[0x0a] = v;
        p = *(unsigned char **)(p + 8);
    }
}

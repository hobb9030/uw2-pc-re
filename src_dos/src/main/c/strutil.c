/*
 * Recovered C source: MAIN.EXE SEG0 string/memory helpers
 *   str_cmp   image 0x049BE, 34 B  (string compare)
 *   mem_set   image 0x04A0E, 31 B  (fill n bytes with a byte)
 *
 * Original toolchain:
 *   cl /c /AM /Ox /Os
 *   link /PACKCODE /FARCALLTRANSLATION
 *
 * Calling convention: `_fastcall`.  Pointer arguments arrive in BX (first) and
 * AX (second); the count arrives in AX and the fill byte in DX.  The recovered
 * signatures follow the registers the image uses:
 *   str_cmp(s1, s2)       s1 in BX, s2 in AX
 *   mem_set(dst, n, c)    dst in BX, n in AX, c in DX (char parameter)
 *
 * The image 0x049E0 (mem_move, 46 B) is intentionally not in this file yet:
 * the same C compiles to the same bytes except for the branch layout (the
 * compiler emits `jb`/backward-first instead of `jae`/forward-first); see the
 * compiler state quirk in notes/findings/c-recovery-triage.md.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; both functions are
 * codegen-match.
 */

int _fastcall str_cmp(char *s1, char *s2)
{
    while (*s1 && *s1 == *s2) {
        s1++;
        s2++;
    }
    return (unsigned char)*s1 - (unsigned char)*s2;
}

void _fastcall mem_set(char *dst, unsigned n, char c)
{
    while (n) {
        *dst++ = c;
        n--;
    }
}

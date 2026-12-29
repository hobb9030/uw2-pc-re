/*
 * Recovered C source: MAIN.EXE unsigned decimal formatter
 *   int_to_dec  image 0x32D77, 46 B
 *
 * Formats an unsigned word into a caller-supplied 16-byte buffer at the end
 * (terminator at buffer + 15) and returns the pointer to the first digit.
 * The image uses two separate divisions in each iteration (one for % 10 and
 * one for / 10), and the pointer advance is the `+= 0x10; *--buffer` idiom:
 * the compiler spells it `sub bx,-0xF` in the target.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; codegen-match.
 */

char * _fastcall int_to_dec(unsigned value, char *buffer)
{
    buffer += 0x10;
    *--buffer = 0;
    do {
        *--buffer = value % 10 + '0';
        value /= 10;
    } while (value);
    return buffer;
}

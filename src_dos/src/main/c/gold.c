/*
 * Recovered C source: MAIN.EXE SEG2 gold helpers
 *   spend_gold   image 0x25BFD, 38 B  (deduct if enough, then refresh)
 *   gold_capped  image 0x2ED30, 24 B  (min(gold, 500))
 *
 * Gold is the 32-bit value at DS:0x1432 (low) / DS:0x1434 (high).  It is
 * declared `unsigned long` here; spend_gold compares unsigned, while
 * gold_capped casts to signed long for `gold > 500`.
 *
 * spend_gold also calls FUN_1000_8745 (image 0x08745) after the deduction.
 *
 * Verification: tools/ccheck.py against MAIN.EXE; both codegen-match.
 */

extern unsigned long gold;              /* DS:0x1432, u32 */

extern void FUN_1000_8745(void);

int _fastcall spend_gold(int amount)
{
    if (amount > gold)
        return 0;
    gold -= amount;
    FUN_1000_8745();
    return 1;
}

long _fastcall gold_capped(void)
{
    return (long)gold > 500 ? 500 : (long)gold;
}

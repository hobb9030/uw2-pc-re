/* uw2_journal.h - party JOURNAL: Info item 4 (`0x21040` → `0xFC4:0xE43A`
 * = image `0x1E07A`), data and text WITHOUT SDL.
 *
 * Report — `notes/findings/port-screen.md` §25.7 and §26. Everything from CODE:
 *
 *   1E083  0x756C(0x0F, 0x20, 0x2A, style 0, 0x140)   ; window (120,32) 336×320
 *   1E098  [0x87F8] = 0x1C                             ; left margin — column 28
 *   1E09E  dec [0x87FA]                                ; right = col+w−3−1 = 53
 *   1E0A2  0x2DFF:0x843F([0xE12])                      ; journal block segment
 *   1E0B2  count records while the date word != 0xFFFF (48 max)
 *   1E0C7  0x4BB2(number) = sign(number) → (number − sign)/4  ; last page
 *   1E0E8  [0x87F6] = 0x10                             ; line step 16
 *   1E0FD  page record: (page·4 + i)·16 in the block
 *   1E11D  cursor 0x44CE(0x11, 0x28 + 0x40·i)          ; column 17, y 40+64i
 *   1E132  date: year (date/31)/12 + 1501, month (date/31)%12 + 1,
 *          day date%31 + 1 → `DS:0xACA6` "%2d/%2d/%4d "
 *   1E183  dispatcher by record TYPE (table `cs:0xE54B` = image 0x1E18B)
 *   1E52A  buttons: "Previous Page" (`DS:0xAD20`) — cursor `0x44CE(0x11,0x148)`,
 *          "Next Page" (`DS:0xAD2E`) — `1E54C: mov ax,0x20; lcall 0x44BE`
 *          (only X); y = 0x148 = 328, columns 17 and 32, width 13 (`bl=0x0D`),
 *          height 16 (`al=0x10`), selection — `0xFC4:0x39AE` (image `0x135EE`)
 *   1E5A9  selection result: 0xFF — exit; `flags == 2` (only Next visible) —
 *          always page+1; otherwise result 0 → page−1, else +1
 *   1E5C3  after page change: 0x906(0x10, 0x28, 0x28, 0x130, 7)
 *          = (128, 40) 320 × 304 — erase old records
 *   1E5E4  exit: `[0x87F6] = 0x12` (line step 18) and `0x7690` (scene)
 *
 * Data: 48 records of 16 B AT THE END OF THE SLOT (`0x79C8`…`0x7CC7`): date
 * `(year·12 + month)·31 + day` (`0xFFFF` — empty), type and 4 parameters
 * (see `uw2_save_journal_count`/`_entry` in `uw2_save.h`).
 */
#ifndef UW2_JOURNAL_H_INCLUDED
#define UW2_JOURNAL_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_save.h"
#include "uw2_text.h"
#include "uw2_shipinfo.h"

/* --- window geometry (`0x1E083`…`0x1E0E8`) -------------------------------- */
#define UW2_JR_WIN_COL     15u      /* `0x0F`                                  */
#define UW2_JR_WIN_Y       32u      /* `0x20`                                  */
#define UW2_JR_WIN_W       42u      /* `0x2A`                                  */
#define UW2_JR_WIN_H       320u     /* `0x140`                                 */
#define UW2_JR_WIN_STYLE   0u
#define UW2_JR_DATE_COL    17u      /* `1E128: ax = 0x11`                      */
#define UW2_JR_TEXT_COL    28u      /* `[0x87F8] = 0x1C`                       */
#define UW2_JR_RIGHT       53u      /* `[0x87FA] = col+w−3 = 54, then dec`    */
#define UW2_JR_LINE_STEP   16u      /* `[0x87F6] = 0x10`                       */
#define UW2_JR_ROW_Y0      40u      /* `dx = ax + 0x28`                        */
#define UW2_JR_ROW_DY      64u      /* `shl ax,6` — record stride on the page    */
#define UW2_JR_PER_PAGE    4u       /* `1E522: cmp di,4`                       */
#define UW2_JR_BTN_Y       328u     /* `1E52D: dx = 0x148`                     */
#define UW2_JR_BTN_COL1    17u      /* `0x11` — first button                  */
#define UW2_JR_BTN_COL2    32u      /* `0x20` — second (when there are two)          */
#define UW2_JR_BTN_W       13u      /* 13 columns (research `ports.md` §List)    */
#define UW2_JR_BTN_H       16u      /* `1E574: al = 0x10`                      */
#define UW2_JR_ERASE_COL   16u      /* `1E5D0: ax = 0x10`                      */
#define UW2_JR_ERASE_Y     40u      /* `1E5CE: ax = 0x28`                      */
#define UW2_JR_ERASE_W     40u      /* `1E5CB: ax = 0x28`                      */
#define UW2_JR_ERASE_H     304u     /* `1E5C7: ax = 0x130`                     */
#define UW2_JR_YEAR_BASE   1501u    /* `1E144: add ax,0x5DD`                   */

#define UW2_JR_DS_FMT_DATE  0xACA6u /* "%2d/%2d/%4d "                          */
#define UW2_JR_DS_DAY       0xACB3u /* "day"  */ 
#define UW2_JR_DS_DAYS      0xACB7u /* "days" */
#define UW2_JR_DS_LOT       0xACC5u /* "lot"  */
#define UW2_JR_DS_LOTS      0xACC9u /* "lots" */
#define UW2_JR_DS_MONTH     0xACCEu /* "month"  */
#define UW2_JR_DS_MONTHS    0xACD4u /* "months" */
#define UW2_JR_DS_MONTH2    0xACDBu /* "month"  (type 14) */
#define UW2_JR_DS_MONTHS2   0xACE1u /* "months" (type 14) */
#define UW2_JR_DS_PIRATE    0xACE8u /* "pirate"  */
#define UW2_JR_DS_PIRATES   0xACEFu /* "pirates" */
#define UW2_JR_DS_MONTH3    0xACF7u /* "month"  (type 15) */
#define UW2_JR_DS_MONTHS3   0xACFDu /* "months" (type 15) */
#define UW2_JR_DS_MONTH4    0xAD04u /* "month"  (type 16 "bring") */
#define UW2_JR_DS_MONTHS4   0xAD0Au /* "months" */
#define UW2_JR_DS_MONTH5    0xAD11u /* "month"  (type 16 "transport") */
#define UW2_JR_DS_MONTHS5   0xAD17u /* "months" */
#define UW2_JR_DS_PREV      0xAD20u /* "Previous Page" */
#define UW2_JR_DS_NEXT      0xAD2Eu /* "Next Page"     */
#define UW2_JR_DS_GOODS     0x092Au /* commodity names (word pointer)  */
#define UW2_JR_DS_NATION    0x0A3Au /* nations (word pointer)         */
#define UW2_JR_DS_QUESTS    0xAB9Eu /* mission names (type 17)      */
#define UW2_JR_DS_FMT_NATION 0xA3Au

/* Message numbers (0..999 — `MESSAGE.DAT`, 1000+ — `MESSAGE2.DAT` − 1000). */
#define UW2_JR_E_ARRIVE     366u    /* «After sailing for %d %s, we arrived in %s.» */
#define UW2_JR_E_RESTOCK    367u    /* «Restocked for %d %s and left %s.»          */
#define UW2_JR_E_SIGHTED    381u    /* «Discovered %s.»                             */
#define UW2_JR_E_BOUGHT     384u    /* «Bought %d %s of %s for %ld gold pieces each.» */
#define UW2_JR_E_BATTLE     837u    /* «Our fleet had a battle with a %s %s, %s.»   */
#define UW2_JR_E_QUEST      1092u   /* 1092 + parameter (type 17)                     */
#define UW2_JR_E_TRANSPORT  1106u   /* «Agreed to transport %d %s to %s within %d %s.» */
#define UW2_JR_E_BRING      1107u   /* «Agreed to bring %d %s within %d %s.»        */
#define UW2_JR_E_LETTER     1108u   /* «Agreed to take a letter …»                  */
#define UW2_JR_E_PIRATES    1109u   /* «Agreed to defeat %d %s within %d %s.»       */
#define UW2_JR_E_DEBT       1110u   /* «Agreed to collect a debt from %s %s …»      */

/* Record types (writer table `0x1E18B`): 3..8, 10, 11 — empty. */
#define UW2_JR_T_ARRIVE     0u
#define UW2_JR_T_RESTOCK    1u
#define UW2_JR_T_BATTLE     2u
#define UW2_JR_T_SIGHTED    9u
#define UW2_JR_T_BOUGHT     12u
#define UW2_JR_T_LETTER     13u
#define UW2_JR_T_PIRATES    14u
#define UW2_JR_T_DEBT       15u
#define UW2_JR_T_GOODS      16u
#define UW2_JR_T_QUEST      17u
#define UW2_JR_T_18         18u
#define UW2_JR_T_MAX        18u     /* `1E17B: cmp ax,0x12; jbe`               */

/* --- type 18: imperial orders (`0x1E437`, subtype table `0xE450`) --
 * The subtype is `param0`, 19..30: `1E43A: mov ax,word es:[bx]; sub ax,0x13;
 * cmp ax,0xB; jbe` → `shl ax,1; jmp word cs:[bx+0xE810]`. Table `cs:0xE450`
 * (image `0x1E450`) — 12 words, offsets in segment `0xFC4` (image = `0xFC40 +
 * word`): `0x1E468`×2, `0x1E521`×3, `0x1E473`, `0x1E493`, `0x1E4B9`,
 * `0x1E4CB`, `0x1E4D7`, `0x1E4E2`, `0x1E4F4`. What each prints:
 *   19,20 → `0x1E468`: message = subtype + 0x451 → 1124 "Declined an imperial
 *           order.", 1125 "Carried out an imperial order."
 *   21..23 → `0x1E521` — NOTHING (silently skips the record)
 *   24 → `0x1E473`: 1116 "Ordered to purchase %d %s." — (param1, commodity name
 *        `DS:0x92A` by param2)
 *   25 → `0x1E493`: 1117 "Ordered to deliver a letter to", then message
 *        `param1 + 0x19A` = 410 + param1 ("Did you know that <king> … " —
 *        410 Portugal, 411 Spain, 412 Turkey, 413 England, 414 Italy,
 *        415 Holland), then the string `DS:0xAD1E` = "." — THREE prints in a row,
 *        without a separator (`0x4231` ends with a call to `0x41C7`; a line break
 *        is only made by wrapping at field 53)
 *   26 → `0x1E4B9`: 1118 "Ordered to act as an envoy and conclude a treaty with
 *        %s." — name from `DS:0xA2C` by param1 (7 words: Portugal, Spain, Turkey,
 *        England, Italy, Holland, Piracy)
 *   27 → `0x1E4CB`: 1119 "Ordered to acquire %d allied ports." — param1
 *   28 → `0x1E4D7`: 1120 "Ordered to discover novel things."
 *   29 → `0x1E4E2`: 1121 "Ordered to find %s." — item name: `0x5A32(byte
 *        param1)` = slot `+0x7130 + 0x16·n`, name from the start of the record
 *   30 → `0x1E4F4`: index in `DS:0xA2C` = `param1 % 7` (`div 7` → dx), and if
 *        `param1 == 6` → 1122 "Ordered to subdue %s.", otherwise 1123 "Ordered to
 *        vanquish %s's fleet." */
#define UW2_JR_ORDER_SUB0     19u   /* `1E43C: sub ax,0x13` — first subtype     */
#define UW2_JR_ORDER_SUBS     12u   /* `1E440: cmp ax,0xB` — 12 words in the table    */
#define UW2_JR_ORDER_END      30u   /* last subtype (19 + 12 − 1)           */
#define UW2_JR_E_ORDER_NO     1124u /* «Declined an imperial order.»   (19)     */
#define UW2_JR_E_ORDER_YES    1125u /* «Carried out an imperial order.» (20)    */
#define UW2_JR_E_ORDER_BUY    1116u /* «Ordered to purchase %d %s.»     (24)    */
#define UW2_JR_E_ORDER_LETTER 1117u /* «Ordered to deliver a letter to» (25)    */
#define UW2_JR_E_ORDER_TREATY 1118u /* «Ordered to act as an envoy … %s.» (26)  */
#define UW2_JR_E_ORDER_PORTS  1119u /* «Ordered to acquire %d allied ports.»    */
#define UW2_JR_E_ORDER_FINDNEW 1120u/* «Ordered to discover novel things.»      */
#define UW2_JR_E_ORDER_FIND   1121u /* «Ordered to find %s.»           (29)    */
#define UW2_JR_E_ORDER_SUBDUE 1122u /* «Ordered to subdue %s.»   (30, param 6) */
#define UW2_JR_E_ORDER_FLEET  1123u /* «Ordered to vanquish %s's fleet.»        */
#define UW2_JR_E_ORDER_LETTERS 410u /* 410 + param1 — «Did you know that … »    */
#define UW2_JR_DS_ORDERS      0x0A2Cu /* 7 words: 6 nations + "Piracy"            */
#define UW2_JR_ORDERS         7u    /* `div 7` in subtype 30                     */
#define UW2_JR_DS_DOT         0xAD1Eu /* "." — end of the subtype 25 record          */
#define UW2_JR_ITEMS_OFS      0x7130u /* `0x5A32(n)` = slot `+0x7130 + 0x16·n`  */
#define UW2_JR_ITEMS_SIZE     0x16u
#define UW2_JR_ITEMS_MAX      30u
#define UW2_JR_BRING_PORT   535u    /* `1E3AB: cmp [bx],0x217` — "bring" variant */
#define UW2_JR_NATIONS      10u     /* `id / 10` — index in `DS:0xA3A`         */
#define UW2_JR_KINDS        3u      /* MENU 52: Ship / Merchant ship / Battle  */
#define UW2_JR_PHRASES      3u      /* MENU 53: three combat outcomes                 */
#define UW2_JR_MENU_KINDS   52u     /* `lcall 0x2DFF:0x5E1A(0x34, …)`          */
#define UW2_JR_MENU_PHRASES 53u     /* `lcall 0x2DFF:0x5E1A(0x35, …)`          */

/* One journal record: slot fields, expanded date and ready text.
 * (Type name — `uw2_jr_rec`: `uw2_jr_entry` is taken by the function, §11.) */
typedef struct {
    unsigned date;                  /* date word (`0xFFFF` — empty)           */
    unsigned type;
    unsigned p[4];
    unsigned year;
    unsigned month;
    unsigned day;
    char     date_text[16];         /* «%2d/%2d/%4d » — `DS:0xACA6`            */
    char     text[256];             /* message with substitutions              */
} uw2_jr_rec;

/* How many records are occupied (up to the first empty one) — `uw2_save_journal_count`. */
unsigned uw2_jr_count(const uw2_save *s, unsigned slot);

/* Last page: `(number − sign(number)) / 4` (`0x1E0C7`..`0x1E0E2`). */
unsigned uw2_jr_last_page(unsigned count);

/* The page on which the form OPENS: `1E0DD`/`1E0E0` put the same
 * value into both `[bp-6]` (last) and `[bp-4]` (current) — that is,
 * it opens on the LAST page (fresh records). */
unsigned uw2_jr_open_page(unsigned count);

/* Build record `i` (0..47): date (text) and message by type.
 * `image` — image for pointer tables (`DS:0x92A`, `0xA3A`, `0xAB9E`,
 * word strings); `msg` — `MESSAGE.DAT`, `msg2` — `MESSAGE2.DAT` (numbers
 * 1000+), `menu` — `MENU.DAT` (52/53 for type 2). Any bank may be NULL
 * (then the string is without substitution). Returns 1 if the record is not empty. */
int uw2_jr_entry(const uw2_save *s, unsigned slot, unsigned i,
                 const uint8_t *image, size_t image_size,
                 const uw2_text_bank *msg, const uw2_text_bank *msg2,
                 const uw2_text_bank *menu, uw2_jr_rec *out);

/* Which buttons are visible on page `page` out of `last`: bit 1 — "Previous Page"
 * (column 17), bit 2 — "Next Page" (column 32). The columns do not depend on
 * which button is visible (`1E54C` sets only X = 0x20 via `0x44BE`).
 * Returns the flags and in `cols[0]`/`cols[1]` — the button columns (-1 — not visible). */
unsigned uw2_jr_buttons(unsigned page, unsigned last, int cols[2]);

/* Button selection keys (`0xFC4:0x39AE` = `0x135EE` → `0x1347C`/`0x13557`):
 *   0x34 "4"/Left  — `[0xA568]--` with wrap to `count−1`
 *   0x36 "6"/Right — `[0xA568]++` with wrap to 0
 *   0x0D Enter     — result = `[0xA568]` (number of the selected button)
 *   0x1B Esc, 0x30 "0" — result 0xFF (cancel) */
#define UW2_JR_KEY_LEFT     0x34u
#define UW2_JR_KEY_RIGHT    0x36u
#define UW2_JR_KEY_ENTER    0x0Du
#define UW2_JR_KEY_ESC      0x1Bu
#define UW2_JR_KEY_CANCEL   0x30u
#define UW2_JR_PICK_NONE    0xFEu   /* still waiting */
#define UW2_JR_PICK_CANCEL  0xFFu   /* cancel / exit */

/* Starting column for button selection (`1E589`): 32 if ONLY "Next
 * Page" is visible (flags == 2), otherwise 17 — that is, the column of the first visible button. */
int uw2_jr_pick_col(unsigned flags);

/* One button selection step: `key` — key code, `count` — how many buttons
 * (`[0xA560]` = 2 if both are visible, otherwise 1), `*sel` — current number
 * (`[0xA568]`). Returns `UW2_JR_PICK_NONE`, a button number or cancel. */
unsigned uw2_jr_pick_step(unsigned key, unsigned count, unsigned *sel);

/* One selection result (`1E5A9`..`1E5DC`): `flags` — from `uw2_jr_buttons`,
 * `result` — from `uw2_jr_pick_step`. Returns 1 if the page changed
 * (`*page` is already new) and 0 if the journal closes (Esc). */
int uw2_jr_page_step(unsigned flags, unsigned result, unsigned *page);

#endif /* UW2_JOURNAL_H_INCLUDED */

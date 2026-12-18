/* uw2_item.h - item: slot record, card (`0x29D47` + `0x29BE4`),
 * Equip/Use menu (`0x20CAE` + `MENU.DAT` 33) and selection branches
 * (`0x29D85` — Equip, `0x2A2C4` — Use).
 *
 * Everything is taken from code and data; the report with commands is `notes/findings/port-screen.md`
 * §39. Addresses are in IMAGE space (`image = file − 0x5600`), research
 * (`game-details/buildings.md` "Item Shop presentation", `game-details/at-sea.md`
 * "Items at sea", "Measuring latitude and longitude", "Voyager's aids") gives
 * the same numbers in file space: `0x2F1E4` = image `0x29BE4`, `0x2F347` = `0x29D47`,
 * `0x2F91B` = `0x2A31B`, `0x2F8C4` = `0x2A2C4`.
 *
 * CHAIN (`0x2A31B`, Info item 2 "Item"):
 *
 *   2A371  item count = `0xFC4:0x335C` (slot +0x1DC1, 20 B)
 *   2A378  `0x2DFF:0x5E1A(0x21, buf, &[bp-4])`  — MENU.DAT **33**: Equip, Use
 *   2A389  COMMON list with type `0x8D` (`0xFC4:0x5904`) → selection si or -1
 *   2A326  number = byte[si·2 + 0x73A]
 *   2A32E  `dx = 1` ; `call 0x29D47`             — item CARD
 *   2A335  `ax = 0x108` (y) ; `dx = 2` ; `bx = &[bp-4]` ; `call 0x20CAE`
 *                                                 — menu of 2 items:
 *                                                   column = 74 − width,
 *                                                   y = 0x108, frame
 *                                                   (width+4) × (2+1)·24
 *   2A343  0 → `0x7690` + `0x29D85` (Equip) ; 1 → `0x7690` + `0x2A2C4` (Use) ;
 *          otherwise — `0x7690` and the list again
 *
 * CARD (`0x29D47` → `0x29BE4`):
 *
 *   29D4C  `0x721A(ax=0x0C, dx=0x80, bx=0x30, style 1, h=0xB0)`
 *          → window **(96,128) 384×176** (`ax` = column, `bx` = width!
 *          see `port-screen.md` §38)
 *   29C05  file `DS:0xB9A` = "C:ITEM.MES", offset `0xAC · number`,
 *          reads `0xAC` B into the description buffer
 *   29C2D  `0x5A32(number)` → item record: `0x16 · number + DS:0x7F58`
 *          = slot `+0x7130` (22 B)
 *   29C34  `[0x87F8] = 0x0E`, `[0x87FA] = 0x3A`   — text field 14..58
 *   29C40  cursor (0x10, 0x90) = (128,144)
 *   29C4B  `0x4977(DS:0xB676 = "ESC C1%s ESC C0 (%s)", record, type)`
 *          → "<name> (<type>)", name in color 1, type from `DS:0xAD2[(+0x15)&0x0F]`
 *   29C64  `0x7A6D(ax=0x10, dx=0xC0, bx=0x63 + (+0x11))` → PICTURE at
 *          (128,192): KAO record `0x80 + 0x63 + byte(+0x11)`, 48×48
 *          (`0x7A6D`: `add cx,0x80` → small KAO; 6 rows of 0x30 pixels)
 *   29C77  if `dx != 0` (the port calls it with `dx = 1`) and `+0x15 & 0x10` →
 *          `DS:0xB684` = "ESC C5 In Use ESC C0" (right after the name line)
 *   29C8D  `0x2DFF:0x5E1A(0x22, buf, &[bp-0xa])` — MENU.DAT **34**:
 *          D, C, B, A, `"^` — grades
 *   29C9C  cursor (0x10, 0xA8) = (128,168)
 *   29CA7  type 0..3 (blades): grade = `4` if `+0x14 >= 0x23`, else
 *          `(+0x14 − 5) / 6` (signed division toward zero) → message **1371**
 *          "ESC C0Attack  ESC C2%s ESC C0" with this grade
 *   29CDB  type 6 (armor): `4` if `+0x14 > 0x28`, else `(+0x14 − 10) / 10`
 *          → message **1372** "ESC C0Defense ESC C2%s ESC C0"
 *   29D0F  `0x41C7(DS:0xB692 = "ESC C0")` — color 0
 *   29D18  `[0x87FA] = 0x38` (56), `[0x87F6] = 0x10` (step 16),
 *          `[0x87F8] = 0x1A` (26), cursor (0x1A, 0xB0) = (208,176)
 *   29D32  `0x41C7(description buffer)` — ITEM.MES text
 *   29D3B  `[0x87F6] = 0x12` (step 18 again)
 *
 * BRANCH 0 — Equip (`0x29D85`):
 *
 *   29D8E  `0x5A32(number)` → di = item record
 *   29D9A  type >= 7 → window `0x29D6F` + message **148**, wait for a key
 *   29DB9  `+0x15 & 0x10` (already worn) → window + message **339** + clear
 *          bit 0x10 (`and byte [di+0x15],0xEF`)
 *   29DDE  otherwise: window + message **378** + `0xFC4:0x4529` (YES/NO); "no" —
 *          exit; "yes" → 0x29DFF: three classes — `[bp-8]` blades (types 0..3),
 *          `[bp-7]` shield/protector (4..5), `[bp-6]` armor (6); for ALL occupied
 *          inventory items with `+0x15 & 0x10` the bit is cleared (`and ...,0xEF`),
 *          their number is put into its class, the selected number too; then in
 *          each non-empty class `or byte [record+0x15], 0x10`
 *
 * BRANCH 1 — Use (`0x2A2C4`): by type `+0x15 & 0x0F`:
 *
 *   type 7  → `0x2A15F`: `[0xE32] != 0xFF` (in port) → window + message **756**
 *            "Measure longitude and latitude on the ship."; at sea —
 *            measurement (not ported)
 *   type 8  → `0x29FC9`: number − 0x17 → table `cs:0xB9EF` (6 entries):
 *            0x17 (23) Pocket Watch → `0x29F33` (clock: `%2u:%02u %s`,
 *            hour = `(tick/3) % 12`, 0 → 12, minutes = `(tick % 3)·30`,
 *            "PM" when tick >= 0x18, otherwise "AM" — format `DS:0xB69C`,
 *            strings `DS:0xB696`/`0xB699`); 0x18/0x1A/0x1B/0x1C → message
 *            **368** "We can see far!"; 0x19 → **369** "Meow!";
 *            other numbers → `0x29EE4` (generic response by type)
 *   type 9  → `0x2A0C2`: number 0x29 → `0x2A00D` (rats: `[0xE37] & 0x10` —
 *            present → clear bit + **370**, absent → **371**); 0x2A → `0x2A039`
 *            (storm: low nibble `[0xE37] & 0x0F` == 1 → clear + message
 *            **372** when tick < 0x0C or >= 0x3C, otherwise **373**, then
 *            `0xFC4:0x9774` and `0x9746`, `random(6)+10` into `[0x122A]`; otherwise
 *            **374**); 0x2B → `0x2A096` (scurvy: `[0xE37] & 0x20` — present →
 *            clear + **375**, absent → **376**); then `0x2A0EF`: the item
 *            is CONSUMED — the first inventory byte with this number → 0xFF
 *   type 12 → `0x2A2BC` → `lcall 0xFC4:0xDE4C` = image `0x1DA8C` (treasure
 *            map: `0x98B1`, `0x1D61A(0x80)`, cell traversal) — NOT ported
 *   otherwise → `0x29EE4` (table `cs:0xB90E`): types 0..3 and 5 → **1385**
 *            "Arms cannot be used here.", 4 → **1386** "Shield cannot be
 *            used here.", 6 → **1387** "Armor cannot be used here.",
 *            type > 6 → **1388** "This item cannot be used here."
 *
 * ALL Equip/Use message windows — `0x29D6F`: `0x756C(ax=0x12, dx=0x30,
 * bx=0x1C, style 0, h=0x60)` → **(144,48) 224×96**; after the message
 * `0xFC4:0x4638` (wait for a key) and `0x7690`.
 */
#ifndef UW2_ITEM_H_INCLUDED
#define UW2_ITEM_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_save.h"
#include "uw2_text.h"

/* --- item record in the slot (`0x5A32`: 0x16·n + DS:0x7F58 = slot +0x7130) */
#define UW2_IT_INVENTORY    20u    /* slot inventory byte `+0x1DC1` (`0x12FB8`) */
#define UW2_IT_EMPTY        0xFFu  /* `12FA8: cmp al,0FFh` */
#define UW2_IT_TABLE_OFS    0x7130u
#define UW2_IT_REC_SIZE     0x16u
#define UW2_IT_COUNT        100u   /* ITEM.MES: 17 200 B / 0xAC */
#define UW2_IT_OF_NAME      0x00u  /* 17 B, null-terminated */
#define UW2_IT_OF_PIC       0x11u  /* picture byte (KAO = 0x80 + 0x63 + it) */
#define UW2_IT_OF_PRICE     0x12u  /* u16 — price = 100 × field */
#define UW2_IT_OF_RATING    0x14u  /* grade (attack / defense) */
#define UW2_IT_OF_FLAGS     0x15u  /* type (low 4 bits) + 0x10 "In Use" */
#define UW2_IT_F_IN_USE     0x10u
#define UW2_IT_KIND_MASK    0x0Fu
#define UW2_IT_NAME_MAX     17u

/* Types (`DS:0xAD2` — 14 word pointers). */
#define UW2_IT_DS_TYPES     0x0AD2u
#define UW2_IT_KINDS        14u
#define UW2_IT_K_SWORD      0u     /* 0..3 — blades (Straight…Heavy Sword) */
#define UW2_IT_K_ARMOR      6u
#define UW2_IT_K_INSTRUMENT 7u     /* Measuring Instrument */
#define UW2_IT_K_AID        8u     /* Voyager's Aid */
#define UW2_IT_K_EMERGENCY  9u     /* Emergency Item */
#define UW2_IT_K_MAP        12u    /* Map */

/* Description file: `DS:0xB9A` = "C:ITEM.MES", record `0xAC` B. */
#define UW2_IT_MES_DS       0x0B9Au
#define UW2_IT_MES_REC      0xACu

/* Special item numbers (Use branch). */
#define UW2_IT_NUM_WATCH     0x17u /* Pocket Watch */
#define UW2_IT_NUM_TELESCOPE 0x18u /* Telescope (and 0x1A/0x1B/0x1C — "see far") */
#define UW2_IT_NUM_CAT       0x19u
#define UW2_IT_NUM_RATS      0x29u /* Rat Poison */
#define UW2_IT_NUM_LIME      0x2Au /* Lime Juice */
#define UW2_IT_NUM_BALM      0x2Bu /* Balm */

/* Card (`0x29D47`). */
#define UW2_IT_WIN_COL      0x0Cu  /* ax → x 96  */
#define UW2_IT_WIN_Y        0x80u  /* dx → 128   */
#define UW2_IT_WIN_W        0x30u  /* bx → 48 columns = 384 px */
#define UW2_IT_WIN_H        0xB0u  /* 176        */
#define UW2_IT_WIN_STYLE    1u
#define UW2_IT_KAO_COL      0x10   /* `29C6C: mov ax,10h` → x 128 */
#define UW2_IT_KAO_Y        0xC0   /* `29C6F: mov dx,0C0h` → 192 */
#define UW2_IT_KAO_PIC      0x63u  /* `29C69: add bx,63h` */
#define UW2_IT_KAO_BASE     0x80u  /* `7A8A: add cx,80h` — small KAO */
#define UW2_IT_NAME_COL     0x10   /* `29C40: mov ax,10h` — cursor (16,144) */
#define UW2_IT_NAME_Y       0x90
#define UW2_IT_NAME_LEFT    0x0Eu  /* `29C34: [0x87F8] = 0Eh */
#define UW2_IT_NAME_RIGHT   0x3Au  /* `29C3A: [0x87FA] = 3Ah */
#define UW2_IT_GRADE_COL    0x10   /* `29C9C: cursor (0x10, 0xA8)` */
#define UW2_IT_GRADE_Y      0xA8
#define UW2_IT_DESC_COL     0x1A   /* `29D24: [0x87F8] = 1Ah` → x 208 */
#define UW2_IT_DESC_Y       0xB0   /* `29D2D: cursor (0x1A, 0xB0)` → 176 */
#define UW2_IT_DESC_LEFT    0x1Au
#define UW2_IT_DESC_RIGHT   0x38u  /* `29D18: [0x87FA] = 38h` (56) */
#define UW2_IT_DESC_STEP    0x10u  /* `29D1E: [0x87F6] = 10h` (16) */
#define UW2_IT_STEP_AFTER   0x12u  /* `29D3B: [0x87F6] = 12h` (18) */

/* Grade — `MENU.DAT` 34 (5 lines), "star" thresholds and divisors from the code. */
#define UW2_IT_GRADE_MENU   34u
#define UW2_IT_GRADES       5u
#define UW2_IT_GRADE_STAR   4u
#define UW2_IT_SWORD_STAR   0x23u  /* `29CB0: cmp byte [si+14h],23h` */
#define UW2_IT_SWORD_SUB    5u     /* `29CC0: sub ax,5`  */
#define UW2_IT_SWORD_DIV    6u     /* `29CC3: mov cx,6`  */
#define UW2_IT_ARMOR_STAR   0x28u  /* `29CE4: cmp byte [si+14h],28h` */
#define UW2_IT_ARMOR_SUB    10u    /* `29CF4: sub ax,10` */
#define UW2_IT_ARMOR_DIV    10u    /* `29CF7: mov cx,10` */

/* Equip/Use menu (`0x20CAE` + `0x13E31`). */
#define UW2_IT_MENU_REC     33u    /* MENU.DAT 33: Equip, Use */
#define UW2_IT_MENU_ITEMS   2u
#define UW2_IT_MENU_Y       0x108u /* `2A335: mov ax,108h` → y 264 */
#define UW2_IT_MENU_ANCHOR  74u    /* `20CCD: sub ax,4Ah; neg` — 74 − width */
#define UW2_IT_MENU_W_PAD   4u     /* `13E71: lea bx,[si+4]` */
#define UW2_IT_MENU_ROW     24u    /* `13E91: [0xA566] = 18h` */
#define UW2_IT_MENU_H_EXTRA 24u    /* `13E67: (items+1) × 24` */

/* Equip/Use message window (`0x29D6F`). */
#define UW2_IT_MSG_WIN_COL   0x12u /* ax → x 144 */
#define UW2_IT_MSG_WIN_Y     0x30u /* dx → 48 */
#define UW2_IT_MSG_WIN_W     0x1Cu /* bx → 28 columns = 224 px */
#define UW2_IT_MSG_WIN_H     0x60u /* 96 */
#define UW2_IT_MSG_WIN_STYLE 0u

/* Messages (MESSAGE.DAT; >= 1000 — second bank, number − 1000). */
#define UW2_IT_MSG_NOT_EQUIPPABLE 148u  /* `29DA2: mov ax,94h`  */
#define UW2_IT_MSG_TAKEN_OFF      339u  /* `29DC3: mov ax,153h` */
#define UW2_IT_MSG_PUT_IT_ON      378u  /* `29DE2: mov ax,17Ah` */
#define UW2_IT_MSG_MEASURE_PORT   756u  /* `2A172: mov ax,2F4h` */
#define UW2_IT_MSG_SEE_FAR        368u  /* `29F9B: mov ax,170h` */
#define UW2_IT_MSG_MEOW           369u  /* `29FB4: mov ax,171h` */
#define UW2_IT_MSG_RATS_GONE      370u  /* `2A01F: mov ax,172h` */
#define UW2_IT_MSG_NOTHING_SPECIAL 371u /* `2A024: mov ax,173h` */
#define UW2_IT_MSG_STORM_NIGHT    372u  /* `2A063: mov ax,174h` */
#define UW2_IT_MSG_STORM_DAY      373u  /* `2A05E: mov ax,175h` */
#define UW2_IT_MSG_NOTHING_HAPPENED 374u /* `2A074: mov ax,176h` */
#define UW2_IT_MSG_CURED_SCURVY   375u  /* `2A0A8: mov ax,177h` */
#define UW2_IT_MSG_DELICIOUS      376u  /* `2A0AD: mov ax,178h` */
#define UW2_IT_MSG_USE_ARMS       1385u /* `29F11: mov ax,569h` */
#define UW2_IT_MSG_USE_SHIELD     1386u /* `29F16: mov ax,56Ah` */
#define UW2_IT_MSG_USE_ARMOR      1387u /* `29F1B: mov ax,56Bh` */
#define UW2_IT_MSG_USE_ANY        1388u /* `29F0C: mov ax,56Ch` */

/* Clock (Pocket Watch, `0x29F33`) and state flags that it/potions read. */
#define UW2_IT_DS_TICK      0x0737u /* tick of day (hour·3 + minute/20)        */
#define UW2_IT_DS_FLAGS     0x0E37u /* 0x10 rats, 0x20 scurvy, low nibble — storm */
#define UW2_IT_DS_ATSEA     0x0E32u /* 0xFF — party at sea (0x2A167)       */
#define UW2_IT_DS_AUTOSAVE  0x122Au /* `2A088`: random(6)+10 (idle time) */
#define UW2_IT_FL_RATS      0x10u
#define UW2_IT_FL_SCURVY    0x20u
#define UW2_IT_FL_STORM     0x0Fu
#define UW2_IT_ATSEA        0xFFu
#define UW2_IT_DS_FMT_CLOCK 0x0B69Cu /* "%2u:%02u %s" */
#define UW2_IT_DS_AM        0x0B696u /* "AM" */
#define UW2_IT_DS_PM        0x0B699u /* "PM" */
#define UW2_IT_DS_FMT_NAME  0x0B676u /* "ESC C1%s ESC C0 (%s)" */
#define UW2_IT_DS_IN_USE    0x0B684u /* "ESC C5 In Use ESC C0" */
#define UW2_IT_DS_COLOR0    0x0B692u /* "ESC C0" */

/* --- item record from the slot --- */
typedef struct {
    unsigned num;                   /* number (0..99)                         */
    char     name[UW2_IT_NAME_MAX + 1u];
    unsigned pic;                   /* `+0x11` — picture byte              */
    unsigned kao_rec;               /* `0x80 + 0x63 + pic` — KAO record     */
    unsigned price;                 /* `+0x12` u16 × 100                    */
    unsigned rating;                /* `+0x14`                              */
    unsigned type;                  /* `+0x15 & 0x0F`                       */
    int      in_use;                /* `+0x15 & 0x10`                       */
} uw2_it_rec;

/* Read item record `num` from the slot. 1 — success. */
int uw2_it_rec_read(const uw2_save *s, unsigned slot, unsigned num,
                    uw2_it_rec *out);

/* Type name `DS:0xAD2[type]` (14 entries); NULL if the image is absent. */
const char *uw2_it_type_name(const uint8_t *image, size_t image_size,
                             unsigned type);

/* Grade index in `MENU.DAT` 34 — from `0x29CA7`..`0x29D0E` (`type`, `+0x14`).
 * Returns `UW2_IT_GRADES` (no grade) if the type is neither blade nor armor. */
unsigned uw2_it_grade_index(unsigned type, unsigned rating);

/* Description from ITEM.MES: record `num` (0xAC B) into `out` (up to `out_n`). 1 — success. */
int uw2_it_mes_read(const char *mes, size_t mes_size, unsigned num, char *out,
                    size_t out_n);

/* --- item card (`0x29D47` + `0x29BE4`) --- */
typedef struct {
    unsigned win_col, win_y, win_w, win_h, win_style;
    int      kao_x, kao_y;          /* (128, 192)                            */
    unsigned kao_rec;               /* 0x80 + 0x63 + picture byte           */
    int      name_x, name_y;        /* (128, 144)                            */
    unsigned name_left, name_right; /* 14..58                                */
    int      grade_x, grade_y;      /* (128, 168)                            */
    unsigned grade_msg;             /* 1371 (Attack) / 1372 (Defense) / 0    */
    const char *grade;              /* "D".."A" / `"^` — or NULL             */
    int      desc_x, desc_y;        /* (208, 176)                            */
    unsigned desc_left, desc_right, desc_step;
    char     name[UW2_IT_NAME_MAX + 1u];
    char     type[40];
    char     desc[UW2_IT_MES_REC + 1u];
    int      in_use;                /* 1 — draw "In Use"                 */
} uw2_it_card;

/* Build the card: slot record + type from the image + grade from the MENU database +
 * description from ITEM.MES. `show_in_use` — `dx` in `0x29D47` (`0x2A32E`: 1). */
int uw2_it_card_get(const uw2_save *s, unsigned slot, unsigned num,
                    const uint8_t *image, size_t image_size,
                    const char *mes, size_t mes_size,
                    const uw2_text_bank *menu, int show_in_use,
                    uw2_it_card *out);

/* --- branch 0: Equip (`0x29D85`) --- */

/* Which message to show and whether a YES/NO question is needed (`0xFC4:0x4529`):
 * 148 — type >= 7 (cannot be worn), 339 — already worn (take off), 378 — ask
 * "Will you put it on?", 0 — no item. */
unsigned uw2_it_equip_message(const uw2_save *s, unsigned slot, unsigned num);

/* 0x10 bit edits after Equip: `out[i]` for the i-th INVENTORY byte
 * (20 B `+0x1DC1`): 0 — clear 0x10, 1 — set, 2 — leave alone.
 * `num` — item number; `confirm` — 1 if question 378 got "yes"
 * (no confirmation for 339, let alone 148). */
void uw2_it_equip_flags(const uw2_save *s, unsigned slot, unsigned num,
                        int confirm, uint8_t out[UW2_IT_INVENTORY]);

/* --- branch 1: Use (`0x2A2C4`) --- */
typedef struct {
    unsigned msg;                   /* message number (0 — none)              */
    int      clock;                 /* 1 — Pocket Watch clock (`0x29F33`)      */
    int      consume;               /* 1 — item is consumed (`0x2A0EF`)    */
    unsigned consume_slot;          /* which inventory byte → 0xFF            */
    int      not_ported;            /* 1 — branch not ported (map 0x1DA8C)*/
} uw2_it_use_result;

/* What "Use" does for item `num` in the game state: `at_sea` —
 * `DS:0xE32 == 0xFF`, `flags` — byte `DS:0xE37`, `tick` — `DS:0x737`. */
void uw2_it_use(const uw2_save *s, unsigned slot, unsigned num, int at_sea,
                uint8_t flags, unsigned tick, uw2_it_use_result *out);

/* Clock: `%2u:%02u %s` — hour = (tick/3) % 12 (0 → 12), minutes = (tick % 3)·30,
 * "PM" when tick >= 0x18, otherwise "AM". 1 — success. */
int uw2_it_clock_text(unsigned tick, char *out, size_t out_n);

#endif /* UW2_ITEM_H_INCLUDED */

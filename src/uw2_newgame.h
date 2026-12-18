/* uw2_newgame.h - "New Game": hero confirmation frame and name input.
 *
 * Everything is from the MAIN.EXE code (addresses = IMAGE offsets; Ghidra = image + 0x10000;
 * DS offset = image - 0x36570). Analysis and commands: notes/findings/new-game.md
 * §1–§4, §8; summary of facts — HANDOFF §2.26.
 *
 * Flow (f_160A5, image 0x160A5):
 *
 *   16133  call 0x13FF1   picker of six portraits -> hero number (0xFF = cancel)
 *   1613D  [0x1439] = al  selected hero
 *   16141  call 0x15D4E   [0xC70E] = 0x143A + hero*0x2A (hero record),
 *                         [0xC76E] = DS:0x2C08 + [record+0x24]*0x85 (fleet)
 *   16145  call 0x15DD0   CONFIRMATION FRAME (this file)
 *   16149  call 0x15D79   sub-frame "Is this OK?" (947) + YES/NO -> si
 *   1614E  if YES: 0x1601D (assembly of the pair of lines), 0x15FF4 (NAME INPUT),
 *          again 0x15DD0 and 0x15D79
 *   16171  if YES: hero selected; otherwise — back to the picker
 *
 * Hero records reside IN THE IMAGE ITSELF — DS:0x143A, 0x2A B per record
 * (`lcall 0:0x5952` = `mov al,0x2A; mul; add ax,0x143A`). Hence the initial
 * skill values do NOT come from DATA1.015: this file is a save slot template
 * (world map/ports/events), not a hero record. Check:
 * `& $PY work\dsdump.py` prints six records with names, attributes and
 * professions, and they match the descriptions of MESSAGE.DAT 50..55.
 *
 * Hero record layout (0x2A B):
 *   +0x00  9 B  first name (NUL-terminated; input — up to 8 characters, 0x30DDA)
 *   +0x09  9 B  last name
 *   +0x12  u16  hero number (0..5), NPCs have their own code
 *   +0x14  u8   Leadership        +0x15 Seamanship    +0x16 Knowledge
 *   +0x17  u8   Intuition         +0x18 Courage       +0x19 Swordplay
 *   +0x1A  u8   Charm             +0x1B Luck
 *   +0x1C  u8   Navigation level  +0x1D Battle level
 *   +0x22  u8   Age
 *   +0x24  u8   fleet index (DS:0x2C08 + i*0x85)
 *
 * Frame 0x15DD0 (values — exactly the code arguments):
 *
 *   `push 0F0h; push 1; ax=15h; dx=20h; bx=36h; lcall 0:721Ah`
 *                                            frame (0x15,0x20,0x36,0xF0), style 1
 *   `mov [87F6h],0x10`                       line step 16 (0x12 again at the end)
 *   `ax=16h; dx=4Bh; lcall 0:4483h`          text bounds 22..75 columns
 *   `ax=17h; dx=30h; bl=hero; lcall 0:79FEh` KAO portrait 64x80 at (184,48)
 *   x = 32h - (len(first)+len(last))/2, y=30h, message 934 `%s %s`
 *   labels: 935 (20h,40h), 936 (2Ah,50h), 937 (2Ah,60h), 938 (20h,70h)
 *   values: format DS:0xA738 `ESC C0 %3d`, then `%3d` (0xA73F…0xA757)
 *   profession: DS:0xA762[hero] -> DS:0x0A48 + 2*i (word) -> string, (21h,80h)
 *   biography: DS:0xA75C[hero] = MESSAGE.DAT record number (50..55),
 *              cursor (19h,A0h), bounds 19h..46h
 *
 * Question sub-frame 0x15D79:
 *   y = [87F4h] (+18h if [87F2h] != [87F8h]); h=30h; style=1;
 *   x = ([87FAh]-[87F8h])/2 + [87F8h] - 0Ch; w=18h; then message 947
 *   "Is this OK?" and `call 0x14169` — YES/NO frame (port/uw2_yesno).
 *
 * Module without SDL: draws into a 640x400 palette index array.
 */
#ifndef UW2_NEWGAME_H_INCLUDED
#define UW2_NEWGAME_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_common.h"
#include "uw2_dialog.h"
#include "uw2_font.h"
#include "uw2_panel.h"
#include "uw2_text.h"

/* --- near image data (DS offsets) -------------------------------------- */
#define UW2_NG_DS_HEROES      0x143Au   /* hero records (lcall 0:0x5952) */
#define UW2_NG_HERO_BYTES     0x2Au
#define UW2_NG_DS_PROF_INDEX  0xA762u   /* byte per hero: index into the table below */
#define UW2_NG_DS_PROF_TABLE  0x0A48u   /* word: DS offset of the profession string */
#define UW2_NG_DS_BIO_TABLE   0xA75Cu   /* byte per hero: MESSAGE.DAT number */
#define UW2_NG_DS_FMT_AGE     0xA738u   /* `ESC C0 %3d` */
#define UW2_NG_DS_FMT_VALUE   0xA73Fu   /* first of the `%3d` chain */

/* --- offsets in the hero record ---------------------------------------- */
#define UW2_NG_OFS_NAME       0x00u
#define UW2_NG_OFS_SURNAME    0x09u
#define UW2_NG_OFS_ATTR       0x14u     /* eight attributes in a row */
#define UW2_NG_OFS_NAV_LEVEL  0x1Cu
#define UW2_NG_OFS_BAT_LEVEL  0x1Du
#define UW2_NG_OFS_AGE        0x22u
#define UW2_NG_OFS_FLEET      0x24u
/* Hero nation/affiliation: `[0xC70E]+0x29 & 0xF` — used by citizen spawning
 * `0x8A96` to decide whether to place the blockade guard (`notes/findings/citizens.md`). */
#define UW2_NG_OFS_NATION     0x29u
#define UW2_NG_ATTR_COUNT     8u

#define UW2_NG_ATTR_LEADERSHIP 0x14u
#define UW2_NG_ATTR_SEAMANSHIP 0x15u
#define UW2_NG_ATTR_KNOWLEDGE  0x16u
#define UW2_NG_ATTR_INTUITION  0x17u
#define UW2_NG_ATTR_COURAGE    0x18u
#define UW2_NG_ATTR_SWORDPLAY  0x19u
#define UW2_NG_ATTR_CHARM      0x1Au
#define UW2_NG_ATTR_LUCK       0x1Bu

/* --- confirmation frame (0x15DD0) -------------------------------------- */
#define UW2_NG_FRAME_X        0x15u     /* 8-pixel columns */
#define UW2_NG_FRAME_Y        0x20u     /* scanlines */
#define UW2_NG_FRAME_W8       0x36u
#define UW2_NG_FRAME_H        0xF0u
#define UW2_NG_FRAME_STYLE    1u        /* `push 1` before lcall 0:0x721A */

#define UW2_NG_TEXT_LEFT      0x16u     /* `ax=16h; dx=4Bh; lcall 0:4483h` */
#define UW2_NG_TEXT_RIGHT     0x4Bu
#define UW2_NG_LINE_STEP      0x10u     /* `mov [87F6h],10h` during the frame */
#define UW2_NG_LINE_STEP_DEF  0x12u     /* returned at the end (0x15FEC) */

#define UW2_NG_PORTRAIT_X8    0x17u     /* (0x17*8, 0x30) = (184, 48) */
#define UW2_NG_PORTRAIT_Y     0x30u
#define UW2_NG_PORTRAIT_W     64
#define UW2_NG_PORTRAIT_H     80

#define UW2_NG_NAME_Y         0x30u
#define UW2_NG_NAME_CENTER    0x32u     /* x = 32h - (len(first)+len(last))/2 */
#define UW2_NG_PROF_X8        0x21u
#define UW2_NG_PROF_Y         0x80u
#define UW2_NG_BIO_X8         0x19u
#define UW2_NG_BIO_Y          0xA0u
#define UW2_NG_BIO_RIGHT      0x46u

/* --- MESSAGE.DAT message numbers --------------------------------------- */
#define UW2_NG_MSG_NAME       934u      /* `ESC C4%s %sESC C0` */
#define UW2_NG_MSG_LABEL1     935u      /* Age / Leadership / Seamanship */
#define UW2_NG_MSG_LABEL2     936u      /* Knowledge / Intuition */
#define UW2_NG_MSG_LABEL3     937u      /* Courage / Charm */
#define UW2_NG_MSG_LABEL4     938u      /* Skill / Swordplay */
#define UW2_NG_MSG_ENTER_NAME 940u      /* «Enter a new name. Select ESC…» */
#define UW2_NG_MSG_IS_IT_OK   947u      /* «Is this OK?» */
#define UW2_NG_MSG_QUIT       958u      /* «Is it OK to exit NEW HORIZONS?» */
#define UW2_NG_BIO_FIRST      50u       /* first of the biographies (DS:0xA75C = 0x32) */

/* --- question (0x15D79) -------------------------------------------------- */
#define UW2_NG_ASK_W8         0x18u     /* bx = 18h: 24 columns */
#define UW2_NG_ASK_H          0x30u
#define UW2_NG_ASK_STYLE      1u
#define UW2_NG_ASK_DX         0x0Cu     /* `sub ax,0Ch` from the middle of the area */
#define UW2_NG_ASK_NEXT_LINE  0x18u     /* +18h if the cursor is not at the start of the line */

/* --- name input (0x15FF4 + 0x2DFF:0x2FDE) ------------------------------ */
#define UW2_NG_NAME_FRAME_X   0x28u     /* frame for message window 940 */
#define UW2_NG_NAME_FRAME_Y   0x30u
#define UW2_NG_NAME_FRAME_W8  0x28u
#define UW2_NG_NAME_FRAME_H   0x60u
#define UW2_NG_NAME_MAX       8         /* `al = 8` before call 0x30DDA */
#define UW2_NG_USERNAME_BYTES 0x0Du     /* `push 0Dh` — string length in the file */
#define UW2_NG_USERNAME_LINES 2u

/* Hero record read from the image. */
typedef struct {
    uint8_t rec[UW2_NG_HERO_BYTES];     /* bytes as in the image (name input modifies them) */
    char    name[UW2_NG_OFS_SURNAME + 1];        /* copy of +0x00, NUL at the end */
    char    surname[UW2_NG_HERO_BYTES - UW2_NG_OFS_SURNAME + 1];
    unsigned hero;
    unsigned profession_index;          /* DS:0xA762[hero] */
    uint16_t profession_ds;             /* word from DS:0x0A48 + 2*index */
    char    profession[48];             /* string at that address */
    unsigned bio_message;               /* DS:0xA75C[hero] */
} uw2_ng_hero;

/* Frame tables read from the image (for comparison with the module constants). */
typedef struct {
    uint16_t label_message;   /* label message number */
    uint16_t label_x8;
    uint16_t label_y;
} uw2_ng_label;

typedef struct {
    uint8_t  attr;            /* offset in the hero record */
    uint16_t fmt_ds;          /* format address (`%3d`) */
    uint16_t x8;
    uint16_t y;
} uw2_ng_value;

typedef struct {
    uw2_ng_label label[4];
    uw2_ng_value value[8];
    unsigned     label_count;
    unsigned     value_count;
} uw2_ng_layout;

/* Module tables (code constants of 0x15DD0). */
const uw2_ng_layout *uw2_ng_layout_get(void);

/* Read the tables again from the image (check: the test compares them with the constants). */
int uw2_ng_read_tables(const uint8_t *image, size_t size, uw2_ng_layout *out,
                       uw2_err *err);

/* Read the hero record (0..5) together with the profession and biography. */
int uw2_ng_hero_load(const uint8_t *image, size_t size, unsigned hero,
                     uw2_ng_hero *out, uw2_err *err);

/* Profession string by index: DS:0x0A48 + 2*index -> DS offset of the string. */
int uw2_ng_profession(const uint8_t *image, size_t size, unsigned index,
                      uint16_t *ds_offset, char *text, size_t text_size, uw2_err *err);

/* Text state after the frame: the question sub-frame is computed from it. */
typedef struct {
    int      col;      /* DS:0x87F2 after the last character */
    int      y;        /* DS:0x87F4 */
    uint16_t left;     /* DS:0x87F8 */
    uint16_t right;    /* DS:0x87FA */
    int      step;     /* DS:0x87F6 */
} uw2_ng_text_state;

/* Draw the hero confirmation frame into an INDEX canvas 640x400:
 *   frame with tiles (style 1), portrait, name, labels, values, profession,
 *   biography. `portrait` — 64x80 indices 0..7 (may be NULL — skip),
 *   `messages` — MESSAGE.DAT bank, `hero` — record with the name (name input
 *   modifies it). Returns 1 if the frame was drawn. */
int uw2_ng_draw(uint8_t *canvas, int canvas_w, int canvas_h,
                const uw2_panel_tiles *tiles, const uint8_t *portrait,
                const uw2_font *font, const uw2_text_bank *messages,
                const uw2_ng_hero *hero, uw2_ng_text_state *state);

/* "Is this OK?" sub-frame: rectangle from the text state (0x15D79).
 * Returns 0 if the rectangle does not pass the loc_0012E check. */
int uw2_ng_question_rect(const uw2_ng_text_state *state, uw2_dlg_rect *box);

/* Draw a bank message (record `record`, all lines) from the current cursor. */
int uw2_ng_draw_message(const uw2_font *font, uint8_t *canvas, int w, int h,
                        uw2_text_cursor *cur, const uw2_text_bank *bank,
                        size_t record);

/* ---------------------------------------------------- USERNAME.DAT ----- */
/* "New Game" handler (image 0x16A9C) after party initialization:
 *   lea bx,[0CB8h] ("C:USERNAME.DAT") -> call 0x15A8E  (open, 0:0x1C = INT 21h
 *   AH=3Dh, AL=0 — READ ONLY)
 *   read(si, [0C70Eh], 0Dh)   — 13 B into the FIRST NAME field of the hero record
 *   read(si, [0C70Eh]+9, 0Dh) — 13 B into the LAST NAME field
 *   close(si)
 * So the file is not a game result but an INPUT: it pre-fills the names. The game
 * does not write it (the only `lea bx,[0CB8h]` is here; there are no wrappers
 * for writing 0:0x77 to this name). The port repeats the read if the file exists. */
int uw2_ng_username_read(const char *path, uw2_ng_hero *hero, uw2_err *err);

/* Parse the USERNAME.DAT contents (two lines of 13 B each) without a filesystem:
 * the first 13 B — first name, the next 13 — last name; they are trimmed at NUL and at the record
 * field length (8 characters + NUL). Returns 1 if at least one
 * line was read. */
int uw2_ng_username_parse(const uint8_t *data, size_t size, uw2_ng_hero *hero);

#endif /* UW2_NEWGAME_H_INCLUDED */

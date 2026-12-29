# C recovery: triage, inventory and tool findings (2026-12-28)

Status: the C-recovery campaign is active, but the triage is **not final**.
After the session 36 batch (2026-12-29), 292 functions are `codegen-match`
(`notes/c-functions.csv`);
this note records what was learned while turning the 1352-row relocated Ghidra
inventory into a reliable C-target list.

## Relocated Ghidra inventory

`notes/functions-reloc.csv` has 1352 code entries from the relocated project
`work/ghidra_reloc` (code segments 0-3). Do not treat all of them as confirmed
functions:

* 8 entries are labels rather than standalone C functions: five `caseD_*` and
  three `thunk_*` names. One thunk (`thunk_FUN_1000_3dc5`, image `0x3CA0`) is in
  the runtime region; the other seven are marked `artifact` in the current
  triage.
* Ghidra can create a function at an internal label. Example: image `0x33E0A` is
  a real runtime entry (47 incoming references), while `0x33E11` is inside its
  flow and has only a flow/data reference. The latter is not a separate C
  function. The same pattern must be checked for other adjacent entries.
* The `size` column in `functions-reloc.csv` is
  `Function.getBody().getNumAddresses()` — the number of body addresses, which
  can span several non-contiguous chunks — **not** the contiguous extent to the
  next function. The C-recovery manifest uses extents to the next function
  (including switch tables and padding); `notes/c-triage.csv` carries those
  extents.
* New helpers:
  `tools/ghidra/ExportBodyRanges.java` → `work/function-ranges.csv` (actual body
  chunks), and `tools/ghidra/ExportFunctionRefs.java` →
  `work/function-refs.csv` (incoming reference types and source code/data).
  These are needed to distinguish code from tables/data and to spot fragments.

## `data_ranges.csv`: three wrong table placements and one wrong size

The 21 jump-table rows are not all at the addresses recorded there. The
CS-relative displacement is relative to the **segment base**; the following
rows need correction (Ghidra addresses):

| Row | Current | Correct |
|---|---|---|
| `jt_s0AF07` | seg 0, addr `0x108CC` | seg 1, addr `0x2050C` (table image `0x1050C`; switch site `0x10507`) |
| `jt_s1BB0A` | seg 1, addr `0x2275F` | seg 2, addr `0x3110F` (table image `0x2110F`; switch site `0x2110A`) |
| `jt_s2DBE8` | seg 2, addr `0x337ED` | seg 3, addr `0x431ED` (table image `0x331ED`; switch site `0x331E8`) |
| `jt_00443` | size 12 | size 10 (5 words; the switch does `cmp bx,4`) |

Other rows are at plausible addresses, but all table sizes should be checked
against the switch comparison bound.

**Applied (session 33):** all four corrections above were written to
`notes/data_ranges.csv`. The audit of the other 17 rows against the `cmp`
bounds found one more error: `jt_24413` was 20 B (10 words) but the switch is
`cmp ax,8`, i.e. 9 words / 18 B; word 9 (0xC02A) is the first instruction of
case 0 (image 0x24425) and also looks like a code address. `jt_24413` is now
18 B. The stage-1 monolith was regenerated from the corrected tables and stays
**A1–A5 green** (SHA-256 `6a02745af59b9a95918b42c2e5f8fe249a05f2d48bb33a6d54599536cb1a3eeb`).
The three relocated rows also confirmed their switch sites:
`0x10507`, `0x2110A`, `0x331E8`.

## Switch sites found by direct scan

Scanning the image for `jmp word ptr cs:[bx+disp]`, followed by validation of
the table words, gives **21 switch instructions in 18 functions**. These are the
true C/switch candidates (not the functions that happen to contain the table
bytes):

`0x44D` (site `0x471`), `0xFC4` (`0x11F7`), `0x4005` (`0x4020`),
`0x4790` (`0x47A2`), `0x6200` (`0x625B`), `0x83DC` (`0x860C`),
`0xE4DB` (`0xE523`, `0xE58B`), `0x104C5` (`0x10507`), `0x1E07A` (`0x1E44B`),
`0x210AC` (`0x2110A`), `0x243FE` (`0x2440E`, `0x24486`),
`0x274A5` (`0x275E8`), `0x29EE4` (`0x29EF9`), `0x29FC9` (`0x29FDA`),
`0x3313E` (`0x331E8`), `0x33607` (`0x33626`), `0x340DB` (`0x34117`, `0x3414F`),
`0x355C3` (`0x355FC`).

`0x4005` (`kbd_dispatch_scancode`) is already recovered. A switch table is not
proof that the function is C: `0x44D` is a near assembly helper (no frame, it
uses the caller's BP, returns near, and contains port/string/loop code), and
`0xFC4` has a C-like frame but no `mov sp,bp` and uses `lodsb`/`stosb`; both
must not be blindly placed in the C list.

## Runtime boundary

Runtime matching is not limited to the 27 functions with matched modules.
The contiguous runtime section starts at image `0x3344` (`__astart`) and ends
at `0x3FE8`; all 32 function starts in `[0x3344, 0x3FE8)` are runtime entries.
`0x3FE8` itself is a game thunk to `kbd_key_available`; `0x3FEE` starts the
recovered keyboard code. The current triage therefore uses 32 runtime entries,
not 27.

## Current triage draft

`notes/c-triage.csv` is a corrected draft, not a final C list. It is generated
by [`tools/ctriage.py`](../../tools/ctriage.py). After session 33 it has classes:
`recovered-C` (195), `runtime` (32), `asm-known` (15: 14 keyboard/mouse/EMS
wrappers plus `palette_set_color`), `artifact` (7), `switch-candidate` (17) and
`unknown` (1086). The `size` column is the extent to the next inventory entry,
bounded by the code-segment end. The generator reproduces the earlier draft
exactly apart from newly recovered rows.

Further C/asm work needs to use the real body chunks and reference evidence.
A quick rule pass over body chunks (before full artifact cleanup) gave roughly
787 `C-frame-movsp`, 353 `C-leaf-game`, 62 `asm-lowlevel`, 33 `asm-bp-noframe`,
21 `C-frame-bp`, 10 `frame-unused`, 8 `low-noframe` and 7 `C-inline-asm`
functions, but these numbers are not a verified target list. In particular,
some `frame-unused` entries are C functions whose epilogue is in a missing
body chunk; use full spans/control flow, not only the first chunk.

## External decompilers checked

### Kuna (Noelo-Lab) v1.1025

Kuna opens a DOS MZ and 16-bit real mode directly. Kuna uses a `0x10000` image
base, so our image `0x3FEE` is Kuna `0x13FEE`.

* `kuna functions uw2_orig\MAIN.EXE` works and reports 1166 functions.
  Comparing by image offset with our 1352-entry inventory: 1110 common,
  56 Kuna-only, 242 ours-only. Kuna-only addresses need review; for example
  `0xFC40` is a real missed entry, while `0x3EB1` is inside `FUN_1000_3dee`.
  Kuna misses many data-pointer functions (for example `0x0B5C1`, a menu
  handler, is not in its function list and must be seeded with
  `--define-function`).
* Kuna's 16-bit decompilation is useful for reading but not reliable enough
  for exact recovery: `kbd_flush_buffer` came out correctly; `kbd_dispatch`
  recovered the switch cases but with register/type artifacts; `menu_print`
  lost its conditions and string arguments; `menu_action_307` acquired false
  `0x3dff` arguments and lost the `0x307` argument.
* `kuna functions --summary` refuses MZ (`no object-file view`), while
  `functions` and `decompile` work.
* Verdict: use as a second decompiler and a source of function candidates;
  do not use it as the proof of original C.

### Zword v0.2.6

Zword 0.2.6 does not support raw DOS MZ (an MZ without NE/LE/LX is routed to
the PE path and fails with “MZ file without a PE signature”). DOS MZ support is
an open PR (#131), not in the release. Even that PR leaves `retf`, `int`,
`in/out`, string/loop operations and most far-call behavior unsupported, so it
is not suitable for this binary.

## Next steps

1. Finish the C/asm classification of the 1086 `unknown` entries using body
   chunks (`work/function-ranges.csv`), reference evidence
   (`work/function-refs.csv`), `mov sp,bp`/frame rules and decompiler checks;
   remove/merge remaining internal-label splits and merge Kuna's 56 extra
   candidates after manual verification. Produce the final C-target list.
2. Recover the next C cluster with `tools/ccheck.py`. Good candidates are the
   functions adjacent to the recovered clusters; note that functions taking
   pointer arguments in BX are `_fastcall` (see below), and that a C module's
   functions that call each other must be recovered in the same C file.
3. Keep original assembly helpers in ASM and do not add port test modules.

## C recovery results (session 33)

One hundred eighty-eight more functions are `codegen-match` (195 total):

* `src/main/c/yesno.c` — `yesno_dialog` (0x0BB68, 85 B): saves the dialogue
  text state (DS:0x87F2/F4/F8/FA), sets the text area to cursor (0, 200),
  left 0, right 0x4F, calls `FUN_2000_4169` (far `0FC4:4529`, the YES/NO
  question) and restores the state. The 86 B inventory extent includes a
  0x00 padding byte at 0x0BBBD.
* `src/main/c/util.c` — the utility cluster (10 functions): `str_copy` (0x04AF0),
  `str_cat` (0x04B08), `str_len` (0x04B28), `min` (0x04B54), `toupper` (0x04B37),
  `abs_val` (0x04B4E), `max` (0x04B5B), `rand` (0x04B66), `rand_range` (0x04B98)
  and `sign` (0x04BB2); plus the mouse cluster (`set_mouse_bounds` 0x04BC4,
  `mouse_init` 0x04C1B, `mouse_show` 0x04CA3, `mouse_hide` 0x04CBB,
  `left_button` 0x04D49, `right_button` 0x04D80, `mouse_get_delta` 0x04DB7,
  `mouse_set_event_mask` 0x04DF6, `mouse_driver_config` 0x04E24, `mouse_clicked`
  0x04E52, `mouse_status` 0x04E66; 22 functions total with `mouse_set_xy`
  0x04D18; `mouse_get_xy` 0x04CCE is still open).
* `src/main/c/records.c` — 17 `_fastcall` near-data table-record accessors plus `cargo` and `capacity` (19 functions)
  (image 0x05938–0x05A32): `country_record` (DS:0x12FE, 0x20), `fame_record`
  (0x13DE, 0x0E), `hero_record` (0x143A, 0x2A), `npc_record` (0x27EA, 0x18),
  `waitress_record` (0x29CA, 0x10), `fleet_record` (0x2C08, 0x85),
  `provisions_record` (0x5066, 0x1E), `record_5516` (0x5516, 0x09),
  `ship_slot` (0x59AC: for i<10 `current_fleet + 0x2B + 9i`, else
  DS:0x54BC + 9i), `ship_record` (0x5624, 0x18), `shiptype_record` (0x5C3C,
  0x0C), `port_record` (0x5D68, 0x14), `portmeta_record` (0x6790, 0x25),
  `market_record` (0x7604, 0x80), `warehouse_record` (0x7C84, 0x08),
  `discovery_record` (0x7C9C, 0x07), `item_record` (0x7F58, 0x16).
  Power-of-two strides compile to `shl ax,cl`; the others to
  `mov al,stride; mul byte ptr [bp-2]` with a small frame.  The table bases
  are declared `extern char[]` and the link-time offsets are verified as data
  fixups; `current_fleet` is the near pointer at DS:0xC76E.
* `src/main/c/strutil.c` — `str_cmp` (0x049BE, 34 B) and `mem_set` (0x04A0E,
  31 B).  `str_cmp` returns `(unsigned char)*s1 - (unsigned char)*s2`; the
  `mem_set` fill argument must be `char`, otherwise MSC keeps it in DL and
  emits a frameless 16-byte function instead of the image's 31-byte frame.
* `src/main/c/citizens.c` — `is_night` (0x05E9A, 21 B; returns 1 when
  `[DS:0x737]` is outside `0x0C..0x3C`) and `is_outside_view` (0x05F7E, 40 B;
  returns 1 when the point is outside the 23×23 view at DS:0xE38/0xE3A).
* `src/main/c/barcolors.c` — `set_bar_colors` (0x0923F, 8 B; writes the two
  words at DS:0xBF3A/0xBF3C).
* `src/main/c/ui.c` — `field_nibble` (0x0D3D3, 8 B; `p[0x0D] >> 4`),
  `ptr_9c62` (0x0D3DB, 19 B; `0x9c62 - ((nibble & 1) << 3)`), `ptr_9c5a`
  (0x0D3EE, 15 B; `(char *)0x9c5A + ((nibble & 1) << 3)` — the pointer base
  makes MSC emit `add ax,0x9c5a` instead of `sub ax,0x63a6`), `in_rect_52x48`
  (0x0D48A, 25 B; `0 <= x < 0x34 && 0 <= y < 0x30`) and `check_ge_50`
  (0x0D533, 12 B; `x >= 0x32`, unsigned).
* `src/main/c/charcheck.c` — `check_gt_60` (0x2D71A, 11 B; `AL > 0x60`).
* `src/main/c/timecheck.c` — `time_invalid` (0x1B00E, 28 B; 1 when
  `cur_month`/`cur_day`/`time_tick` at DS:0x735/0x736/0x737 is >= 0xF0).
* `src/main/c/gold.c` — `spend_gold` (0x25BFD, 38 B; unsigned 32-bit compare
  against DS:0x1432, subtract, call 0x08745) and `gold_capped` (0x2ED30, 24 B;
  `(long)gold > 500 ? 500 : (long)gold`).  `gold` is declared `unsigned long`;
  the cap function casts to signed long.
* `src/main/c/fields.c` — `set_field_13` (0x19249, 11 B;
  `p[0x13] = (p[0x13] & 0xF6) | 6`).
* `src/main/c/text.c` — `set_text_bounds` (0x04483, 24 B; clamp left/right to
  0x4F), `reset_text_bounds` (0x044B4, 10 B), `set_text_color` (0x044E2, 9 B;
  store if `<= 7`, unsigned compare) and `copy_glyph` (0x044FB, 39 B; copies
  16 bytes from the 8×16 font table DS:0x865A through the `_fastcall` helper
  `mem_move` at 0x049E0, which is an extern far call between two modules).
* `src/main/c/ui.c` additions — `field_14` (0x0D1D5, 12 B; byte
  `(*pp)[i + 0x14]` via a pointer-to-pointer) and `entry_active` (0x0D2E4,
  30 B; active when the pointer at p+2 is non-null, the word at *q is non-zero,
  q[2] is non-zero and p[0xC] has no 0x40 bit).
* `src/main/c/text.c` addition — `const_2228` (0x0444C, 4 B; returns 0x2228).
* `src/main/c/palette.c` — `palette_slot_for_tick` (0x193A0, 20 B;
  `palette_slot_table[time_tick / 12]`, table DS:0xA88A).
* `src/main/c/seg2_helpers.c` — `same_key` (0x232D6, 26 B; two 4-byte keys)
  and `has_goods` (0x25170, 26 B; 1 when any of the five bytes at +0x16 is not
  0xFF; requires the unsigned-char comparison to get `cmp byte`).
* `src/main/c/seg3_helpers.c` — `bucket13` (0x2F0B4, 19 B;
  `min(10, x % 13 + 1)`) and `index_from_ptr` (0x36138, 20 B; `(p - table_c0d6)
  / 7` or -1, with the DS:0xC0D6 symbol so MSC emits `sub ax,0xC0D6`).
* `src/main/c/windows.c` — six `0x756C` window wrappers: `message_window`
  (0x1E872), `question_window` (0x1ED89), `scrap_question_window` (0x1F3D6),
  `narrow_window` (0x1F59E), `item_msg_window` (0x29D6F) and `window_31024`
  (0x31024).  MSC pushes the 4th stack argument before the 5th, and the image
  pushes h then style, so the recovered prototype order is (col, y, w, h, style).
* `src/main/c/draw.c` — `draw_graph_record` (0x10456, 22 B; calls the GRAPH.DAT
  blitter 0x58B7 with (x 0x78, y 0x20, record)) and `draw_frame_pair` (0x1048E,
  21 B; two far calls with the same pointer in BX).
* `src/main/c/kbd.c` addition — `kbd_poll` (0x03FE8, 6 B; translated-far-call
  thunk to the assembly kbd_key_available at 0x2A7F).
* `src/main/c/seg1_calls.c` — `print_msg_1d1` (0x147F7, 14 B; message arg+0x1D1
  via the far print helper 0x4977, returns 0x0E), `clear_palette_invert`
  (0x15D67, 17 B), `call_3501` (0x16D38, 10 B), `randomize_field_3` (0x178E5,
  22 B; p[3] = rand_range(3)), `min_square` (0x1B7FC, 24 B; unsigned char m =
  min(x,0x12); m*m*30) and `print_fleet_number` (0x147E7, 16 B; "%4d" at
  DS:0xA5DC through 0x4977, returns 4).
* `src/main/c/seg2_calls.c` — `window_721a` (0x1EFBE, 22 B; 0x721A's style
  parameter is `char`, so MSC pushes it with `mov al,1`), `call_0a6f`
  (0x21A21), `call_0ad1` (0x21A30), `call_0b33` (0x21A3F) (three cdecl
  forwarders), `fade_daily` (0x2948B, 11 B; daily_flags |= 0x80, fade to
  black) and `show_treasure_map` (0x2A2BC, 8 B; zero-extended byte arg to
  the far treasure-map function 0x1DA8C).
* `src/main/c/seg3_calls.c` — `fill_center` (0x2EDB0, 29 B; fill (32,16,26
  columns,88,7) via cdecl 0x0906), `trim_hero_stat` (0x31387, 28 B; hero
  record +0x1B -= min(byte,0x1E)), `print_panel_marker` (0x32151, 10 B;
  prints DS:0xBC98) and `fill_panel` (0x3215B, 29 B; fills the current panel
  rectangle via 0x0906).
* `src/main/c/anim.c` — `wait_mouse` (0x057BE, 23 B; mouse Int 66h 0xF101 /
  0xF100 loop), `anim_1` (0x057D5), `anim_2` (0x057E7), `wait_key_loop`
  (0x057FD, 68 B; polls the 0x3FE8 thunk, kbd_get_key and mouse buttons
  Enter/Esc/0) and `anim_3` (0x05841).  The 0x57FD key check uses the 0x3FE8
  kbd_poll thunk, not the assembly 0x2A7F directly.
* `src/main/c/misc.c` — 36 helpers: `input_type` (0x1303E; mouse button 0x4E52
  -> 1, kbd_poll -> 2, else 0), `draw_frame_pair_2` (0x0F6FD), `set_hero_pointers`
  (0x15D4E; hero_record_ptr and current_fleet), `add_gold` (0x25C23; signed long
  gold, cap 600000000), `show_msg_3ac` (0x15FF4), `enter_game` (0x16D25;
  current_port == 0xFF ? 0x8276 : 0x8B01), `redraw_panel_portrait` (0x323EA),
  `redraw_panel_sprite` (0x3240B), `show_hero_stat` (0x2DD54), `max_name_length`
  (0x136D3; `str_len(*names++)` form), the row string helpers `print_ship_name_s`
  (0x1435D), `print_ship_name` (0x14421), `print_mate_name` (0x1444B),
  `print_mate_name_2` (0x1452A), `print_port_name` (0x1450F),
  `print_instance_name_14` (0x143FD), `print_goods_name` (0x1471A),
  `print_wood_name` (0x14765), `print_ship_type_name` (0x14782),
  `print_weapon_name` (0x1479F) and `print_item_name` (0x14737).
  MSC compiler-state notes: the mate-name helpers swap DI/SI when the order of
  functions changes, so misc.c keeps the tested order; strings must be char[]
  (char* makes MSC load the pointer from DS instead of using its address);
  `print_item_name` must be written as two if/else calls (MSC merges them into
  one shared lcall with lea, 46 B; the ternary form is 44 B).
* `src/main/c/misc.c` (36 functions in total) additions — `scrap_ship`
  (0x1F484; ship_slot + 0x5B3F + slot[8]=0x10), `capital_nation` (0x1B08C;
  returns 0x8000|country when country_record[i][0xA] == current_port),
  `show_graph_22` (0x1B1D2), `print_number_3d` (0x2B7D3; sets text bounds and
  prints `fmt_b792` with a zero-extended byte), `gold_action` (0x2A39E; early
  returns, shared lcall tail), `waitress_timers` (0x19336; int loop index,
  unsigned-char byte comparisons), `waitress_stat` (0x32C8F; 16-bit sum then
  min), `call_driver_15` (0x32380), `set_view_flag` (0x21175), the world-map
  pair `draw_world_hero` (0x1AE18) and `draw_world_hero_fade` (0x20CE2) and
  `lock_view_a/b/c/d` (0x10F44/0x10F73/0x10FA2/0x10FD1; local pointer chain
  p+step, p+2*step, p+3*step).
  MSC notes: a home-slot save/reload (`push ax; ...; mov ax,[bp-N]`) appears
  when the parameter is `int` (set_view_flag) but not `unsigned char`;
  0x147BC needs the same effect and remains unrecovered.  `capital_nation`
  needs an unsigned-char compare to avoid sign-extension; `waitress_timers`
  needs unsigned-char comparisons and `for (i=0; i<0x1e; i++, p+=0x10)`;
  `waitress_stat` needs the sum as int before min; `gold_action` needs the
  early-return form, not an if/else assignment to a code variable.
* `src/main/c/handles.c` — `close_handles` (0x15BAC, 51 B; five cdecl calls to
  0x30 for handles 0x5DA, 0x5D8, 0x5DC, 0x5DE, 0x5E0).
* `src/main/c/misc2.c` — `clip_action_a` (0x2185C, 44 B) and `clip_action_b`
  (0x21888, 48 B): call 0x0A6F/0x0AD1 with (x,y,z) when the point is inside
  DS:0xB00C..0xB012.  The two functions differ in comparison operand order
  (constant-left vs variable-left); MSC's operand order must follow the image.
  Also `call_2aca_8a` (0x346B2, 16 B) and `call_2aca_8b` (0x34B73, 16 B):
  FUN_2000_2aca() then FUN_2000_5544(0x8A/0x8B, v).  All extern declarations
  in misc2.c must precede the functions (moving close_handles into the same
  file flips the clip functions through the compiler state).
* `src/main/c/misc3.c` — `find_port_record` (0x1B7C2, 58 B; 0x14-stride port
  table search by two leading words), `refresh_capacity` (0x197E0, 48 B;
  provisions_record(0) then 0x5ADF for slots with (byte+8 & 0x30) == 0x10),
  `show_hero_face` (0x264CB, 47 B; hero+0x29 & 0xF -> 0x7C8F + message
  0x19A+v + 0x4638), `building_message` (0x27A6C, 36 B; building+0xC > 0x50
  selects message current_port+0x282 else 0x193) and `set_drive_letters`
  (0x15B3C, 55 B; default drive + 'A' into DS:0xCF4 filename pointers and
  globals 0x8D6/0xC1C, flag 0x5D6=1).
* `src/main/c/math.c` — `div_gold` (0x32925, 42 B; `ptr_612[i] = gold /
  10000L`, compiler calls __aFldiv at 0x36F2) and `shift_scenario` (0x329C1,
  37 B; `ptr_612[i] = scenario_value >> 8`, compiler calls __aFlshr at 0x38EA;
  __aFlshr was added to notes/rt-match.csv).
* `src/main/c/misc4.c` — `goods_category` (0x24894, 35 B; first DS:0x986[i] >
  goods else 0), `copy_palette` (0x097BC, 27 B; 48 bytes from BX to DS:0x9052),
  `adjust_shares` (0x1F264, 51 B; +/- shares[3] with borrow/carry) and
  `closed_window` (0x1B203, 52 B; window 0x756C(0x1C,0x30,0x14,0x30,0) +
  message 765 + 0x4278 + 0x7690 + 0x4CA3).  Semantics from port/ comments
  (uw2_list.c, palette-fade.md, port-screen.md).
* `src/main/c/records.c` additions — `cargo` (0x05A8A, 85 B; water/10+food/10+
  wood+cannonballs+non-0xFF goods; needs `(unsigned char)` on the presence byte
  and an `unsigned char i` loop) and `capacity` (0x05ADF, 38 B; cargo +
  byte[6] + word[slot]; group as `c += p[6]; return c + *(int *)p`).  The file
  now has 19 functions.
* `src/main/c/util.c` mouse additions — `set_mouse_bounds` (0x04BC4, 87 B),
  `mouse_init` (0x04C1B, 136 B), `mouse_show` (0x04CA3, 24 B), `mouse_hide`
  (0x04CBB, 19 B), `left_button` (0x04D49, 55 B), `right_button` (0x04D80,
  55 B), `mouse_clicked` (0x04E52, 20 B) and `mouse_status` (0x04E66, 41 B; the
  50 B inventory extent also covers a separate 9-byte loop at 0x04E8F that is
  not a functions-reloc entry).  Calls: `_int86`/`_int86x` (runtime 0x35C4/
  0x3644), `FP_SEG`/`FP_OFF` (no `MK_FP` in MSC 6.0), `unsigned char far *p`
  so `*p == 0xcf` is a byte compare; `left_button`/`right_button` need
  `if (mouse_flag != 0) { ... return ...; } return 0;`; appending the cluster
  after the ten utility functions keeps the compiler state.
* `src/main/c/textstate.c` — `save_text_state` (0x04F25, 45 B) and
  `restore_text_state` (0x04F52, 43 B): copy the seven text-state globals
  DS:0x87F2/87F4/87FE/87FF/8800/87F8/87FA to DS:0xC200/0xC202/0xC1F2/
  0xC1DA/0xC772/0xC1A6/0xC170 and back.
* `src/main/c/misc5.c` — `calc_rating` (0x112C4, 27 B), `check_type6` (0x1797F,
  26 B; `_pascal`, public `CHECK_TYPE6`), `hash_xy` (0x22BE0, 22 B), `const_one`
  (0x311CC, 4 B), `dec_c1c0_27` (0x3426F, 23 B), `set_rect` (0x3556A, 31 B),
  `reset_c785` (0x35818, 15 B), `set_bd9a` (0x363F8, 4 B).
* **New convention:** `_pascal` is real in this code base: `check_type6`
  accesses its pointer at [bp+6], callee-cleans with `retf 2`, and its OMF
  public is uppercase (`CHECK_TYPE6`); the manifest uses that uppercase name.
* `src/main/c/misc6.c` — `fill_far` (0x0D1B3, 34 B; far-pointer byte fill;
  loop condition `count != 0`) and `check_range` (0x179BF, 21 B; four-argument
  `_fastcall` predicate, value in DX).
* `src/main/c/stubs.c` — 16 empty one-byte functions (empty C `retf` stubs):
  noop_4e50, noop_4e51, noop_5d78, noop_b10a, noop_b10b, noop_463a..noop_4642
  (nine consecutive far-pointer table entries), noop_57b6, noop_57b7.  All are
  referenced by near/far calls or far-pointer tables.  noop_57b7 is 1 B in
  functions-reloc; the c-triage extent of 2 B includes the following unlisted
  retf byte.
* **Not recovered in this pass:** `0x17999` (38 B) and `0x179D4` (54 B) are
  close but MSC spills the pointer into BX / changes branch layout (42/56 B).
* `src/main/c/misc7.c` — `in_rect` (0x0BD45, 49 B; 13x12 hit test against
  DS:0xA069/0xA06A) and `tax_free_permit` (0x248B7, 44 B; item 0x23+type in
  DS:0x2BE9).
* `src/main/c/misc.c` addition — `reset_input` (0x1306F, 22 B; 37 functions).
* `src/main/c/windows.c` additions — `use_rats` (0x2A00D, 44 B), `use_scurvy`
  (0x2A096, 44 B); 8 functions total.
* `src/main/c/misc.c` addition — `get_command` (0x13098, 71 B; switch on
  `(unsigned char)input_type()`, mouse_input_flag, mouse_status, kbd_get_key).
* `src/main/c/misc8.c` — `set_record_type` (0x1921E, 43 B).
* `src/main/c/misc9.c` — `menu_display` (0x20CAE, 52 B; list_count = items,
  max_name_length + FUN_2000_3e31(..., names, 1)).
* `src/main/c/windows.c` addition — `hero_commands_ship` (0x1E9AA, 99 B); 9 functions.
* Names added: mouse_input_flag (DS:0xA556), view_lookup (DS:0xA60).
* **Not recovered in this pass:** `0x17A0A` (71 B; C forms compile to 70/75/78 B),
  `0x05D7E` (75 B; the C form compiles to 70 B and strength-reduces the table walk).
* **Unlisted code:** `0x130DF` (38 B, immediately after get_command) looks like a
  complete C function (disk reset 0x29F5, kbd_flush_buffer, reset_input, then a
  get_command loop until 0x1b/0x30/0x0d), but has no functions-reloc row and is not
  registered.  `0x246D0`/`0x246E9` are one dispatcher split at the `lcall [bp-4]`.
* **Likely original ASM (not C):** `0x16073` (six KAO portraits from DS:0xA710,
  50 B), `0x2A75E` (pick from the 0x73A index array, 47 B), `0x12F9C` (20-byte
  item list, 38 B), `0x12C01` (30-byte crew list, 40 B), plus `0x12ACA`
  (occupied-ship list), `0x12BD2` (roster with hero) and `0x12F4B` (portmeta
  list): all compute index*2/index*4 with SHL every iteration; MSC strength-reduces
  the equivalent C forms to pointer loops.  goto/do-while/struct/constant-pointer
  variants did not reproduce them.  port/ has their exact semantics
  (uw2_select.h, uw2_list.c, port-screen.md).
* **Not recovered in this pass:** `0x5B05` (ship_load, 58 B; the C form compiles
  60 B because MSC puts the table index in AX then copies to BX), `0x34E97`
  (8 B setter for discovery number, needs same-module `0x34D7D`, 117 B) and
  `0x29D47` (40 B item-card wrapper, needs same-module `0x29BE4`, 355 B),
  `0x4CCE` (mouse_get_xy, 74 B; C gives 72 B because MSC loads mouse_offset
  before r.x.cx/r.x.dx) and the 9-byte loop at 0x04E8F (inside `0x4E66`'s 50 B
  inventory extent, not a functions-reloc entry).
* **Not recovered in this pass:** `0x147BC` (discovery name, 43 B).  Its C
  compiles to 39 B; the image saves the parameter into a home slot at
  [bp-0x128] and reloads it (`push ax; ...; mov ax,[bp-0x128]`), which no tested
  local/volatile/variant reproduced.
* **Not recovered yet:** `mem_move` (0x049E0, 46 B) and `str_to_int` (0x04A2D,
  93 B).  Their C forms (`if (dst < src)` copy loops; unsigned atoi with a
  `switch` on the sign) produce the right size and mostly the right bytes, but
  differ in branch layout (`jb`/backward-first vs `jae`/forward-first) and in
  the digit-loop register allocation (`mov cl,[si]`/AX accumulator vs
  `mov cx,ax` + `lodsb`/CX accumulator).  This looks like the same compiler
  state/allocator effect as `min`; the images are semantically equivalent.
  Also blocked: `clamp_text_cursor` (0x04450, 51 B) and its callers
  `set_text_x`/`set_text_y`/`set_text_pos` (0x044BE/0x044C6/0x044CE).  The
  image clamps the globals in AX and stores once; the current C form emits
  direct memory stores (57 B instead of 51 B), and moving the function within
  the file does not change it.  The callers cannot be recovered without the
  same-file definition of `clamp_text_cursor` (they use push-cs/near calls).

Findings from this cluster:

* **Calling convention:** these utilities are `_fastcall` (OMF publics
  `@name`). Word arguments arrive in AX, the second in DX; pointer arguments
  arrive in BX. The attribute must be placed after the return type for
  pointer-returning functions (`char * _fastcall str_copy(...)`); `__fastcall`
  is not the MSC 6.00A spelling.
* **Intrinsic names:** MSC 6.00A refuses to define `strcpy`, `strcat`, `strlen`
  and `abs` ("intrinsic function, cannot be defined"). The recovered C uses
  `str_copy`, `str_cat`, `str_len`, `abs_val`; function names do not affect
  code generation.
* **PRNG:** `rand` computes `seed = seed * 0x41C64E6D + 0x3039` (32-bit, seed at
  DS:0xC1CC/0xC1CE in BSS) and returns `(seed >> 16) & 0x7FFF`; the long
  multiply is the MSC runtime helper `__aFulmul` (image 0x0378C,
  `notes/rt-match.csv`). `rand_range(n)` returns 0 for n==0 and otherwise
  `rand() % n`; it calls `rand` with a same-module near call.
* **Unreferenced code:** image 0x04B8E..0x04B97 (10 B, `mov [0xC1CC],AX;
  mov word [0xC1CE],0; RETF`) is a seed setter that is not referenced by any
  call, jump or data pointer in the image. It is not a functions-reloc entry;
  it is kept for a later pass.
* **MSC compiler state quirk:** the same C function can compile to different
  (semantically equivalent) bytes depending on the accumulated compiler state
  from earlier functions in the translation unit. For `min`, the compiler picks
  either `cmp ax,dx; jbe; mov ax,dx` (the image) or `cmp dx,ax; jae; mov ax,dx`
  (also min). The source file's function order is therefore a free parameter
  for reproducing the image: the order `str_copy, str_cat, str_len, min,
  toupper, abs_val, max, rand, rand_range, sign` gives codegen-match for all
  ten. A byte mismatch of this kind does not prove a different C source.

### ccheck changes (session 33)

* `@name` fastcall publics are found; extern names with a leading `@` resolve
  through the name tables (`rand`).
* Runtime symbols are resolved from `notes/rt-match.csv` (`__aFulmul`).
* DS targets may lie in BSS up to DS:0xC790 (the PRNG seed at DS:0xC1CC).
* A `long` near-data reference carries its +2 addend in the object bytes; the
  expected value now includes it.

### Provisional classification pass (session 33)

`tools/cclassify.py` reads the triage, `work/function-ranges.csv` and the
image, disassembles the body chunks of each `unknown` function and applies
frame/low-level rules.  It writes `notes/c-classes.csv` with evidence.  With
195 recovered functions the 1086 unknown rows are: **c-frame 723,
c-frameless 239, c-frame-bp 46, asm-bp-noframe 30, frame-lowlevel 26,
asm-lowlevel 20, c-frame-inline-asm 2**.  These are leads, not proof: a
`frame-lowlevel`/`c-frame-bp` entry may be a DOS wrapper or a C function with
inline assembly; the further classification still needs block/control-flow
inspection, the reference exports and decompiler checks.

## Session 35 results (2026-12-28)

Fifteen more functions are `codegen-match`: `update_relations` (image 0x1777F,
308 B) and `set_country_relation` (image 0x178B3, 50 B) in
`src/main/c/country.c`; `spread_bits_16` (image 0x04522, 27 B) and
`expand_bits_16` (image 0x0453D, 65 B) in `src/main/c/text.c`; and
`copy_10_bytes` (image 0x0E04E, 38 B) in `src/main/c/buffers.c`; and
`sum_node_values` (image 0x0F307, 36 B) and `set_node_field` (image 0x0F3DC,
52 B) in `src/main/c/nodes.c`; and `set_hit_xy` (image 0x0F584, 73 B) in
`src/main/c/hitrect.c`; `copy_hero_to_buffer` (image 0x1601D, 42 B) and
`copy_buffer_to_hero` (image 0x16047, 44 B) in `src/main/c/namebuf.c`; and
`parse_digits` (image 0x0409F, 53 B), `map_edge` (image 0x099BB, 54 B),
`is_vowel` (image 0x102E1, 49 B), `update_duel_value` (image 0x11348, 47 B)
and `is_century_nonleap` (image 0x15ADD, 56 B) in
`src/main/c/shortfuncs.c`.  The near
calls link the functions of the original module: `0x17B32` ->
`0x1777F`/`0x178FB`/`0x17A51`, and `0x178FB` -> `0x178B3`/`0x178E5`.
`randomize_field_3` (0x178E5) was already recovered in `seg1_calls.c`;
`0x178FB` remains open.  `update_relations` was recovered from the disassembly
(two country loops, `abs_val`/`rand_range`, fame and country records).

Current counts: 262 recovered-C, 17 switch-candidates, 15 asm-known, 32
runtime, 7 artifacts, 1019 unknown.  Over the 1019 unknown rows the
classification is c-frame 689, c-frameless 206, c-frame-bp 46,
asm-bp-noframe 30, frame-lowlevel 26, asm-lowlevel 20, c-frame-inline-asm 2.
`notes/names.csv` has 290 entries.  Stage-1 remains A1–A5 green with the
same SHA-256 `6a02745af59b9a95918b42c2e5f8fe249a05f2d48bb33a6d54599536cb1a3eeb`.

The session-35 batch 2 adds 29 more `codegen-match` functions (27 batch-30
functions plus `0x19254` and `0xD4F2`); the remaining 30th (`0xD53F`) and the
open near-misses are stubbed in `src/main/worked/` with target asm comments.

The session-35 batch 3 adds 23 more `codegen-match` functions: the int 0x66
driver wrappers `int66_ah2`/`int66_ah3`/`int66_ah4`/`int66_ah5`/`int66_ah6`
(0x095D0/0x095F7/0x095A9/0x09626/0x096C2), `read_far_word_61a` (0x32CCB),
`wait_mouse_tone` (0x09504), `find_free_c0d6` (0x3614C), `avg_port_meta`
(0x1B0C0), `pick_hero_from_list` (0x1D3A9), `pick_sailor_list86` (0x270B7),
`meet_sailor_action` (0x29299), `hire_sailor_action` (0x292A2),
`ship_index_by_ptr` (0x0E944), `ship_list_loop` (0x0AC13),
`show_port_message` (0x1BBC1), `menu_check_9c4e` (0x0A13F), `window_c1a8`
(0x0C1A8), `window_7c8f` (0x07C8F), `draw_commands_panel` (0x110CC),
`set_object_pos` (0x23938) and `show_year_value`/`show_day_value`
(0x06ED3/0x06F16) in `price_text.c`.  The int 0x66 wrappers use the same
14-byte `union regs` layout as `util.c` (`struct WORDREGS` with `cflag` at
+0xC) and the runtime `_int86`/`_int86x`; `0x95F7` needs
`((unsigned)_int86(...) & 0xff) != 0` for its `sub ah,ah; cmp ax,1; sbb; inc`
return idiom.  The year/day helpers call `show_text_right_4f` inside the same
module (push cs; call near), so the old `show_text_right_4f.c` and
`show_currency_table.c` are merged into `price_text.c`.

Open near-misses:

* `0x178FB` (132 B): a local `unsigned char type` form reaches the target
  size but has frame 4 versus 2 and different branch orientations; the
  ternary form is 141 B.  Compiling the recovered `0x1777F` before it did not
  change this; the exact local/condition form or fuller original-module
  context remains open.
* `0x17A0A` (71 B): a volatile cast on the condition gives 71 B but frame 4;
  direct ternary 72 B; local forms 75/78 B.  The target uses a byte local and
  no extra frame.
* Text/list state-blocked clusters: `clamp_text_cursor` (0x04450, 51 B; forms
  50/58 B; wrappers 0x044BE/0x044C6/0x044CE match but need the clamp in the
  same file), `mem_move` (0x049E0, 46 B; only `jb` vs `jae` branch orientation),
  and the roster/item list filters `0x12BD2`/`0x12C01`/`0x12F9C`/`0x1300B`
  (1-2 B off; strength reduction/register allocation); `0x12ACA` (63 B) is
  73 B in the same module, with `0x129FB` (207 B) preceding it.
* `update_hit_rects` (0x0F5CD, 33 B) calls the recovered `set_hit_xy`; its
  4-record loop is transformed by MSC to a pointer-end loop (31 B; while
  form 31 B, do-while/goto 29 B, pointer forms 35 B).  The target keeps an
  explicit DI index and the record pointer in SI.
* `0x2FA67` (44 B) and `0x2FA93` (45 B): nested 4x5 byte-array comparisons;
  the natural C forms give 59 B and 47 B because MSC transforms the loops
  and reallocates the counters.  Session-35 attempts with
  `for (j = i; ++j < 5; )` and `while (++j < 5)` still give 59/60 B (and
  frame-allocated 66/54 B variants), so the exact loop form remains open.
* `0x32D77` (46 B) and `0x0E00C` (66 B): `int_to_dec` differs only in
  `add bx,0xF` vs `sub bx,-0xF` (`p += 0xf`, `p -= -0xf`, and
  `int d = -0xf; p -= d` fold to `add` or change size); `count_changes` is
  68 B (lodsb/compare order).  (`0x1B0C0` was recovered as `avg_port_meta`,
  and the worked stubs `0x23938`/`0x32CCB` were also recovered.)
* `0x0AE70` (64 B): C forms with `char *p` and with a struct pointer both
  compile to 69 B (better than the earlier 75 B) because MSC CSEs `p+0xC`;
  the target keeps `p` in BX and tests `[bx+0xC]` before and after the call.
* `0x2EED0` (60 B): the sum/flag loop reaches the target size but the
  register-zero initialization order differs (`sub dx,dx; mov si,dx;
  mov [bp-2],si` vs `sub si,si; mov dx,si; mov [bp-2],dx`); the branch
  direction is fixed by `sum <= 0xb`.  The exact C declaration/init form
  remains open.
* `0x3053A` (60 B): the else-if chain gives 59 B and lacks the target's
  2-byte local; the target also compares SI (after `mov si,ax`) where the C
  compares AX, and emits `sub sp,2`.  Exact form remains open.

## Session 36 results (2026-12-29)

Thirty more functions are `codegen-match`: `count_changes` (0x0E00C, 66 B) in
`buffers.c`, `close_and_exit` (0x11016, 15 B), `save_list_window` (0x138BA,
44 B), `draw_time_icon` (0x193FA, 67 B), `show_count_message` (0x2A8B3, 53 B),
`damage_ship_crew`/`decay_ship_health` (0x18B8E/0x18D30, 64+46 B),
`draw_crew_jobs` (0x1EA6D, 72 B), `check_selection_message` (0x27073, 68 B),
`show_panel_message` (0x27F50, 67 B), `show_hero_title` (0x2A71E, 64 B),
`check_chip_file` (0x2D5F9, 67 B),
`drag_outline` (0x14E7A, 73 B), `read_record_data` (0x357B9, 46 B),
`read_record_header` (0x3594B, 47 B), `init_active_records` (0x163A2, 150 B),
`update_sea_window` (0x16438, 94 B),
`read_record_far` (0x357E7, 48 B), `source_operand` (0x3308B, 108 B),
`dest_operand` (0x330F7, 71 B), `add_crew_member` (0x32C39, 86 B),
`max_crew_field` (0xD247, 85 B),
`sum_bytes_with_flag` (0x2EED0, 60 B), `show_flag_bits` (0x320F2, 95 B),
`count_dups` (0x2FA67, 44 B), `set_panel_bounds` (0x32178, 41 B),
`set_question_bit` (0x328DE, 71 B), `int_to_dec` (0x32D77, 46 B),
`open_colony_file` (0x34D3E, 18 B) and `read_file_byte` (0x35827, 61 B).  The
manifest now has 292 functions in 119 files; `tools/ccheck.py` prints
`checked 292: full 292, partial 0, failed 0, regressions 0`.
`notes/c-triage.csv` has 292 recovered-C, 17 switch-candidates, 15 asm-known,
32 runtime, 7 artifacts and 989 unknown; over the 989 unknown rows the
classes are c-frame 670, c-frameless 195, c-frame-bp 46, asm-bp-noframe 30,
frame-lowlevel 26, asm-lowlevel 20, c-frame-inline-asm 2.  `notes/names.csv`
has 316 entries (new: `str_bf4` at DS:0xBF4, `list_index` at DS:0xA55E,
`word_c0ba`/`word_c0be`/`word_c0c4` at DS:0xC0BA/0xC0BE/0xC0C4, and `ptr_610`
at DS:0x610, plus `str_ad84`/`str_ad9b`/`str_adb2` at
DS:0xAD84/0xAD9B/0xADB2, `byte_b4d8` at DS:0xB4D8,
`ptr_c1fc`/`table_c710` at DS:0xC1FC/0xC710, and `str_be6` at DS:0xBE6).
Additional new names: `str_bbf0`/`str_bbf7`/`str_bbfc`/`str_bbfe`/`str_bc00`
at DS:0xBBF0/0xBBF7/0xBBFC/0xBBFE/0xBC00 and `word_c1e4`/`word_c76c` at
DS:0xC1E4/0xC76C.
Additional names from the latest pass: `window_x`/`window_y`
(DS:0x118A/0x118C), `world_map`/`charted_count` (DS:0xF6C/0x1192) and
`list_geom_table`/`word_c1d8` (DS:0x122C/0xC1D8).

* `print_panel_marker`/`fill_panel` moved from `seg3_calls.c` to
  `panel_text.c`, with the new `set_panel_bounds`.  `set_panel_bounds` shows
  the operand order of `text_right = x + w - 2` depends on the translation-unit
  state: with `fill_center`/`trim_hero_stat` in the file the compiler loads
  `[bx+0x10]` first, in the minimal panel file it loads `[bx+0x14]` first
  (the target).  The three panel functions now share `panel_text.c`;
  `seg3_calls.c` keeps `fill_center` and `trim_hero_stat`.
* `count_changes` (0x0E00C): `p++; cur = p[-1];` produces the target `lodsb`
  (the forms `cur = *p; p++;` give two extra bytes).  The compare operand load
  order is also translation-unit state: `buffers.c` yields the target
  `mov al,[bp-2]; cmp [si],al`, most other files give the opposite order.
* `int_to_dec` (0x32D77): plain `buffer += 15;` gives `add bx,0xF`; the target
  `sub bx,-0xF` is produced by `buffer += 0x10; *--buffer = 0;` (also
  `buffer += 0x10; buffer -= 1;`).  This closes the old near-miss.
* `draw_time_icon` (0x193FA): the old `switch` with a local `char *p` was 65 B
  (`mov cx,<'icon'>` and a shared `mov bx,cx`); calling `copy_palette` directly
  in each switch arm gives the target `lea bx,[icon]` and 67 B.  This closes
  the old near-miss.
* `sum_bytes_with_flag` (0x2EED0): `i = 0; sum = 0; flag = 0; while (i < n)`
  produces the target register zeroing order (`sub dx,dx; mov si,dx;
  mov [bp-2],si`); assigning `sum` first gives the reverse order.  This closes
  the old near-miss.
* `damage_ship_crew`/`decay_ship_health` (0x18B8E/0x18D30): the pair must share
  one C file (near call from the second to the first), and the index parameter
  must be a word (`int`/`unsigned`), not `unsigned char`.  With a byte
  parameter the first function is 59 B (`push ax`); a word parameter produces
  the target 64 B frame (`sub sp,2; mov [bp-2],ax`) and the second's target
  `mov ax,[bp-2]`.
* `set_question_bit` (0x328DE): the yes/no result sets or clears bit `n & 7`
  in `ptr_610[n >> 3]`; the target's clear mask `mov al,0xfe; shl al,cl` is
  the source expression `~1 << (n & 7)`.
* `read_file_byte` (0x35827): new data names `word_c0ba`/`word_c0be`/`word_c0c4`
  (DS:0xC0BA/0xC0BE/0xC0C4) for the `FUN_1000_0044` buffer/handle/current
  pointer; the post-increment `return *word_c0c4++` produces the target
  `inc word [0xC0C4]` sequence.
* `draw_crew_jobs` (0x1EA6D): `FUN_1000_756c(0x12, 0x60, 0x23, 0x60, 1)` fixes
  the window geometry; the three job labels are added as
  `str_ad84`/`str_ad9b`/`str_adb2`.
* `check_selection_message` (0x27073): separate `FUN_4000_3d36(0x26)` and
  `FUN_4000_3d36(0x27)` calls in the two branches are tail-merged by MSC into
  the target common `push ax/call`; a local `msg` variable instead adds DI and
  makes the function 70 B.
* `show_hero_title` (0x2A71E): `FUN_1000_7cc9` is a variadic cdecl helper; the
  target call has three arguments and `add sp,6`.  The ignored
  `port_record(current_port)` call, the `fame_record(hero_index)[0xD]` table
  lookup and `hero_record_ptr + 9` reproduce the target instruction order.
* `check_chip_file` (0x2D5F9): local buffer `char buf[0x64]`; the open/read/close
  sequence and `return buf[current_port] == 2` reproduce the target.
* `show_flag_bits` (0x320F2): the bit loop variable must be unsigned so the
  compiler emits `shr`; it prints `"1"`/`"0"` for each bit and uses the
  `str_bbf0`/`str_bbf7`/`str_bbfc`/`str_bbfe`/`str_bc00` strings.
* `count_dups` (0x2FA67): the inner loop must be `for (j = i; ++j < 5; )` and
  compare `p[j] == p[i]`; this reproduces the 44 B target exactly.  The
  neighboring `first_dup` (0x2FA93) remains open: the same loop form gives 44 B
  with a signed `cbw` return, while the target is 45 B with a zero-extended
  `sub ah,ah` return and an extra inner-loop `jmp`.
* `show_panel_message` (0x27F50): the four word arguments `(x, y, w, h)` feed
  `text_right = x + w - 2`, `text_left = x + 1`, `FUN_1000_44ce(text_left,
  y + 8)`, `FUN_1000_707b(x, y, w, h, 0)` and message 0x56D.
* `drag_outline` (0x14E7A): access `list_geom_table[word_c1d8].v2/v3` directly
  (a local `g` pointer adds an unnecessary `add bx,base`); the target calls
  `FUN_3000_1f14` with `(x1, y, x2, y2, 0x0f)`.
* `init_active_records` (0x163A2): byte counters and `while` loops reproduce the
  target 150 B; `rand_range(0x62)` flows directly into `discovery_record`.
* `update_sea_window` (0x16438): `band = (x / 0x2d0) * 0x2d0`; note that a raw
  target/object comparison must mask data relocation bytes, not compare raw HEX.
* `read_record_data` (0x357B9): parameter order `(int a, void *c, int b, long d)`
  is required for the target prologue (`push dx; push bx; push ax`).
* `read_record_header` (0x3594B): `FUN_1000_00aa(handle, 0x10L, 0)` followed by
  `FUN_1000_0044(handle, buf, 0x100)`; returns `buf`.
* `read_record_far` (0x357E7): pass the far words to `FUN_1000_005b` as
  `(int)((unsigned long)d >> 16)` and `(int)d`; the 49-byte functions-reloc
  extent contains one trailing `0x00` pad after the 48-byte body.
* `source_operand` / `dest_operand` (0x3308B / 0x330F7): both use
  `(unsigned char form, unsigned char var, int *p)` and mutate/return `p`;
  byte `form` and `var` are what produce the target prologue and `sub ah,ah`.
* `add_crew_member` (0x32C39): no local `p` variant needed; the loop over
  `crew_ids[30]` and `FUN_1000_5952(id)` reproduces the 86-byte target.
* `max_crew_field` (0xD247): use locals `slot/best/v` without a function-wide
  `p` and access `(*pp)` / `FUN_1000_5952(slot)[0x1d]`; this puts `best` at
  `[bp-1]` and uses BX (not SI).
* `0x2D4A8` (`church_pray`, 72 B target) remains open: natural C forms compile
  to 70 B; the target saves the `rand_range(2)` result in DX before loading
  Luck into AX.  Local-temp variants push SI and reach 74 B.  The candidate was
  removed from the manifest; its two data names (`word_c1e4`, `word_c76c`)
  remain in the registry.
* `0x17999` (38 B target) remains open: the C record-match form compiles to
  44 B (MSC spills BX/DX); the target loads the fourth (stack) pointer into SI
  and keeps BX/DX directly.  File-context search did not change the register
  allocation.
* `0x16508` `init_rect_table` remains open: the best C with the post-loop index
  is 74 B vs 75 B; the target recomputes `i<<3` and `(i+6)<<4` each iteration
  (no strength reduction), like the likely-original-ASM list builders.
* `0x246AD` (far function-pointer table DS:0xB438): a `volatile handler_t p[1]`
  form compiles to 35 B, but stores the far pointer offset before the segment;
  the target stores the segment first.  Trying the candidate appended to every
  recovered file did not flip that order; considered likely original ASM for
  now.

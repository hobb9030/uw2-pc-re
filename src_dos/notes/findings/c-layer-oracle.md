# D4: proof of the C layer (oracle = the same compiler)

Decision D4 question: **which `MAIN.EXE` functions were written in C**? If the C sources are
recoverable, the port can be built by porting the C logic; if not — the logic will have to be
rewritten from assembly.

Method: take a function from the image, restore the source, compile with **the same**
compiler (MSC 6.00A from the `msc6/` kit) and compare bytes. A match is proof.
Date: 2026-12-10 (session 2).

## 1. Tooling (verified)

```powershell
$PY = 'python'
& $PY tools\dosrun.py --dir work\msc6-run --bat d4b.bat --timeout 120   # cl in DOSBox 0.74
& $PY tools\d4check.py --obj work\msc6-run\e3_od.obj --image-offset 0x36486 --symbol f_x1
```

* `work/msc6-run/msc/` — unpacked MSC 6.00A (`BIN`, `LIB`, `INCLUDE`); `cl` compiles
  (`PROBE.OBJ` 379 B, `PROBE.EXE` 2 909 B — see `BUILD.LOG`);
* `tools/dosrun.py` — runs a `.bat` inside DOSBox 0.74;
* **new `tools/d4check.py`** — parses the `.OBJ` (`tools/omf.py`) and compares the function's bytes
  with the image at the address. This is the "oracle": one command — a verdict.
* gotchas: options with a value — attached (`/Zle3x.obj` will corrupt parsing), `2>&1` in a `.bat` inside
  DOSBox breaks the line (use `> log`), `omf.Module.publics` has the format
  `(name, segment, offset)`.

## 2. Experiment 1: `union REGS` + `int86()` — the C path does NOT produce the game's bytes

Target — `ems_get_status` (SEG3 `0x36486`, 9 B): `B4 40 CD 67 86 E0 30 E4 CB`
(`mov ah,40h; int 67h; xchg al,ah; xor ah,ah; retf`).

Source in MSC 6.0 style:

```c
#include <dos.h>
unsigned char f_int86(void) { union REGS r; r.h.ah = 0x40; int86(0x67,&r,&r); return r.h.al; }
```

What `cl /c /AM /Od` generates (48 B, beginning):

```
55 8B EC B8 0E 00 9A ...    push bp; mov bp,sp; mov ax,0Eh; call far __aFchkstk? / _int86
```

Conclusion: `int86()` compiles into a **call** to the library `_int86`, while in the game — an **inline**
`int 67h` (`CD 67`). So the EMS wrappers were not written that way.

> Side note: MSC 6.00A has **no** `_AH`/`_AL` pseudo-registers (that is Borland style) — an attempt
> `_AH = 0x40` gives `error C2065: '_AH' : undefined`. In `<dos.h>` there are `union REGS`,
> `int86()`, `int86x()`.

## 3. Experiment 2: inline `_asm` — close, but the frame and operand order

```c
unsigned char f_x1(void)
{ _asm mov ah,40h  _asm int 67h  _asm xchg al,ah  _asm xor ah,ah }
```

`cl /c /AM /Od` (23 B):

```
55 8B EC 81 EC 00 00 57 56 B4 40 CD 67 86 C4 32 E4 5E 5F 8B E5 5D CB
push bp; mov bp,sp; sub sp,0; push di; push si;   <- frame
B4 40 CD 67                                       <- THE SAME as in the game
86 C4 32 E4                                       <- xchg ah,al (in the game 86 E0 = xchg al,ah)
5E 5F 8B E5 5D CB                                 <- epilogue + retf
```

* `int 67h` inline **is reproduced** (`CD 67`) — that is, the "asm inside C" style is possible;
* but MSC **always** emits a frame (even with `/Ox`, `/Od`, `/Gs`), while the function in the game
  is **frameless**: it starts directly with `mov ah,40h` and ends with `retf`;
* `xchg al,ah`: the game uses `86 E0`, the compiler `86 C4` — the same operation, a different encoding
  (the same class as described in `asm-encoding-notes.md` §4 for MASM).

Conclusion: `ems_*` is **not** C. These are separate `.ASM` functions (or assembler inserts
assembled by MASM), where the author wrote `xchg al,ah` and did not use a frame.

## 4. Experiment 3: `switch` code generation — **MATCH** (main result)

Compile a C `switch` and compare with the game. MSC 6.00A with `/AM /Ox /Os` emits:

```
sub ax, BASE              ; range shift
cmp ax, N
ja  <default>             ; with /Od it would be jbe+jmp — /Ox gives exactly ja
shl ax, 1
xchg bx, ax               ; <- characteristic MSC signature: index in BX after the exchange
jmp word ptr cs:[bx + TABLE]
TABLE: dw case0, case1, … ; the table right after the jump
```

In the game (`kbd_dispatch_scancode`, SEG0 `0x4005`) — **the same code** without a single difference in the idiom:

```
0x401D: shl ax, 1
0x401F: xchg bx, ax
0x4020: jmp word ptr cs:[bx + 4025h]
0x4025: <table of 25 words>    ; found and annotated as jt_kbd_dispatch
```

Consequence: **the game's logic was compiled by MSC 6.00A with optimization (`/Ot` or `/Ox`)** —
"`ja default` + `shl ax,1` + `xchg ax,bx`" is not what people write by hand.

Across the image the idiom is found at **21 `jmp cs:[bx+disp]` sites in 18 functions**
(direct scan, 2026-12-28; `notes/data_ranges.csv` stores 21 tables but three rows
have the wrong segment/address and one has the wrong size). That means **21
compiler-style switch sites in the image**, but a switch table alone is not proof
that every containing function is C: `0x44D` is a near assembly helper and
`0xFC4` needs review. See `notes/findings/c-recovery-triage.md`.

## 5. Indirect evidence across the image

* **no calls to `__aFchkstk`** (the stack check MSC generates for C functions with
  a large frame): `Select-String -Path src\main\asm\*_mono.asm -Pattern chkstk` → empty;
  that symbol is also absent from `notes/rt-match.csv`;
* at the same time the MSC runtime is **confirmed**: 102 symbols, 55 modules (`notes/rt-match.csv`),
  including `__astart`, `__cinit`, `__aNldiv`, `__aFulmul`, `_int86`.

## 6. Conclusion at this point [F for switch, G for the rest]

**The game is a hybrid, as expected for 1994:**

| What | Written in | Proof |
|---|---|---|
| `switch` dispatchers (21 sites, 18 functions) | **C for most, MSC 6.00A, `/Ot`/`/Ox`; at least `0x44D` is assembly** | the generated-code idiom matched the compiler in instruction makeup, but hand-written asm can use the same table form; check the frame/call evidence per function |
| EMS, keyboard, mouse wrappers (tiny, frameless, inline `int`) | **assembly** | the `_asm` version of C gives a frame, the game does not; `int86()` gives a call to `_int86` |
| runtime (`__astart`, `__cinit`, `__aNldiv`, …) | C, MSC 6.00A (library) | 102 symbols / 55 modules in `notes/rt-match.csv` |

For the port this means: **the C sources are recoverable for the "logical" part** (switch tables —
ready-made entry points), while the low-level wrappers will have to be ported from assembly. That is,
the plan "rewrite the logic in C" is realistic, but not "find the original C in full".

What this changes for the plan:

* priority — functions containing `switch` (21 sites in 18 functions): they already
  have structure, the set of branches is visible, and after annotating the tables
  (`jt_*`) the code reads almost like C;
* wrappers (`ems_*`, `kbd_*`, `mouse_*`) are ported mechanically: they are 9–40 bytes each and already
  named;
* the estimate of "mechanical asm→C translation" should be done on a function with `switch`, not on a
  random one.

## 7. What to check next

1. Take 5–10 functions of different sizes from SEG1/SEG2 (game logic) and check for C
   idioms: `__aFchkstk`, calls to `_int86`/`__aNldiv` from "own" functions, characteristic
   comparison sequences for `switch` (a chain of `cmp/je` versus a table).
2. For a frameless function with stack parameters (`[bp+4]`) — a contradiction: without a frame
   the parameters are inaccessible, so such functions take arguments in registers or have none.
   Check whether the game has functions with `[bp+X]` **without** `push bp` (that would be a sign of asm style).
3. Collect statistics on prologues: the share of functions with `push bp; mov bp,sp` (in the covered code
   there are 1 366 of ~1 300 functions) — compare with the expectation for C (all that have locals).

## 8. C recovery: exact flags and first function (2026-12-28)

The compile+link loop is verified end-to-end in DOSBox.

* **Compiler flags.** Original: `cl /c /AM /Ox /Os`. `/Ox` is required for the
  switch/save shape; the later `/Os` switches optimization from speed (`/Ot`,
  part of `/Ox`) to code size and removes the 1-byte loop-alignment `nop`.
  **Order matters:** `/Ox /Os` gives 23 B for `kbd_flush_buffer`, while `/Ox`
  alone and `/Os /Ox` give 24 B with an extra `nop` after the entry `jmp`.
  `/Gs` is implied by `/Ox` (per the MS C 6.0 /Ox description: `/Oecilgt/Gs`).
* **Linker flags.** `link /PACKCODE /FARCALLTRANSLATION`. The latter rewrites a
  far call to a function in the same segment into `NOP; PUSH CS; CALL NEAR xxxx`
  (5 bytes, position preserved). This explains both the `push cs; call` form of
  calls to asm helpers and the `nop` after a register push. No special C
  declaration is needed: a normal far prototype compiles to `CALL FAR` and the
  linker rewrites it.
* **Memory model (corrected 2026-12-28): `/AM`, medium.** Code is far, data
  pointers are near. A function with string literals and a data pointer
  (`f_0B12A`, recovered as `menu_print`) gives 81 B / byte-identical to the
  image with `/AM /Ox /Os`, but 120 B with `/AH` or `/AL` (far pointers, 4-byte
  arguments). See `memory-model.md` §2. The earlier `/AH` hypothesis was based
  only on call/return shapes; medium model has far code too.
* **First recovered functions:** `kbd_flush_buffer` (0x3FEE, 23 B),
  `kbd_dispatch_scancode` (0x4005, 130 B) and `kbd_get_key` (0x4087, 24 B) in
  `src/main/c/kbd.c`, plus `menu_print` (0x0B12A, 81 B) in
  `src/main/c/menu.c`, and the trial menu cluster `menu_action_307`
  (0x0B5C1, 41 B), `menu_item_info` (0x0B5EA, 8 B) and `menu_action_308`
  (0x0B5F2, 46 B) in `src/main/c/menu_actions.c`.
  `kbd_key_available` (0x2A7F) and `kbd_read_key` (0x2A99)
  are original assembly and stay in `.asm`. After `cl /c /AM /Ox /Os` and
  `link /PACKCODE /FARCALLTRANSLATION` all seven function bodies are
  byte-identical to the image, including relocation targets.
* **Session 33 results:** 188 more functions are `codegen-match` (195 total):
  `yesno_dialog` (0x0BB68) in `src/main/c/yesno.c`, the `_fastcall` utility
  cluster in `src/main/c/util.c` — `str_copy` (0x04AF0), `str_cat` (0x04B08),
  `str_len` (0x04B28), `min` (0x04B54), `toupper` (0x04B37), `abs_val`
  (0x04B4E), `max` (0x04B5B), `rand` (0x04B66), `rand_range` (0x04B98) and
  `sign` (0x04BB2) — and 19 near-data helpers in
  `src/main/c/records.c` (the 17 table-record accessors 0x05938–0x05A32:
  country/fame/hero/NPC/waitress/fleet/provisions/record_5516/ship_slot/ship/
  shiptype/port/portmeta/market/warehouse/discovery/item, plus cargo 0x05A8A
  and capacity 0x05ADF).  The same file now also has the mouse cluster:
  `set_mouse_bounds` (0x04BC4), `mouse_init` (0x04C1B), `mouse_show` (0x04CA3),
  `mouse_hide` (0x04CBB), `mouse_set_xy` (0x04D18), `left_button` (0x04D49),
  `right_button` (0x04D80), `mouse_get_delta` (0x04DB7),
  `mouse_set_event_mask` (0x04DF6), `mouse_driver_config` (0x04E24),
  `mouse_clicked` (0x04E52) and `mouse_status` (0x04E66); `mouse_get_xy`
  (0x04CCE) is still open.  textstate.c adds save_text_state (0x04F25)
  and restore_text_state (0x04F52); misc5.c adds calc_rating, check_type6
  (the first `_pascal` function, public CHECK_TYPE6), hash_xy, const_one,
  dec_c1c0_27, set_rect, reset_c785 and set_bd9a.  misc6.c adds fill_far and
  check_range; stubs.c adds 16 empty one-byte functions (retf stubs).  misc7.c
  adds in_rect and tax_free_permit; misc.c adds reset_input and get_command;
  windows.c adds use_rats, use_scurvy and hero_commands_ship; misc8.c adds
  set_record_type; misc9.c adds menu_display; country.c adds update_relations
  (0x1777F) and set_country_relation (0x178B3); text.c adds spread_bits_16
  (0x04522) and expand_bits_16 (0x0453D); buffers.c adds copy_10_bytes
  (0x0E04E); nodes.c adds sum_node_values (0x0F307) and set_node_field
  (0x0F3DC); hitrect.c adds set_hit_xy (0x0F584); namebuf.c adds
  copy_hero_to_buffer (0x1601D) and copy_buffer_to_hero (0x16047); shortfuncs.c
  adds parse_digits (0x0409F), map_edge (0x099BB), is_vowel (0x102E1),
  update_duel_value (0x11348) and is_century_nonleap (0x15ADD).  Further
  files: `strutil.c` (`str_cmp`,
  `mem_set`), `citizens.c` (`is_night`, `is_outside_view`), `barcolors.c`
  (`set_bar_colors`), `ui.c` (`field_nibble`, `ptr_9c62`, `ptr_9c5a`,
  `in_rect_52x48`, `check_ge_50`), `charcheck.c` (`check_gt_60`),
  `timecheck.c` (`time_invalid`), `gold.c` (`spend_gold`, `gold_capped`),
  `fields.c` (`set_field_13`) and `text.c` (`set_text_bounds`,
  `reset_text_bounds`, `set_text_color`, `copy_glyph`).  More files: `ui.c`
  additions (`field_14`, `entry_active`), `text.c` addition (`const_2228`),
  `palette.c` (`palette_slot_for_tick`), `seg2_helpers.c` (`same_key`,
  `has_goods`), `seg3_helpers.c` (`bucket13`, `index_from_ptr`), `windows.c`
  (six 0x756C wrappers) and `draw.c` (`draw_graph_record`, `draw_frame_pair`).
  Further: `kbd.c` addition (`kbd_poll`), `seg1_calls.c` (`print_msg_1d1`,
  `clear_palette_invert`, `call_3501`, `randomize_field_3`, `min_square`,
  `print_fleet_number`), `seg2_calls.c` (`window_721a`, `call_0a6f`,
  `call_0ad1`, `call_0b33`, `fade_daily`, `show_treasure_map`), `seg3_calls.c`
  (`fill_center`, `trim_hero_stat`, `print_panel_marker`, `fill_panel`) and
  `anim.c` (`wait_mouse`, `anim_1`, `anim_2`, `wait_key_loop`, `anim_3`).
  `misc.c` adds 36 helpers: input_type, draw_frame_pair_2, set_hero_pointers,
  add_gold, show_msg_3ac, enter_game, redraw_panel_portrait,
  redraw_panel_sprite, show_hero_stat, max_name_length and the row string
  helpers (print_ship/mate/port/instance/goods/wood/ship-type/weapon/item
  names).  misc.c now has 36 helpers, including scrap_ship, capital_nation,
  show_graph_22, print_number_3d, gold_action, waitress_timers, waitress_stat,
  call_driver_15, set_view_flag, draw_world_hero(_fade) and lock_view_a..d.
  New files handles.c (`close_handles`) and misc2.c (`clip_action_a/b`,
  `call_2aca_8a/b`).  Further files misc3.c (`find_port_record`,
  `refresh_capacity`, `show_hero_face`, `building_message`, `set_drive_letters`)
  and math.c (`div_gold`, `shift_scenario`; runtime helpers __aFldiv and
  __aFlshr).  misc4.c (`goods_category`, `copy_palette`, `adjust_shares`,
  `closed_window`) and the records.c extensions (`cargo`, `capacity`).
  The clusters use `_fastcall` (word args in AX/DX,
  pointer args in BX; OMF publics `@name`); strcpy/strcat/strlen/abs are MSC
  intrinsic names, so the C names are str_copy/str_cat/str_len/abs_val.
  `rand` calls the runtime helper `__aFulmul` (0x0378C). `ccheck` now resolves
  fastcall/public names, runtime symbols (`notes/rt-match.csv`), BSS data
  targets and the +2 addend of `long` references. Note the **MSC compiler
  state quirk**: identical C can emit equivalent-but-different bytes depending
  on the order/content of earlier functions in the translation unit; the
  `util.c` function order above is the one that reproduces all 22 functions.
  Details: `notes/findings/c-recovery-triage.md`.
* **Rule for further work:** recover C function by function, prove it by
  compile+link, leave originally-asm helpers as asm, and do not add new port
  test modules for this.
* **Tool:** `tools/ccheck.py` automates the loop (manifest
  `notes/c-functions.csv`): compile with the per-file flags (here
  `/AM /Ox /Os`), mask FIXUPP relocation bytes, normalize the far-call rewrite,
  compare with the image. All 292 functions are `codegen-match`.
* **Fixup check and diff (2026-12-28):** after a code match `ccheck` now
  resolves every FIXUPP target: internal labels/switch tables by relative
  offset, calls by name (`notes/names.csv`, `notes/targets.csv`, manifest).
  `kbd_dispatch_scancode`: 26 internal targets + 1 call, 0 unresolved, 0 bad.
  A wrong call target is reported as `fixup-mismatch`; `--diff` shows
  instruction-level original|compiled lines. Per-file `flags` are in the
  manifest. Pattern taken from cm-recomp (`tools/match/fcheck.py`,
  `fixcheck.py`, `fdiff.py`), which has five DOS games at 100% byte-identical.
* **Ghidra drafts (2026-12-28):** `tools/ghidra/DecompileFunctions.java` runs
  headless in the existing Ghidra 12.1.4 project and writes pseudo-C for one
  function or all functions. It is a reading aid only; `ccheck` remains the
  proof.
* **Keyboard cluster resolved (2026-12-28):** the mismatch was neither the ASM
  files nor missing tooling: our ASM is byte-exact, and the C source compiled
  with `/Ox /Os` reproduces it (`while (kbd_key_available()) kbd_read_key();`
  and the assignment-condition form generate the same bytes under `/Ox /Os`).
  A flag matrix (`/Ox`, `/Ox /Os`, `/Os /Ox`, `/O...`, `/G1`, `/G2`, `/Od`)
  showed `/Ox /Os` is the only combination reproducing the 23 B loop; `/G1`/`/G2`
  also change the epilogue (`leave` instead of `mov sp,bp; pop bp`), while the
  original uses the 8086-style epilogue. `kbd_get_key` is:
  `char key; key = kbd_dispatch_scancode(); kbd_flush_buffer(); return key;`.
* **Tool hardening (2026-12-28):** `ccheck` now checks the compiled function
  extent against the manifest `size` (previously a truncated `size=129` for a
  130-byte function passed as `codegen-match`); rejects duplicate/overlapping
  manifest entries; supports `--only SYMBOL` and `--flags` override; and lists
  unresolved fixup kinds (for example `seg#2`).
* **Data oracle (2026-12-28):** near-data references are now verified:
  * external data symbols resolve through `names.csv` and are compared to the
    DS offset of their image address (`menu_ptr` at DS:0x0A03C,
    `text_static_color` at DS:0x08800);
  * string literals defined in the object's `_DATA` are matched by a unique
    NUL-terminated byte search in the original DS image, then the code word is
    compared with the found DS offset;
  * `menu_print` = `codegen-match`: 3 calls + 10 data targets (6 strings,
    3 `menu_ptr` loads, `text_static_color`), 0 unresolved.
  Remaining data gaps: non-string data defined inside a C file (needs a
  symbol/address map), far data pointers, and string literals shorter than 4
  bytes or duplicated in DS.
* **Ghidra relocation fix (2026-12-28):** the raw Ghidra import did not apply
  MZ relocations. Far call `CALLF 0000:4977` therefore did not resolve to
  `1000:4977`; Ghidra stopped some bodies at the call (`functions.csv` has
  `FUN_1000_3fee` = 3 B and 38 functions split at `CALLF 0000:4977`). The
  project `work/ghidra_reloc` imports blocks with the relocation table applied
  (`CreateBlocks ... relocate`) and marks functions from far pointers in data
  (`MarkDataFunctions`). It finds the true `menu_print` / `f_0B17B` boundaries
  and 1352 code functions; the corrected inventory for C recovery is
  `notes/functions-reloc.csv`, used by `ccheck`. `notes/functions.csv` remains
  the raw-import inventory used by the stage-1 monolith and must not be trusted
  for function boundaries until that monolith is regenerated.
* **Triage and tool survey (2026-12-28):** the relocated inventory still
  contains Ghidra artifacts (`caseD_*`, `thunk_*`, internal labels and splits);
  `size` is body addresses, not the extent to the next function. Three
  `data_ranges.csv` jump-table rows have wrong segment/addresses and
  `jt_00443` has the wrong size; fix and rebuild stage 1 before relying on the
  current monolith. Kuna v1.1025 opens our MZ and is useful as a second
  decompiler/function candidate source, but its 16-bit stack/ABI modeling is
  not exact enough for proof; Zword 0.2.6 cannot open raw DOS MZ. Details and
  next steps: [`c-recovery-triage.md`](c-recovery-triage.md).

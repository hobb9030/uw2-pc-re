# C-recovery status snapshot

Snapshot date: **2026-12-29** (after the session-36 batch).  This is the state
of the `src_dos` workspace when it was packaged; verify the numbers with the
commands below before relying on them.

## Verified baseline

```text
$ python tools/ccheck.py
checked 292: full 292, partial 0, failed 0, regressions 0
```

- **292** functions are recovered and `codegen-match` in
  `notes/c-functions.csv`.
- They live in **119** files under `src/main/c/`.
- Toolchain: Microsoft C 6.00A, `cl /c /AM /Ox /Os`,
  `link /PACKCODE /FARCALLTRANSLATION`.
- The C files are not part of the stage-1 executable in the main tree; the
  stage-1 build still uses the original assembly.  The stage-1 file SHA-256 is
  `6a02745af59b9a95918b42c2e5f8fe249a05f2d48bb33a6d54599536cb1a3eeb` and its
  A1–A5 gates are green in the main development tree.

## Inventory and classes

`notes/c-triage.csv` has **1352** rows:

| Class | Rows |
|---|---:|
| recovered-C | 292 |
| unknown | 989 |
| switch-candidate | 17 |
| asm-known | 15 |
| runtime | 32 |
| artifact | 7 |

Over the 989 unknown rows, `notes/c-classes.csv` gives these heuristic leads:

| Class | Rows |
|---|---:|
| c-frame | 670 |
| c-frameless | 195 |
| c-frame-bp | 46 |
| asm-bp-noframe | 30 |
| frame-lowlevel | 26 |
| asm-lowlevel | 20 |
| c-frame-inline-asm | 2 |

`c-frame`, `c-frameless` and `c-frame-bp` are **leads, not proof**.  A frame
does not prove C, and a low-level instruction does not prove hand-written
assembly.  See `notes/findings/c-recovery-triage.md` for the audit.

`notes/names.csv` has **316** entries.

## Latest completed batch (session 36, 2026-12-29)

Thirty new `codegen-match` functions:

| Symbol | Image offset | Size |
|---|---|---:|
| `count_changes` | 0x0E00C | 66 |
| `close_and_exit` | 0x11016 | 15 |
| `save_list_window` | 0x138BA | 44 |
| `draw_time_icon` | 0x193FA | 67 |
| `damage_ship_crew` | 0x18B8E | 64 |
| `decay_ship_health` | 0x18D30 | 46 |
| `draw_crew_jobs` | 0x1EA6D | 72 |
| `check_selection_message` | 0x27073 | 68 |
| `show_panel_message` | 0x27F50 | 67 |
| `show_hero_title` | 0x2A71E | 64 |
| `check_chip_file` | 0x2D5F9 | 67 |
| `show_count_message` | 0x2A8B3 | 53 |
| `sum_bytes_with_flag` | 0x2EED0 | 60 |
| `count_dups` | 0x2FA67 | 44 |
| `set_panel_bounds` | 0x32178 | 41 |
| `show_flag_bits` | 0x320F2 | 95 |
| `set_question_bit` | 0x328DE | 71 |
| `int_to_dec` | 0x32D77 | 46 |
| `open_colony_file` | 0x34D3E | 18 |
| `read_file_byte` | 0x35827 | 61 |
| `drag_outline` | 0x14E7A | 73 |
| `init_active_records` | 0x163A2 | 150 |
| `update_sea_window` | 0x16438 | 94 |
| `read_record_data` | 0x357B9 | 46 |
| `read_record_header` | 0x3594B | 47 |
| `read_record_far` | 0x357E7 | 48 |
| `source_operand` | 0x3308B | 108 |
| `dest_operand` | 0x330F7 | 71 |
| `add_crew_member` | 0x32C39 | 86 |
| `max_crew_field` | 0x0D247 | 85 |

The detailed per-function findings are in `notes/findings/c-recovery-triage.md`
and the main development tree's session-36 record.

## Known open attempts and near misses

These were still open after the latest batch; the target bytes are in the
assembly and `src/main/worked/` contains worked stubs for some of them:

- `0x12DEC` (`near_fleet`, 78 B target): struct-by-value C forms give 75 B;
  the target spills `range` to `[bp-2]` and uses AX for the coordinates.
- `0x3186C` (tile check, 85 B): the best C forms so far are 86 B.
- `0x1630A` (`init_charted_map`, 94 B): C forms are 75–88 B and the target has
  no strength reduction; likely original ASM.
- `0x2D4A8` (`church_pray`, 72 B): the natural C forms compile to 70 B; the
  target saves the `rand_range(2)` result in DX before loading Luck into AX.
- `0x2FA93` (`first_dup`, 45 B): the matching `count_dups` loop form gives
  44 B with a signed `cbw` return; the target zero-extends the byte and keeps
  the extra inner-loop `jmp`.
- `0x17999` (38 B): the C form with two record pointers compiles to 44 B;
  the target loads the stack fourth pointer into SI and keeps BX/DX in place.
- `0x0AE70` (`print_ship_status`): the target keeps `p` in BX across the call;
  C forms caused MSC to CSE `p+0xC`, best C is 69 B vs target 64 B.
- `0x232F0` (`hit_test_72`) and `0x3053A` (60 B; C gives 59 B and compares AX
  instead of SI) remain open.
- `0x16508` (`init_rect_table`) and `0x246AD` (far-table dispatcher) are
  likely original ASM; both remain unregistered/open.

Other worked-stub and state/context clusters:

- `src/main/worked/`: `d53f.c` (0xD53F), `ui_nearmises.c` (0xD1E1, 0xD4A3),
  `oct_cluster.c` (0xD302, 0xD36E, 0xD396, 0xD5A3), `list_nearmises.c`
  (0x12BD2, 0x12C01, 0x12DEC, 0x12F0E, 0x12F4B), `misc_nearmises.c`
  (0x05E53, 0x0AE70, 0x16508, 0x232F0, 0x243E0, 0x2FAC0).
- State/context clusters: `0x178FB` (132 B), `0x17A0A` (71 B), `0x05D7E`
  (75 B), `0x35589` (`build_rect`, 58 B), `0x17999` (38 B), `0x179D4`
  (54 B), `clamp_text_cursor` (0x04450, 51 B) with wrappers
  0x044BE/0x044C6/0x044CE, `mem_move` (0x049E0, 46 B), `update_hit_rects`
  (0x0F5CD, 33 B), `0x2FA67`/`0x2FA93` (nested 4x5 loops), `0x147BC`
  (43 B; home-slot save/reload of the parameter), `mouse_get_xy` (0x04CCE,
  74 B).

## Likely original ASM (do not force into C without new evidence)

- `0x16073`, `0x2A75E`, `0x12F9C`, `0x12C01`, `0x12ACA`, `0x12BD2`, `0x12F4B`
  use `index*2`/`index*4` with `shl` every iteration; the equivalent C is
  strength-reduced to pointer loops.
- `0x1630A` (`init_charted_map`) recomputes `row*12` and uses a signed
  `col/8` sequence without strength reduction.
- `0x16508` (`init_rect_table`, 74 B C vs 75 B target) and `0x246AD`
  (far-table dispatcher, 35 B with only the two far-pointer stores swapped).
- `0x44D` is a near assembly helper with a switch table; `0xFC4` needs
  review.

## Function-boundary caveats

The `size` in `notes/functions-reloc.csv` is the number of body addresses,
which can span non-contiguous chunks.  The manifest/triage `size` is the
contiguous extent to the next inventory entry, including switch tables and
padding.  Examples of known issues:

- `0x1E9AA` is 99 B to the next function (functions-reloc says 81 B);
- `0x13098` is 71 B; the bytes at `0x130DF` are a separate 38 B function with
  no functions-reloc row;
- `0x246D0` + `0x246E9` are one dispatcher split at `lcall [bp-4]`;
- `0x4E8F` is the known unlisted tail after `0x4E66`.

Unlisted functions are not registered in the manifest; decide the policy for
keeping the manifest/triage counts consistent before adding them.

## Next steps

1. Work from the 989 unknown rows, starting with small complete
   leaf/wrapper/accessor functions and rows that have only far calls or a clean
   C-like structure.
2. Use `tools/list_candidates.py`, `notes/c-triage.csv`,
   `notes/c-classes.csv`, `work/calls_resolved2.txt`, known sibling functions
   and source-context searches.
3. For every accepted function, add the source and manifest row, run
   `ccheck --update`, `ctriage.py` and `cclassify.py`, update the state
   documents and regenerate worked stubs if a stub was solved.
4. Re-run the full `python tools/ccheck.py` and keep the 292-function baseline
   green.  Do not commit unless the user asks.

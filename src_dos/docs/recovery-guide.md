# C-recovery guide

This guide explains how a function is recovered and verified in the `src_dos`
workspace.  Read `AGENTS.md` first; this file goes into detail.

## 1. The acceptance criterion

The game was compiled with Microsoft C 6.00A:

```text
cl /c /AM /Ox /Os
link /PACKCODE /FARCALLTRANSLATION
```

A function is accepted only when:

1. the same compiler produces the code bytes at the same image offset; and
2. every relocation target is verified (internal labels/switch tables, call
   targets and known data references).

The verdict is produced by `tools/ccheck.py`.  It compiles the C file in
DOSBox, parses the OMF object, masks FIXUPP relocation bytes, normalizes the
`/FARCALLTRANSLATION` form (`NOP; PUSH CS; CALL NEAR rel16`) and compares the
remaining bytes with the image.  It then checks the relocation targets that
were masked.

Raw target/object hex comparisons are misleading when data or target
addresses appear in the instruction stream.  Use `ccheck`.

### Manifest

`notes/c-functions.csv` is the authoritative list:

```text
image_offset;size;symbol;source;flags;status
0x32C39;86;add_crew_member;src/main/c/add_crew_member.c;/AM /Ox /Os;codegen-match
```

- `image_offset` is relative to the image start (MZ header removed), the same
  coordinate used by `notes/c-triage.csv`.
- `size` is the target function extent in the image.
- `symbol` is the C/OMF symbol.  `_fastcall` publics are `@name`, cdecl
  publics are `_name`.
- `source` is relative to the `src_dos` root.
- `flags` is optional; the default is `/AM /Ox /Os`.
- `status` is maintained by `ccheck.py --update`.

`ccheck` statuses:

| Status | Meaning |
|---|---|
| `codegen-match` | Code matches and every fixup target was verified. |
| `codegen-match-partial` | Code matches, but some fixup targets are unresolved (usually unmapped data). |
| `fixup-mismatch` | Code matches, but a call/table target is wrong. |
| `size-mismatch` | Compiled length differs from the manifest size. |
| `mismatch` | Bytes differ outside relocation fields. |
| `compile-error`, `missing-symbol`, `source-missing`, `object-short`, `image-range` | Toolchain/source/range problem. |

Only `codegen-match` is a complete recovery.  A `codegen-match-partial` can
be a real step forward, but it is not finished: resolve the data names and
re-run.

## 2. The material

`src/main/asm/seg0_mono.asm` … `seg3_mono.asm` contain the stage-1 monolith
assembly.  Addresses in labels are image offsets (`loc_32C39` means image
offset `0x32C39`).  The target functions are delimited by function labels
(`f_XXXXX:` or a recovered name such as `kbd_dispatch_scancode:`) and their
`loc_XXXXX:` labels.  Internal branch targets also have `loc_` labels.

Helper data:

| File | Use |
|---|---|
| `notes/functions-reloc.csv` | Relocated Ghidra function inventory; `addr` is image offset + `0x10000`. |
| `notes/c-triage.csv` | Extent to the next inventory entry, class and evidence; `unknown` rows are the work list. |
| `notes/c-classes.csv` | Heuristic body class from `cclassify.py`. |
| `notes/names.csv` | Manual names for code and data; `ccheck` uses them to resolve symbols. |
| `notes/targets.csv` | VM handler names. |
| `notes/rt-match.csv` | MSC 6.00A runtime symbols and their image offsets. |
| `notes/data_ranges.csv` | Audited code and switch-table ranges. |
| `work/function-ranges.csv` | Ghidra body chunks per function. |
| `work/calls_resolved2.txt` | Small complete candidates with resolved call targets. |

Useful searches:

```sh
python tools/show_target.py 0x32C39
python tools/show_target.py 0x1005D --ghidra
python tools/list_candidates.py
```

`show_target.py` takes an image offset by default.  Use `--ghidra` for an
address from `functions-reloc.csv`.

### Function boundaries

The `size` column of `functions-reloc.csv` is the number of body addresses
from Ghidra, not necessarily the contiguous extent.  The manifest/triage
`size` is the extent to the next inventory entry.  Check the next function
start when a body runs on:

- `0x1E9AA` is 99 B to the next function (functions-reloc says 81 B);
- `0x13098` is 71 B; a separate 38 B function starts at `0x130DF` but has no
  functions-reloc row;
- `0x246D0` + `0x246E9` are one dispatcher split at `lcall [bp-4]`;
- `0x4E8F` is the known unlisted tail after `0x4E66`.

Unlisted functions are not registered in the manifest; decide the policy for
keeping the manifest and triage counts consistent before adding one.

## 3. Choosing the next function

Good first targets:

- short leaf functions, wrappers and accessors;
- functions whose only calls are far calls to original ASM or to already
  recovered functions;
- functions with a clean C-like structure (loops, `switch`, record access);
- functions whose siblings in the same source module are already recovered.

Avoid unless the evidence is strong:

- functions with per-iteration `shl` index arithmetic that MSC strength-reduces
  (likely original ASM);
- functions with unusual frame/prologue forms that are not explained by a
  simple C form;
- large functions with many unresolved data references; recover small pieces
  and names first.

`notes/c-triage.csv` is the work list.  `list_candidates.py` filters small
unknown rows (default 6–90 B, c-frame/c-frameless/c-frame-bp, complete
return) and prints the call targets with names resolved from the manifest,
functions-reloc and names.csv.  The candidate list is a lead, not proof.

## 4. Writing the source

Put the C in `src/main/c/`.  Rules from the recovery experience:

- Use the original module boundaries.  If the target uses a **near** call
  (`push cs; call near` after `/FARCALLTRANSLATION`), both functions must be
  compiled in the **same C file**.  A far call to an original ASM helper is
  an `extern` declaration.
- Keep the verified order of functions in a file.  MSC 6.00A's output can
  depend on previously compiled functions in the translation unit; `util.c`
  and `misc.c` are examples where the file order is part of the match.
- Declare external data names consistently with the target.  A C `char[]`
  and a `char *` do not produce the same address expression.  String bases
  are often `char[]`.
- Use fixed-width/16-bit-aware types where the target demands it.  Many
  recovered files have no `#include`; add what the source actually needs.
- Do not use modern C features that MSC 6.00A does not support.  Follow the
  style of the existing recovered files.
- Do not paste target instructions into C unless the target is proven inline
  assembly.  Porting an ASM helper into C is out of scope for this task.

## 5. The verification loop

```sh
python tools/ccheck.py --only <symbol> --diff
python tools/ccheck.py --only <symbol>
python tools/ccheck.py --update
python tools/ctriage.py
python tools/cclassify.py
python tools/ccheck.py
```

`--only` can be repeated for several symbols.  A full `ccheck` run compiles
every source file in the manifest; it is the baseline regression check.

When the code differs, interpret the `--diff` output as a compiler-shape
problem, not automatically as different logic:

1. Check the target instruction sequence and what C expression could produce
   it.
2. Try source-form variants: `p++`/`p[-1]`, direct call vs local function
   pointer, separate `if` calls vs ternary, expression order.
3. Try different local variable sets/slots, parameter order/types and
   signedness.
4. Try the translation-unit context (sibling functions, earlier functions in
   the file, include/extern declarations).
5. Only if multiple natural C forms fail should you suspect original ASM; do
   not force a match with artificial code.

## 6. Compiler and codegen facts from the campaign

- `_fastcall` is real: word arguments go in AX, DX, BX; near pointers use BX
  first (then AX/DX as available); scalar words use AX/DX.  Struct-by-value
  arguments can be placed on the stack.  OMF publics are `@name`.
- `_pascal` is also real: `check_type6` (0x1797F) takes its pointer at
  `[bp+6]`, cleans with `retf 2`, and its OMF public is uppercase
  `CHECK_TYPE6`.
- An empty C function `void _fastcall f(void) {}` compiles to a single
  `retf` (0xCB).  The 16 entries in `stubs.c` are verified against
  call/far-pointer references.
- Byte parameters/arguments often produce `sub ah,ah` and byte compares.
- Mutating a pointer parameter `p` and returning it in a `switch` helper can
  match targets where a local pointer variable does not.
- `switch` codegen for MSC 6.00A: `sub ax, BASE; cmp ax, N; ja default;
  shl ax, 1; xchg bx, ax; jmp word ptr cs:[bx+TABLE]`.  A switch table is
  not by itself proof of C.
- Same-file C calls compile as near calls; cross-module calls use far calls.
  An `extern` ASM helper compiles to a far call, and `ccheck` normalizes the
  linker translation.
- Far calls resolve through exact names in `notes/functions-reloc.csv`
  (case-sensitive, e.g. `FUN_2000_3e31`) and the manifest for recovered
  functions.  A far call to an unrecovered function is fine if the extern
  name matches `functions-reloc`; a near call to an unrecovered function is
  only fine if the function is recovered in the same C file.
- Function order in a file can change register allocation.  Keep verified
  file order.

### Specific expression-form examples

- `get_command`: use `unsigned char c` and switch on
  `(unsigned char)input_type()` to get `sub ah,ah` rather than `cwde`.
- `hero_commands_ship`: use `unsigned char *q` for `q[0x1b] == hero_index`;
  `char *` promotes to a word compare.
- `tax_free_permit`: `int t/i` gives the frameless target; `unsigned char`
  locals add a frame.
- `fill_far`: loop condition must be `count != 0`, not `count > 0`
  (`jne` vs `jg`).
- `menu_display`: `FUN_2000_3e31` returns `char` (target has `cwde`); the
  last two prototype parameters must be `(names, 1)` to get the target push
  order.  It also sets `list_count = items` before `max_name_length`.
- `int66_*` wrappers use the 14-byte MSC `union regs` layout and
  `_int86`/`_int86x`, with a word `word_5e6` gate.  `int66_ah3` needs
  `((unsigned)_int86(...) & 0xff) != 0` for the target
  `sub ah,ah; cmp ax,1; sbb ax,ax; inc ax` idiom.
- `read_far_word_61a`: use the intermediate form
  `v = *far_ptr_61a++; v <<= 8; v += *far_ptr_61a++;` (the folded
  `(hi << 8) + ...` form emits `mov ah,al`).
- `0x0AC13`: use a `do { ... } while (1);` loop, not `for`/`while`, to get
  the target loop layout.
- `0x0E944`: use an unsigned loop variable and compare
  `*(char **)(p + 2) == q`; `ship_slot` returns `char *`.
- `sum_bytes_with_flag`: `i = 0; sum = 0; flag = 0; while (i < n)` gives the
  target register zeroing order.
- `count_dups`: use `for (j = i; ++j < 5; )` with `p[j] == p[i]` for the
  44-byte target register loop.
- `show_flag_bits`: the loop variable must be `unsigned` so MSC emits `shr`
  rather than `sar`.
- `int_to_dec`: `buffer += 0x10; *--buffer = 0;` reproduces the target
  `sub bx,-0xF`; plain `buffer += 15` gives `add bx,0xF`.
- `read_record_data`: parameter order `(int a, void *c, int b, long d)` is
  significant for the target prologue.
- `read_record_far`: the far words must be passed as
  `(unsigned long)d >> 16` and `(int)d`.
- `max_crew_field`: local `slot/best/v` without a local `p` gives `best` at
  `[bp-1]`.

The detailed per-function notes are in `notes/findings/c-recovery-triage.md`
and in the comments at the top of the recovered C files.

## 7. Naming data and symbols

`notes/names.csv` is the manual name registry.  The address is in Ghidra
coordinates for code (image offset + `0x10000`) or a DS offset for data.  The
`source` column records the proof: a signature instruction, comparison,
interrupt number or table.  Do not add a name without evidence.

Names used by the C code must match the names `ccheck` can resolve:
`notes/names.csv`, `notes/targets.csv`, `notes/functions-reloc.csv`,
`notes/rt-match.csv`, and the manifest itself.  A far call to an unrecovered
function is valid only when the extern name exactly matches one of those
registries.  A near call to an unrecovered function is not resolvable: recover
it in the same C file.

## 8. Finishing a work item

1. The new function is `codegen-match` in `notes/c-functions.csv`.
2. Run `tools/ctriage.py` and `tools/cclassify.py`.
3. Update `notes/names.csv` if names were added.
4. Update `docs/status.md` and, for a methodological finding, the relevant
   `notes/findings/*.md`.
5. If a worked stub was solved, update or remove it from `src/main/worked/`.
6. Run the full `python tools/ccheck.py` and report the output.
7. Do not commit unless the user asks.  Never commit generated work files.

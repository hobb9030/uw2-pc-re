# Tools: findings on MASM encodings

Short notes so we do not step on the same rake twice. Date: 2026-12-09, updated 2026-12-10
(session 2: monolith, §4).

## 1. Capstone in 16-bit mode uses 386 names

```
capstone (CS_MODE_16):  0x99 → cdq    0x98 → cwde    0x60 → pushaw   0x61 → popaw
in 16-bit code this is:  cwd         cbw          pusha         popa
```

Two more substitutions of the same kind, important for counters: the direct far call `9A` capstone names
**`lcall`**, the direct far-jmp `EA` — **`ljmp`** (while `call`/`jmp` with `far ptr [mem]` remain
`call`/`jmp` with an indirect operand). Because of this `tools/icensus.py` until 2026-12-10 showed
"far call 1" instead of 5,202.

If the name is translated as is, the generator considers the instruction to be 386, wraps it in `.386`
and gets `66 99` instead of `99` — the bytes diverge, and auto-fixup rolls the instruction back to `db`.
The aliases (`cdq→cwd`, `cwde→cbw`, `pushaw→pusha`, `popaw→popa`) cure this. Effect:
`___setargv` — was 0 instructions as mnemonics, became 208 of 226.

## 2. `.386` only around the instruction

```
         .286 ... push ax ... .386 cdq .286 ... push ax
bytes:   50         66 99               50          ← 16-bit operands are preserved
```

And `.386` at the start of the file switches the segment to 32-bit operands (`push ax` → `66 50`)
and breaks byte-exactness. Therefore in `tools/mkasm.py` — pointwise enabling.

## 3. What MASM cannot do (stays as `db`)

| Case | Reason |
|---|---|
| `add/sub/cmp/and/sbb ax, imm8` | MASM chooses the shortest form `83 /r ib` (`add ax,2` → `83 C0 02`), while MS C emitted the accumulator form `05 iw` (`05 02 00`). Checked by listing: `add ax, 2` and `add ax, 0002h` give the same |
| `call 0FC4h:6052h` | numeric `seg:off` is not accepted (A2069), `far ptr` either |
| A far jump with a numeric `seg:off` — **fundamentally** inexpressible | Checked three times (2026-12-10): `call far ptr 2DFFh:7837h` → A2069 "Segment, group or segment register expected"; `SEG3V equ 2DFFh` + `call far ptr SEG3V:7837h` → the same A2069 (a segment/group name is needed, not a constant); two real segments (`SEG0C`/`SEG3C`) + `call far ptr SEG3C:loc_7837` → **A2198 "Invalid fixup type for BIN"**. Reason: the segment word of a far call is a relocation, and in the `-bin` + `org` model fixups are not resolved (the value appears only when the program is loaded by DOS). Therefore 4,244 such jumps remain `db` — this is not debt, but a limit of the tool |
| `aad 58h`, `aam ..` | MASM knows only the form without an operand |
| near `jcc` (`0F 8x`) | a 386 form, not expressible in `.286` (A2050 "Jump distance not possible"). In `MAIN.EXE` there is **one** such (`0x2924B`) |
| `pop fs:[bx+si]` | MASM accepts DS/ES/SS/CS in `.286`, but not FS/GS (A2030) |
| `int 3` encoded as `CC` in the image | MASM gives `CD 03`; we write `db 0CCh` |
| A jump beyond the segment | the target is not in the segment — a label cannot be placed |

## 4. Monolithic source per segment (`tools/mkmonolith.py`) — works

**What it is.** One `.asm` per code segment instead of ~380 files per segment. In a per-function
file, a jump to an address in *another* function cannot be expressed with a label (it is not there), so such
jumps remain bytes. In the monolith they become ordinary `call`/`jmp` with labels.

**Result (reproduction: `& $PY tools/mkmonolith.py`, ~7 s):**

| Segment | Bytes | Functions | Covered functions | db runs | Instructions as mnemonics | as bytes | Data, B | Labels | Rollbacks |
|---|---|---|---|---|---|---|---|---|---|
| SEG0 | 64,576 | 491 | 56,844 | 130 | 24,915 | 209 | 10,144 | 347 | 209 |
| SEG1 | 59,824 | 282 | 50,332 | 82 | 17,659 | 201 | 17,560 | 206 | 201 |
| SEG2 | 64,000 | 303 | 53,755 | 119 | 18,106 | 171 | 19,960 | 157 | 171 |
| SEG3 | 34,176 | 233 | 29,565 | 66 | 10,838 | 75 | 8,325 | 158 | 75 |
| **Σ** | **222,576** | 1,309 | 190,496 | 397 | **71,518** | 656 | 55,989 | 868 | 656 |

* 222,576 B = **100%** of code segments (per-function files had 222,443 B in 40
  intervals, 99.9%; the remainder is alignment at the joints).
* Instructions as mnemonics **71,518** vs 66,467 mnemonic lines in 1,534 files:
  the difference is transitions across function boundaries (by labels) and code that Ghidra did not see
  (`notes/code_ranges.csv`, 5 ranges = 275 B), minus 21 jump tables that
  previously looked like instructions (`notes/data_ranges.csv`).
* Each segment was checked in three independent ways: `mkmonolith.py` itself (assembly and
  comparison with the image), `tools/asmdiff.py` and the full pipeline (`build.py --stage m4`
  → A1–A5, sha256 `6a02745a…3eeb`).

**Where the 222,576 B go** (`& $PY tools/mkmonolith.py --report`):

```
segment     total  mnemonics      db   data  undecoded  rollbacks
SEG0        64576      55070    1758     7732            16      209
SEG1        59824      42895    7423     9492            14      201
SEG2        64000      44567    9165    10245            23      171
SEG3        34176      26088    3467     4611            10       75
TOTAL      222576     168620   21813    32080            63      656
check: 168620 + 21813 + 32080 + 63 = 222576
```

"db" (21,813 B) by reason: far jump with a numeric `seg:off` — 21,220 B (inexpressible in the `-bin`+`org`
model, see §3), jump target outside the segment (194 near calls) — 582 B, redundant
segment prefix — 17 B, `aad/aam` — 4 B, 386 form — 2 B, `int 3` — 1 B. "Data"
(32,080 B) — regions outside Ghidra functions (tables, strings, alignments) plus 21 marked
jump tables from `notes/data_ranges.csv`.

**How it is built (one pass, no function list and no sorting):**

1. `coverage_runs` — Ghidra function intervals are merged; 68 nested/overlapping
   functions collapse by themselves, "holes" are simply uncovered regions.
2. `decode_runs` — capstone walks each covered run (run boundaries = resync
   points), output `{offset: instruction | None}`.
3. `build_items` — we walk offsets 0…N: first labels (function start + jump targets),
   then the instruction from (2) or a `db` run to the next boundary. Order and coverage
   are obtained by construction: every byte is emitted exactly once — that is why both
   "element order after closing holes" and the `0x3DE`/`0x424` mismatches disappeared (they were
   a consequence of `fill_holes`, which cut and glued elements).
4. `ensure_labels` — if a jump target lands inside an instruction, a label is inserted by splitting
   the element; the address is absolute (`org`), so the bytes do not change.

**Auto-fixup — from the JWasm listing (`-Fl`), element by element.** Three mechanisms:

* assembly error → JWasm names the **line number**, `render_with_map` converts it to the index
  of the element, exactly that one goes to `db` (otherwise `-e500`: by default JWasm stops at 50 errors);
* a **shift** (different instruction length) is detected by comparing offsets in the listing;
  it is cured by rolling back one element — **the culprit of the previous line**, after which the stream
  aligns (a direct byte comparison cannot do this: one instruction shorter by a byte gives
  thousands of "mismatches");
* independent encoding differences (the same length) are rolled back all at once.

**Pitfalls discovered along the way (all verified):**

| Pitfall | Symptom | Solution |
|---|---|---|
| MASM itself shortens `jmp`/`jcc` to short | segment length does not match by N bytes, thousands of mismatches | print the form by opcode: `short` (`EB`/`70..7F`/`E0..E3`), `near ptr` (`E9`) |
| redundant segment prefix (`3E 58` = `pop ax`) | MASM drops the prefix → −1 B | such instructions go straight to `db` |
| `test r/m, r8` / `xchg r/m, r8` on two registers | same length, different bytes (`84 C7` vs `84 F8`, `86 E0` vs `86 C4`) | print operands in MASM order: `test al, bh`, `xchg ah, al` |
| far jump "through memory" (`FF /3`, `FF /5`) | if written as `lcall [bp+0Ah]` — does not assemble | `call far ptr [bp+0Ah]` → `FF 5E 0A`, `call far ptr cs:[22Dh]` → `2E FF 1E 2D 02` (checked by listing). Only far jumps with a **numeric** `seg:off` remain in `db` |
| the listing truncates the bytes field (≤12 per line) | "bytes do not match" out of nowhere | offsets in the listing are always correct; compare bytes by prefix |
| `-e500` / `-Flfile` | `Cannot open file: "500"` — an option without a value | the value is written **joined** to the flag |
| duplicate function names in `notes/functions.csv` (`caseD_0`, `___setargv`) | A2056 `Symbol already defined` | deduplication: second occurrence → `name_XXXXX`, invalid/reserved → `f_XXXXX` |

**What remained as bytes (656 instructions, 0.9%):** 655 — the accumulator form
`add/sub/cmp/and/sbb ax, imm8` (see §3), 1 — `pop fs:[bx+si]` (A2030). There are no other categories.

**Connection to the build (since session 2 — the main mode).** `tools/build.py --stage m4` calls
`mkmonolith.py` (generation to `src/main/asm`, assembled `.bin` — to `work/mono`), then
`asmgen.py --asm-mode mono` assembles the monoliths and compares each with the image; coverage is printed
per segment (64576/64576, 59824/59824, 64000/64000, 34176/34176). Generation is deterministic:
a repeated run gives the same bytes, so the `.asm` files live in git as ordinary sources.

**Names.** They live in the manual registry `notes/names.csv` (`addr;name;source`, address in the
Ghidra system) and are merged over the Ghidra export (`mkmonolith.load_functions(csv, names)`). An address in
the registry can be not only a function start but any instruction start inside it —
such labels are added by `build_items(extra_labels=…)`. Unapplied entries are printed as
`WARNING: … not applied` (protection against addresses in the wrong coordinate system). Ghidra is no longer needed for
renames: edit the CSV → `build.py --stage m4`.

**Readability of far jumps.** In the comment of a `db` line is the flat target address:
`db 9Ah,37h,78h,0FFh,2Dh ; 02B67: far call -> SEG3:f_35827` (computed as `seg*16+off`;
the segment word in the image already has a relocation and is resolved via `AddrIndex`).

Per-function files (1,534) were **deleted after saving**: commit `7f255ea` (full history)
and `work/archive/perfunction_asm.zip`. The `--asm per-function` mode remains in the tools, but
there are no files for it in the working tree — its error message directly says where to get them.

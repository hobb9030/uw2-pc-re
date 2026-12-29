# Instructions for AI agents and AI-assisted contributors

This file is a practical contract for work inside `src_dos/`.  Read it before
changing code.  The human contributor remains responsible for every
AI-assisted change.

## Task

Recover the **original C source functions of `MAIN.EXE`** from the project's
byte-exact stage-1 assembly.  This is not the portable-port task.

**Original C stays C; original ASM helpers stay ASM.**  Do not add portable
port test modules.  Do not rewrite recovered code into modern C or refactor it
for style.  A function is accepted only when Microsoft C 6.00A produces the
target bytes and correct relocation targets.

## Mandatory rules

1. **Never add, request, generate or copy game files:** original executables
   (`MAIN.EXE`), data archives, graphics, music, sound, text banks, save files
   or extracted assets.  The user supplies a legally obtained `MAIN.EXE`
   locally; its path belongs in the gitignored `work/toolchain.json`.
2. **Never add** Microsoft C 6.00A, DOSBox binaries, or other third-party
   toolchain files to the repository.  Use `tools/setup_toolchain.py`.
3. **Do not commit** unless the user explicitly asks.  In particular, do not
   commit `work/`, `uw2_orig/`, local paths, generated objects or logs.
4. **English only** in code comments, identifiers, documentation and commit
   messages (when a commit is requested).
5. **Preserve the baseline.**  Before starting, run `python tools/ccheck.py`
   and expect `checked 292: full 292, partial 0, failed 0, regressions 0`.
   After every change, the already-recovered functions must still pass.
6. **Verify, do not guess.**  A claim is accepted only on `ccheck` output
   (status `codegen-match`, with fixups verified).  `c-frame`,
   `c-frameless` and other classes are leads, not proof.
7. **Do not invent** addresses, names, sizes, relocation targets, test results
   or compiler behaviour.  If a value or a C form is unknown, mark it and ask.
8. **Do not force** a function into C when the evidence points to hand-written
   assembly.  Known likely-ASM functions are listed in `docs/status.md`.

## Where to look first

- `README.md`
- `docs/status.md`
- `docs/recovery-guide.md`
- `docs/toolchain-setup.md`
- `notes/README.md`
- `notes/findings/c-recovery-triage.md`
- `notes/findings/c-layer-oracle.md`
- `notes/c-functions.csv` (the authoritative accepted list)

## Environment and commands

Run all commands from the `src_dos` directory.  The workspace is standalone;
`tools/toolconfig.py` resolves the compiler, DOSBox and `MAIN.EXE` from
`work/toolchain.json` or environment variables.

```sh
python tools/setup_toolchain.py --check
python tools/ccheck.py
python tools/ccheck.py --only <symbol> --diff
python tools/ccheck.py --update
python tools/ctriage.py
python tools/cclassify.py
python tools/list_candidates.py
python tools/show_target.py 0x32C39
```

The scripts are Python; on Windows use the Python 3.13 interpreter available
on the machine.  `ccheck.py` compiles 119 C files in one DOSBox batch, so a
full run takes longer than `--only`.  A full run is still the baseline gate.

## Recovery workflow

1. Pick a small `unknown` row from `notes/c-triage.csv`.  Prefer complete
   leaf, wrapper or accessor functions with only far calls (or calls to
   functions already recovered in the same file).  `list_candidates.py` shows
   small complete candidates and their resolved calls.
2. Read the target assembly with `tools/show_target.py <image-offset>` and
   check the call/relocation evidence in `notes/functions-reloc.csv`,
   `notes/names.csv`, `work/function-ranges.csv` and
   `work/calls_resolved2.txt`.
3. Write the C in a file under `src/main/c/`.  Use the original module
   grouping: a near call in the image requires both functions in the same C
   file.  A far call to an original ASM helper stays an `extern` declaration.
4. Register the function in `notes/c-functions.csv` with the exact image
   offset, target size, OMF symbol and source path.
5. Run `ccheck --only <symbol> --diff`.  Iterate only on real C differences:
   source expression form, local variables, parameter types/order, module
   context, signedness, loop form.  Do not paste instructions into C unless
   the original is proven to be inline assembly.
6. After the function matches, run `ccheck --update`, then
   `ctriage.py` and `cclassify.py`.  Update `docs/status.md`, `notes/names.csv`
   and findings if the change affects them.
7. Re-run the full `python tools/ccheck.py` and confirm the baseline is still
   green.

## Compiler and image facts that matter

- Toolchain: MSC 6.00A, `cl /c /AM /Ox /Os`,
  `link /PACKCODE /FARCALLTRANSLATION`.
- Compare code modulo FIXUPP relocations.  Raw target/object hex comparisons
  are misleading when data or target addresses appear.
- A link-time translated far call in the image is
  `NOP; PUSH CS; CALL NEAR rel16`; `ccheck` normalizes it.
- Same-file C calls compile as near calls; cross-module calls use far calls.
- `_fastcall`: word arguments go in AX, DX, BX and near pointers use BX;
  OMF publics are `@name`.  `_pascal` functions exist too and use `retf N`.
- Byte parameters/arguments often produce `sub ah,ah`/byte compares.  Struct
  by value can be passed on the stack.  `switch` helpers sometimes need a
  mutated/returned pointer parameter.
- A negative result often reflects register allocation, not different C.
  Test source forms, local-variable sets/slots, parameter order/types and
  translation-unit context.
- Function boundaries are not always the `functions-reloc` size.  Check the
  next function start and `notes/c-triage.csv` extent; some entries are split
  fragments or unlisted code.
- MSC 6.00A's output can depend on previously compiled functions in the same
  translation unit.  Keep verified file order; do not reorder existing files
  without re-running the baseline.

The full version of these facts is in `docs/recovery-guide.md`.

## What to report

For a recovery change, report:

- the function name(s), image offset(s), size(s) and source file(s);
- the exact `ccheck` result (and `--diff` evidence for a hard case);
- the commands run and their results;
- updates to the manifest, names, triage or findings;
- anything still uncertain or unverified.

Do not claim that a function matches if `ccheck` was not run.  Do not claim
that the port or stage-1 build passed unless the corresponding command was
actually run.

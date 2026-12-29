# UW2 DOS C-recovery workspace (`src_dos`)

This directory is a self-contained workspace for recovering the **original C
sources of `MAIN.EXE`** from the project's byte-exact stage-1 assembly.  It is
intended for contributors who want to help with the recovery using their own
AI models and agents.

The 16-bit MS-DOS game **Uncharted Waters: New Horizons** (KOEI, 1994) was
compiled with Microsoft C 6.00A (`cl /c /AM /Ox /Os`) and linked with
`link /PACKCODE /FARCALLTRANSLATION`.  A recovered C function is accepted only
when the same compiler produces byte-identical code at the same image offset
and all relocation targets are correct.  The verdict is produced by
`tools/ccheck.py` against the original `MAIN.EXE`.

This is **not** the port.  The rule is: **original C stays C; original ASM
helpers stay ASM**.  Do not add portable-port test modules or refactor the
recovered functions into modern C.

## What is in this directory

| Path | Contents |
|---|---|
| `src/main/c/` | 292 recovered `codegen-match` functions in 119 C files. |
| `src/main/asm/` | The reconstructed stage-1 monolith assembly (`seg0_mono.asm` … `seg3_mono.asm`), the target material for recovery. |
| `src/main/worked/` | Worked stubs for hard/open attempts with the target assembly and the best C so far. |
| `notes/c-functions.csv` | The manifest: image offset, size, symbol, source file, flags and status for every recovered function. |
| `notes/c-triage.csv` | Function inventory and conversion triage (recovered, switch-candidate, asm-known, runtime, artifact, unknown). |
| `notes/c-classes.csv` | Heuristic C/asm classification of the unknown rows (a lead, not proof). |
| `notes/names.csv`, `notes/targets.csv`, `notes/rt-match.csv` | Name/data/runtime symbol registries used by `ccheck`. |
| `notes/functions-reloc.csv` | Relocated Ghidra inventory: function starts/names. |
| `notes/data_ranges.csv` | Audited code and jump-table ranges. |
| `notes/findings/` | Detailed method and triage findings from the recovery campaign. |
| `tools/` | The recovery tools (`ccheck`, `ctriage`, `cclassify`, `dosrun`, `omf`) plus setup/listing helpers. |
| `work/function-ranges.csv` | Ghidra body chunks per function, used by `cclassify`. |
| `work/calls_resolved2.txt` | Snapshot of small candidate functions with resolved call targets. |
| `work/toolchain.json` | Local paths to the user's compiler, DOSBox and `MAIN.EXE` (gitignored). |
| `uw2_orig/` | Optional local location for the user's `MAIN.EXE` (gitignored). |

## What is not included

The package never includes game data or third-party binaries:

- the original `MAIN.EXE` and other game files;
- Microsoft C 6.00A (`msc/BIN`, `msc/INCLUDE`, `msc/LIB`);
- DOSBox.

The user must supply these locally.  The `src_dos` workspace records their
paths in `work/toolchain.json`; no tool needs an absolute path hardcoded in
the repository.

The reconstructed assembly in `src/main/asm/` is the project's own
interoperability research material.  It is not the original executable or a
redistributable copy of the game.  Read `../LEGAL.md` and
`../CONTRIBUTING.md` before contributing.

## Requirements

- Windows with Python 3.13 (the original recovery environment); Python 3.10+
  should work for most tooling.
- A legally obtained English MS-DOS release of the game, specifically
  `MAIN.EXE` with the expected size and layout.  The expected image hash is
  recorded in `src/segmap.json`.
- Microsoft C 6.00A compiler kit: a directory containing `msc/BIN/CL.EXE`,
  `msc/INCLUDE` and `msc/LIB`.  The recovery tools run `cl` inside DOSBox.
- DOSBox 0.74 (the original workspace used `DOSBox.exe`) or a compatible
  DOSBox-X executable.
- `capstone` for Python (`pip install capstone`), used by `cclassify.py` and
  optional instruction-level `ccheck --diff`.

## Quick start

From this `src_dos` directory:

```sh
# 1. Record paths to the local toolchain and the user's MAIN.EXE.
python tools/setup_toolchain.py \
  --msc "C:\path\to\msc6-run" \
  --dosbox "C:\path\to\DOSBox-0.74\DOSBox.exe" \
  --game "C:\path\to\uw2_orig\MAIN.EXE"

# 2. Validate the configuration.
python tools/setup_toolchain.py --check

# 3. Confirm the 292-function baseline.
python tools/ccheck.py
```

The expected result is:

```text
checked 292: full 292, partial 0, failed 0, regressions 0
```

If `setup_toolchain.py` sees the MSC kit or DOSBox in another place, point it
there explicitly.  Environment variables `UW2_MSC_KIT`, `UW2_DOSBOX` and
`UW2_MAIN_EXE` override `work/toolchain.json`.

## Current baseline (snapshot of 2026-12-29)

- 292 functions in 119 files under `src/main/c/` are `codegen-match`.
- `tools/ccheck.py`: `checked 292: full 292, partial 0, failed 0, regressions 0`.
- `notes/c-triage.csv` (1352 rows): 292 recovered-C, 17 switch-candidates,
  15 asm-known, 32 runtime, 7 artifacts, 989 unknown.
- Over the 989 unknown rows: c-frame 670, c-frameless 195, c-frame-bp 46,
  asm-bp-noframe 30, frame-lowlevel 26, asm-lowlevel 20, c-frame-inline-asm 2.
- `notes/names.csv`: 316 entries.
- Stage-1 is **A1–A5 green** in the main development tree; the file SHA-256
  is `6a02745af59b9a95918b42c2e5f8fe249a05f2d48bb33a6d54599536cb1a3eeb`.
  The C files are not part of the stage-1 executable, which is still built
  from the original assembly.

The detailed session-36 batch record and the list of open attempts are in
`docs/status.md`.

## Fast workflow for one function

1. Pick an `unknown` row from `notes/c-triage.csv` (small leaf/wrapper first).
   `tools/list_candidates.py` prints small complete candidates with resolved
   calls.
2. Read the target assembly:

   ```sh
   python tools/show_target.py 0x32C39
   ```

   The address is an image offset.  Use `--ghidra` for addresses from
   `notes/functions-reloc.csv` (which are image offset + 0x10000).
3. Write or update a C file under `src/main/c/`.  Follow the original source
   module boundaries: functions that call each other with a near call in the
   image must be recovered in the same C file.
4. Add a manifest row to `notes/c-functions.csv`:

   ```text
   image_offset;size;symbol;source;flags;status
   0x32C39;86;add_crew_member;src/main/c/add_crew_member.c;/AM /Ox /Os;codegen-match
   ```

5. Check the function:

   ```sh
   python tools/ccheck.py --only add_crew_member --diff
   ```

   Use `--update` to write the resulting status into the manifest after the
   source is final.
6. Recompute the derived tables:

   ```sh
   python tools/ctriage.py
   python tools/cclassify.py
   ```

7. Update the state documentation and any findings notes.  Keep the baseline
   green and never turn a previously verified `codegen-match` into a failure.

## Reading order for a new contributor or AI session

1. `AGENTS.md` — the rules for AI-assisted work in this workspace.
2. `docs/status.md` — the verified baseline, the latest batch and open work.
3. `docs/recovery-guide.md` — the recovery method, compiler facts and
   verification details.
4. `docs/toolchain-setup.md` — compiler/DOSBox/game setup.
5. `notes/findings/c-recovery-triage.md` — the deep inventory and triage
   findings; `notes/findings/c-layer-oracle.md` — the proof that the C layer
   is MSC 6.00A.
6. `notes/c-functions.csv` — the authoritative list of accepted functions.

## Contributing

See `CONTRIBUTING.md`.  In short:

- keep each change focused on one function or one coherent small batch;
- include the C source, the manifest row, and any name/triage updates;
- show `ccheck` output and the exact commands run;
- never commit game files, compiler binaries, DOSBox, extracted assets or
  private dumps;
- do not claim a match you have not verified.

## License

The project's own code and documentation are MIT licensed (see
`../LICENSE`).  The game and its code, graphics, music, text and trademarks
remain the property of Koei Tecmo Games.  The reconstructed assembly is
research material and does not grant any right to the original game.

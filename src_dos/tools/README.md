# Recovery tools

These are the C-recovery tools from the main UW2 development tree, adapted to
run from the standalone `src_dos` root.  All paths are resolved relative to
`src_dos`; local tool locations come from `work/toolchain.json` or the
`UW2_*` environment variables.

## `ccheck.py`

Compile recovered C with Microsoft C 6.00A in DOSBox and compare the object
code with the image, masking FIXUPP relocations and normalizing the
`/FARCALLTRANSLATION` form.  After a code match it verifies relocation targets.

```sh
python tools/ccheck.py
python tools/ccheck.py --only <symbol> --diff
python tools/ccheck.py --source src/main/c/kbd.c
python tools/ccheck.py --update
python tools/ccheck.py --include <dir> --flags "/AM /Ox /Os"
```

The manifest is `notes/c-functions.csv`.  A full run is the baseline gate:
`checked 292: full 292, partial 0, failed 0, regressions 0`.

## `ctriage.py`

Regenerates `notes/c-triage.csv` from `functions-reloc.csv`,
`c-functions.csv`, `names.csv`, `data_ranges.csv`, `src/segmap.json` and the
image.  `--out -` prints instead of writing.

## `cclassify.py`

Classifies the unknown triage rows by frame/low-level instruction evidence and
rewrites `notes/c-classes.csv`.  It reads `work/function-ranges.csv` and
requires `capstone`.

## `dosrun.py`

Runs a batch file inside DOSBox and prints the log files.  `ccheck.py` uses it
to compile; it can also be used directly for experiments.  The DOSBox path may
be passed with `--dosbox`, set with `UW2_DOSBOX`, or configured in
`work/toolchain.json`.

## `omf.py`

Minimal OMF object parser used by `ccheck.py`.  No standalone use is needed.

## `setup_toolchain.py`

Validates and records local paths to the MSC 6.00A kit, DOSBox and `MAIN.EXE`:

```sh
python tools/setup_toolchain.py --msc <dir> --dosbox <exe> --game <MAIN.EXE>
python tools/setup_toolchain.py --check
```

It only writes `work/toolchain.json` (gitignored); it never copies the
compiler, DOSBox or game files into the repository.

## `show_target.py`

Prints one function's target assembly from `src/main/asm/seg*_mono.asm`:

```sh
python tools/show_target.py 0x32C39
python tools/show_target.py 0x1005D --ghidra
```

The default address is an image offset (the manifest/triage coordinate).
`--ghidra` subtracts `0x10000`.

## `list_candidates.py`

Lists small, complete `unknown` candidates with resolved call targets, using
the manifest, `functions-reloc.csv`, `names.csv` and the image.  This is the
script that produced `work/calls_resolved2.txt`:

```sh
python tools/list_candidates.py
python tools/list_candidates.py --max-size 60 --limit 40
```

The default filters are 6–90 bytes, c-frame/c-frameless/c-frame-bp and a
complete return instruction.  The list is a lead, not proof.

## Not included

The full main-project tool set (stage-1 assembler, linker, monolith
generator, port build/check scripts and data-format tools) is intentionally
not copied here.  The `src_dos` workspace is only the C-recovery loop:
target assembly, recovered C, registries and the verification tools.

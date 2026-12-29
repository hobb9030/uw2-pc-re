# Contributing to the src_dos C-recovery workspace

Thank you for helping recover the original C sources of `MAIN.EXE`.  The
project needs small, verifiable changes, not large unverified dumps.

Read `AGENTS.md`, `README.md`, `docs/status.md` and
`docs/recovery-guide.md` before starting.

## What a contribution should contain

For each recovered function or small batch:

1. the C source under `src/main/c/`;
2. a manifest row in `notes/c-functions.csv` with the exact image offset,
   target size, symbol, source path, compiler flags and status;
3. any proven names added to `notes/names.csv` (with the evidence in the
   `source` column);
4. updates to `notes/c-triage.csv` / `notes/c-classes.csv` produced by
   `tools/ctriage.py` and `tools/cclassify.py`;
5. updates to `docs/status.md` and any relevant
   `notes/findings/*.md`;
6. if a worked stub was solved, the updated or removed stub in
   `src/main/worked/`.

## Verification

From the `src_dos` directory, run:

```sh
python tools/ccheck.py --only <symbol> --diff
python tools/ccheck.py --update
python tools/ctriage.py
python tools/cclassify.py
python tools/ccheck.py
```

Attach or quote the full `ccheck` summary.  A function is complete only when
its status is `codegen-match`, not `codegen-match-partial`.  If the baseline
`checked 292: full 292, partial 0, failed 0, regressions 0` changes, explain
why; do not hide a regression.

## What not to commit

Never commit:

- the original `MAIN.EXE`, data files, graphics, music, text or save files;
- Microsoft C 6.00A, DOSBox or other third-party binaries;
- `work/` outputs, compiled objects/logs, `work/toolchain.json`,
  `uw2_orig/`, `_dosrun.conf`;
- local absolute paths;
- a reconstructed source or dump of an original ASM helper presented as
  original C.

The repository's `../LEGAL.md` and `../AGENTS.md` contain the full legal and
contribution policy.  The reconstructed assembly under `src/main/asm/` is
included here as the target material for the recovery campaign; it is not a
license to redistribute the game itself.

## The rule about original code

Original C stays C; original ASM helpers stay ASM.  A match produced by
injecting target instructions into C or by artificially shaping unrelated
code is not a recovery.  If no natural C form matches, record the evidence
and leave the function open.

## Submitting a change

1. Keep one logical change per branch/pull request: one function or a small
   coherent batch.
2. Describe the functions, offsets and source files.
3. Include the commands run and their exact results.
4. State what remains uncertain.
5. Do not commit unless the maintainer asks; a patch or a branch is fine.

## Licensing

Your original contribution is provided under the MIT License of the project.
The game and its code, graphics, music, text and trademarks remain the
property of Koei Tecmo Games and its affiliates.

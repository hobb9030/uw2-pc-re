# Prompt template for AI-assisted recovery

Copy the text below as the first message of a new AI session.  It is written
for a model/agent that can read and run files in the `src_dos` workspace.
Adjust the batch size and the selected functions.

```text
You are helping with the C-source recovery of the 1994 MS-DOS game
"Uncharted Waters: New Horizons" (KOEI).  The workspace is the src_dos
directory of the public uw2-pc-re repository; the original game executable
and toolchain are installed locally by the user and must not be uploaded,
copied into the repository, or included in any patch.

Task: recover the original C sources of <N> new functions from the
byte-exact stage-1 assembly.  This is not the portable port.  Original C
stays C; original ASM helpers stay ASM.  Do not add port test modules.

Read first, in this order:
  AGENTS.md
  README.md
  docs/status.md
  docs/recovery-guide.md
  notes/findings/c-recovery-triage.md
  notes/c-functions.csv

Before changing anything, run:
  python tools/setup_toolchain.py --check
  python tools/ccheck.py
The expected baseline is:
  checked 292: full 292, partial 0, failed 0, regressions 0
If the baseline is not green, stop and report the failure.  Preserve all
existing uncommitted work; do not commit unless the user asks.

Suggested selection for this session:
  <for example: the first three small unknown rows with only far calls,
   or the functions listed below>

Recovery loop for each function:
  1. Read notes/c-triage.csv and notes/c-classes.csv; choose an unknown row.
     Small complete leaf/wrapper/accessor functions are best.
  2. Read the target assembly:
       python tools/show_target.py <image-offset>
     Check calls and names in notes/functions-reloc.csv, notes/names.csv,
     work/calls_resolved2.txt and work/function-ranges.csv.
  3. Write the C source in src/main/c/.  Near calls in the image require the
     callee and caller to be in the same C file.  Keep the verified order of
     functions in an existing file.
  4. Add the manifest row in notes/c-functions.csv with image offset, target
     size, symbol, source path and flags /AM /Ox /Os.
  5. Run:
       python tools/ccheck.py --only <symbol> --diff
     Iterate on the C form (expression form, local variables, parameter
     order/types, signedness, translation-unit context).  Do not force
     hand-written assembly into C.
  6. When the function is codegen-match, run:
       python tools/ccheck.py --update
       python tools/ctriage.py
       python tools/cclassify.py
  7. Update notes/names.csv if new names were proven, and update
     docs/status.md and findings notes.
  8. Re-run the full python tools/ccheck.py and verify the baseline is still
     green.

Rules:
  - English only in code, comments and docs.
  - Never add or expose game files, compiler binaries, DOSBox, generated
    work files or local absolute paths.
  - Do not invent addresses, names, sizes, relocation targets or test results.
  - A claim is accepted only on ccheck output with status codegen-match.
  - Report the exact commands and results.  Say explicitly what you could not
    verify.
```

## Notes for the human contributor

- Keep the AI session focused on a small batch; a large unreviewed batch is
  hard to verify.
- Let the agent run the local checks.  Review its diff and the manifest rows
  yourself.
- Do not paste the original binary or large raw dumps into public prompts.
  The reconstructed assembly is already in the workspace; reference the
  relevant function instead of dumping a whole segment into chat.
- If a function is likely original ASM, record the evidence and move on.

# Instructions for AI agents and AI-assisted contributors

This file is a short, practical contract for agents working in this repository.
Read it before changing code. The human contributor remains responsible for
every AI-assisted change.

## Project context

- This is a work-in-progress C11/SDL3 native port of the 1994 MS-DOS game
  *Uncharted Waters: New Horizons*.
- The original game files are **not** in this repository and must never be
  added. The user supplies a legally obtained copy locally.
- The original game behaviour is the source of truth. Public research is a map
  of hypotheses and must be checked when it matters.
- The project's own code and docs are MIT licensed. The game is not.

## Mandatory rules

1. **Never add, request, generate or copy:** original executables, data files,
   graphics, music, sound, text banks, save files, game-art screenshots, or full
   disassembly/decompilation dumps. The reconstructed stage-1 assembly already
   maintained in `src_dos/` for the C-recovery campaign is the documented
   exception; the original executable and game data remain forbidden. Do not
   put hashes of private data in code changes unless they are already public
   research facts.
2. **Keep the repository data-free.** If a test needs original data, it must
   take a user-provided path at run time; it must never commit fixtures made
   from that data.
3. **English only** in code comments, identifiers, commit messages and docs.
   Translate new comments to English. Do not translate the game's user-facing
   text stored in the original data files.
4. **Preserve behaviour.** Use fixed-width types, keep 16-bit wrapping/sign
   semantics, preserve RNG call order and the 18.2 Hz tick. Do not refactor
   unrelated code while implementing a feature.
5. **Evidence markers:** keep `[F]`, `[D]` and `[G]` accurate. Do not upgrade a
   marker without a reproducible check. If you add uncertain behaviour, say so.
6. **Do not claim a build or test passed** without running it in the current
   environment. If you cannot run something, say exactly that.
7. **One logical change per pull request.** Update docs/status/roadmap when the
   change affects them.
8. **Do not invent** function addresses, offsets, test results, source
   references or citations. If a value is unknown, mark it or ask.

## Where to look first

- `README.md`, `LEGAL.md`, `CONTRIBUTING.md`
- `docs/status.md`, `docs/roadmap.md`
- `docs/research-methodology.md`
- `docs/architecture.md` and the relevant `src/uw2_*.c` module
- `research/` for public technical evidence
- `docs/ai-collaboration.md` for task shapes and prompt guidance
- `src_dos/README.md` and `src_dos/AGENTS.md` for the C-source recovery workspace

## C-source recovery workspace

The `src_dos/` directory recovers the original C sources from the byte-exact
stage-1 assembly. It is a separate task from the portable port: original C
stays C, original ASM helpers stay ASM, and port test modules are not part of
it. Read [`src_dos/AGENTS.md`](src_dos/AGENTS.md) before changing anything
under `src_dos/`. The workspace contains the reconstructed stage-1 assembly,
the recovered C files and the recovery tools; it does not contain the
original game files, the compiler or DOSBox.

## Build and check

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/SDL3
cmake --build build --config Release
```

The executable is `build/bin/uw2_port` (or `uw2_port.exe`). Original game data
must be provided at run time (default: `uw2_orig/`). This snapshot has no
public test target yet; do not pretend otherwise.

## Preferred working style

- Pick a small, verifiable task from `docs/roadmap.md` or an issue.
- Write down the claim/experiment before changing code when the task is
  research-flavoured.
- Use the original locally if available. Compare expected vs actual.
- Keep changes reviewable and explain uncertainty in the PR.
- When a task cannot be completed without original files or a build, produce a
  precise, self-contained description of what remains instead of faking it.

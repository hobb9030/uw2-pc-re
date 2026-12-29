# Research and porting methodology

The port is the second stage of a longer reconstruction effort. This document
explains how the research was done, how the port is being built, and how to
read the evidence markers in the source.

## Stage 1: byte-exact reconstruction (completed in the private tree)

The first goal was to reproduce the original `MAIN.EXE` from reconstructed
sources **byte for byte**, including:

- the MZ header and its 5,422 relocation entries;
- all seven image objects (four code segments plus data/prelude/runtime
  segments);
- the exact file size and SHA-256 hash.

This was achieved in the private development tree. The methods that mattered
and remain useful for the port:

- derive segment boundaries from the relocation table, not from guesswork;
- verify every reconstruction with hashes, size, header fields and relocation
  tables, not by eye;
- treat the original binary as the only final authority;
- use objective, reproducible gates (a verification script for each claim).

The reconstructed stage-1 assembly is published only as the target material for
the C-source recovery workspace under [`../src_dos/`](../src_dos/README.md).
The original binary and the byte-exact build pipeline are **not** included in
this public snapshot. The byte-exact result is used as a verified behavioural
specification and as a source of function addresses and data layouts. The
public research notes describe the resulting map and formats.

## Stage 2: native port (current work)

The port reimplements the verified behaviour in C11 with SDL3. The port is a
new codebase, not the original assembly and not a decompiled source dump. Its
source code and documentation are the MIT-licensed material in this
repository.

### Doc-first strategy

Early in the port the team disassembled each target instruction by instruction.
Later the workflow changed to **doc-first**:

- implement the logic from written behavioural documentation and the
  behavioural oracle (the original running in an emulator);
- verify selected points against the binary when necessary;
- keep the code, tests and notes clearly marked when something is based on
  documentation rather than on a byte-level check.

The evidence markers in the source make this distinction visible.

### Evidence markers

| Marker | Meaning | What it takes to change it |
|---|---|---|
| `[F]` | Verified fact about the original files or behaviour. | A reproducible command/observation from the original data. |
| `[D]` | Implemented from documentation or a behavioural oracle; not yet byte-verified. | A byte-level or instruction-level check against the original. |
| `[G]` | Guess, approximation or placeholder. | Proper research; do not present it as a fact. |

A feature marked `[D]` can be correct and can have passing behavioural tests,
but it is not the same as a feature verified against the original. In a
conflict, the original binary is the truth.

### Fidelity rules

- **Arithmetic:** keep 16-bit word semantics, truncation, signedness and
  overflow where the original has them.
- **Order of operations:** preserve the original order of calls, especially for
  the random number generator. Test outcomes often depend on it.
- **Time:** the game's native tick is 18.2 Hz. The port uses a fixed tick
  accumulator; do not change it without evidence.
- **Rendering:** the logical frame is 640x400 with 16 indexed colours. Palette
  behaviour and plane operations matter.
- **Data:** read values from the original files whenever possible; avoid hard
  coding tables that the original reads from disk unless the data is known to be
  constant.
- **Defaults:** when documentation and the original disagree, record the
  disagreement and follow the original.

### Testing in the private tree

The private working tree has an extensive verification harness:

- a C test binary for each data-driven subsystem (dialogue, list, table, map,
  save, services, etc.);
- independent Python checks that reconstruct the expected bytes or frames from
  the original data;
- differential runs of the original in DOSBox and the port with the same input
  script, comparing state or frames;
- 67 automated gates at the time of writing, with zero failures.

Most gates need the original game files. Removing that dependency, or making
it an explicit optional step, is part of preparing a public test harness.
Until then, treat the numbers as development evidence from the private tree,
not as an independently reproducible test suite in this repository.

## Translation and language policy

- The public documentation, comments and UI strings are in English.
- The original game's text, names and dialogue are used only from the user's own
  copy at runtime; they are not stored in this repository.
- Russian was the working language of the private research notebook. Public
  code comments and documents are translated/summarised into English. Where a
  comment cites a private note (`notes/findings/...`), that citation is kept as
  historical context; the public research pack is being expanded over time.

## Reproducibility expectations

For new claims and changes:

1. State the evidence and how to reproduce it.
2. Prefer a command, offset, hash or test over a prose assertion.
3. Mark anything unverified as `[D]` or `[G]`.
4. Keep the original files out of the repository and out of pull requests.

See [../research/](../research) for the public technical notes and
[collaboration.md](collaboration.md) for how to help.

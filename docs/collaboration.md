# Collaboration guide

Thank you for considering a contribution. The project is at a stage where a
small amount of focused work can have a large effect, especially if it closes
an open question with evidence.

## Before you start

Read, in this order:

1. [../README.md](../README.md)
2. [../LEGAL.md](../LEGAL.md) and [../LICENSE](../LICENSE)
3. [status.md](status.md)
4. [research-methodology.md](research-methodology.md)
5. The source module relevant to your task.

You need a legally obtained copy of the original English MS-DOS release to
test gameplay. You do **not** need to upload those files anywhere. Never commit
them, extracted assets, save files or substantial verbatim extracts from the
game.

## Useful skills

- C11, SDL3, low-level data structures and 16-bit integer arithmetic.
- 16-bit x86 / DOS reverse engineering and static analysis.
- File-format and compression research.
- Deterministic testing, emulator automation, screenshot/state comparison.
- OPL2/OPL3 audio and music-driver reverse engineering.
- Linux porting, CMake, CI and packaging.
- Technical writing and translation into English.
- Frontier AI research and agent orchestration, with human verification.

You do not need to be an expert in all of them. A focused, well-documented
pull request is more useful than a large unreviewable change.

## Data you should not commit

Never commit:

- original executables, data archives, images, sound, music, text banks or save
  files;
- extracted game assets or reference captures containing substantial game
  content;
- full disassembly/dumps of the original executable;
- personal data, account tokens or local absolute paths in committed code.

`uw2_orig/`, build outputs, binaries and common image/audio formats are ignored
by `.gitignore`. If you accidentally stage game data, unstage it and remove it
from the working tree.

## Types of contributions

### 1. Implement a missing game flow

Pick a small branch from [roadmap.md](roadmap.md). Read the relevant notes and
source. Keep the code in the existing module unless the architecture note says
otherwise. Add or update a verification check when possible. Mark uncertain
parts `[D]` or `[G]` and explain why.

Good first candidates:

- a single building submenu or action branch;
- a missing list type or dialog form;
- a formatter/decoder edge case;
- a small bug in an already ported screen.

### 2. Close a research question

Many behaviours are documented from a secondary source but not yet verified
against the original. Choose a small claim, design a minimal reproducible test
in the original and in the port, and record the result. Update the marker from
`[D]` to `[F]` only when the evidence supports it. If the original disagrees
with the documentation, record the discrepancy.

### 3. Test and platform support

- Add a test for a path you can exercise with your own legally obtained copy.
- Build on another compiler or on Linux and report the exact environment.
- Help move the data-driven test harness into the public tree without bundling
  game data.
- Improve packaging so the port can be shipped without any original files.

### 4. Documentation and translation

- Turn a private research note into a self-contained English document.
- Fix inaccuracies in the public research pack.
- Add a "how to verify this" command or procedure.
- Translate an unclear source comment into precise technical English.

### 5. Recover original C sources

The separate [`../src_dos/`](../src_dos/README.md) workspace recovers the
original C functions of `MAIN.EXE` from the byte-exact stage-1 assembly. It is
the right place for byte-exact C reconstruction, validation against the
original compiler and the function manifest. Read
[`../src_dos/AGENTS.md`](../src_dos/AGENTS.md) before changing that workspace.

### 6. AI-assisted work

If you have access to frontier AI models or agents, see
[ai-collaboration.md](ai-collaboration.md). The most valuable AI work is
usually not "write more code" but "answer this narrow question with a
reproducible experiment and a written evidence trail". AI output must be
reviewed by a human before it enters the main branch.

## How to submit a change

1. Open an issue or discussion for anything non-trivial so that the scope is
   clear before a large pull request.
2. Keep one logical change per pull request.
3. Describe:
   - what changed and why;
   - how you verified it (commands, test results, original-vs-port comparison);
   - what remains uncertain.
4. Do not include game data or local research dumps.
5. If a behavior differs from the original, include a minimal reproduction and
   state which side you believe is wrong. The original is the reference.
6. Be patient and kind in review. This is a volunteer, preservation-oriented
   project.

## Coding conventions

- C11, English comments and identifiers.
- Fixed-width integer types (`uint8_t`, `uint16_t`, `int32_t`, …) for game data.
- Preserve original arithmetic widths and ordering.
- Mark uncertain behaviour with `[D]` or `[G]` in comments and docs.
- Keep warning-clean builds on the supported compilers.
- Do not reformat unrelated code in the same change.

## Reporting bugs

Please include:

- operating system, compiler and version, SDL3 version;
- the commit or release you tested;
- the exact command line or in-game path;
- whether you used a legally obtained copy of the original;
- expected vs actual behaviour (a screenshot is useful, but do not attach game
  files);
- whether the same sequence works in the original game, ideally with the
  original's version/edition identified.

## Licensing of contributions

By submitting a pull request you agree that your original contribution is
provided under the MIT License, and that you have the right to submit it. Do not
submit third-party code unless its license is compatible and its attribution is
included. The game itself and any game assets remain the property of their
rights holders.

## Communication

Use the repository's issue tracker and discussions. For security or takedown
matters, contact the maintainers through the repository profile rather than
opening a public issue with sensitive details.

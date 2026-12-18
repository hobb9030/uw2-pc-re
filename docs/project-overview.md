# Project overview

## What this is

**UW2 PC Portable** is a work-in-progress native port of *Uncharted Waters: New
Horizons* for the 1994 English MS-DOS release. It reimplements the game's
behaviour in portable C11 and uses SDL3 for the platform layer (window, input,
display). The goal is a faithful, maintainable version that runs on modern
Windows and Linux systems and can also serve as a reference for future ports.

The project is not a from-scratch clone or a modern redesign. Keeping the
original semantics — including 16-bit arithmetic, frame/tick timing, probability
and data layouts — is part of the goal. The original game files remain the
authoritative specification. The port reads them at runtime and does not ship
them.

## Primary goals

1. **Run the game on modern systems.** Windows is the current development
   platform. Linux is a target; other modern desktop systems may follow.
2. **Preserve behaviour.** Reproduce the logic of the original DOS release,
   not merely its visible outcomes. Important operations use the same widths,
   rounding, ordering and RNG semantics as the original.
3. **Stay legal and data-free.** No original executables, archives, graphics,
   sounds, music, text banks or save files are distributed. Users supply a
   legally obtained copy.
4. **Leave a portable research trail.** The format notes, VM notes, source
   module map and open questions should let another developer or an AI agent
   continue the work without access to the private working tree.
5. **Make verification possible.** The internal development process uses
   differential tests, golden frames and data-driven gates. The public tree is
   being prepared to carry a runnable version of that harness.

## Non-goals

- Redistributing the game or its assets in any form.
- Emulating the original DOS machine as the primary product. A small 8086/VM
  interpreter inside the port is used for reconstruction and testing, not as a
  substitute for the port.
- A redesigned user interface, new gameplay or modern "quality of life"
  changes at this stage. Behaviour fidelity comes first.
- Supporting all regional releases. The target is the English MS-DOS release;
  the Korean and PC-98 versions are separate research subjects.
- Claiming that reverse-engineered material is free of third-party rights.
  The project's own code and docs are MIT-licensed; the game is not.

## Platforms

| Platform | Status |
|---|---|
| Windows x64 | Current development platform. Built and exercised locally. |
| Linux x64 | Explicit target. The portable build is provided, but this snapshot has not been validated on Linux and still contains Windows-oriented path defaults. |
| Other desktop platforms | Possible later. No support promise yet. |

## A note on the word "port"

The work started as a byte-exact reconstruction of the original `MAIN.EXE`
(the "stage 1" research) and then moved to a native C port (stage 2). The
public repository contains port code and research documentation, not the
original binary, the reconstructed assembly listing, or a distributable game.
Read [research-methodology.md](research-methodology.md) for the difference.

## Who this is for

- Developers interested in 16-bit DOS reverse engineering, game data formats
  and script virtual machines.
- C developers who want to help finish the native port.
- Testers with a legally obtained copy of the original game.
- AI-assisted contributors with access to larger analysis models who can help
  close the remaining research and implementation tasks.
- Preservationists and historians of 1990s PC games.

See [collaboration.md](collaboration.md) and
[ai-collaboration.md](ai-collaboration.md) for concrete ways to help.

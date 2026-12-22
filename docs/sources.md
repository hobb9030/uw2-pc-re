# Documentation and prior research used

This project did not start from zero. The early disassembly and format work
relied on a small set of public reverse-engineering projects, tool
documentation and the original game files. This page records those sources so
that later contributors can retrace our steps and so that attribution and
licensing are clear.

The original English MS-DOS release itself — its `MAIN.EXE`, data files and
behaviour in DOSBox — was always the final authority. Public research was used
as a map and as a set of hypotheses; every offset that mattered was checked
against our own files where possible.

## Primary prior art

### 1. JohanLi — Uncharted Waters: New Horizons Research

- Repository: <https://github.com/JohanLi/uncharted-waters-2-research>
- Related site/project: <https://github.com/JohanLi/uncharted-waters-2>
- License of the research repository: MIT (see its `LICENSE`).
- Snapshots consulted during development included commits `f6b5691` and
  `d43f78f`. The `raw/` game files in that repository were the same files we
  were analysing: the SHA-256 of `MAIN.EXE` and `SNR1.DAT`/`SNR1.MES` matched
  ours, which allowed us to use its file offsets directly.

What we used:

- `dialog-system/scripts/REVERSE_ENGINEERING.md` — container formats, the
  story-script VM, file offsets of loaders, readers, dispatcher and handler
  families, action opcodes, and the RNG address;
- `dialog-system/README.md` — the full model of dialogs, buildings and
  commands, used as a behavioural specification;
- `dialog-system/scripts/snr.ts` — a script disassembler/parser and its tests;
- `game-details/*.md` — ports, ships, crew, goods, naval combat, duels, fame,
  NPC navigation and the six character stories (used as the port's behavioural
  reference, always treated as hypotheses until checked);
- `save-editor/format.ts` — layout of save slots and the header;
- `scripts/ls11/index.ts` — LS10/LS11 codec;
- `scripts/**` — extractors for the world map, tilesets, portraits, goods,
  ports, fleet data, winds/currents and event art;
- `main-exe.ts` — machine-readable map of code/data offsets, DS globals and
  interesting call sites.

Limits: it does not contain a full disassembly of the game. The game code was
reverse-engineered only as far as the dialogue system and stories required.
It has no byte-exact rebuild or C++ port, and its offsets apply to the English
DOS release. The related website's data files were treated as a structural
reference, not as byte-exact data; some of its binary extracts did not match our
own unpacked data.

### 2. ASKA C. — daikoukai2-resource-tools and daikoukai2-starter

- Repository: <https://github.com/askac/daikoukai2-resource-tools>
- Related project: <https://github.com/askac/daikoukai2-starter>
- License: MIT (see each project's `LICENSE`).
- Documentation used: its `README.md`, `docs/formats.md` and
  `docs/architecture.md`, plus `PROVENANCE.md`.
- Tool documentation refers to a research commit `e9fb138`; the tool's docs
  describe the PC-98 release, but the container formats it implements were
  checked against our DOS files and matched.

What we used:

- independent Python implementations of LS10/LS11/LW11 archives, text banks and
  image records;
- documented format rules such as the 256-byte literal dictionary, big-endian
  offset tables, Wyle-coded LZSS streams, NUL-terminated records and four-plane
  image data;
- cross-checks for our own decoders and the limits of the encoder (for example,
  "do not shift existing offsets when importing").

The tool was not copied into this repository. Its MIT license and attribution
remain with its author.

The related `daikoukai2-starter` Godot project was used as a secondary
behavioural reference for the duel, tavern-gambling, sea and naval-battle
rules. Its rules were treated as hypotheses and checked against the original
documentation and our own files; no code from it was copied into this port.

### 3. KaronLabs — Uncharted Waters 2

- Repository: <https://github.com/KaronLabs/Uncharted-Waters-2>
- License of the remake code: MIT (see `remake/LICENSE`); the repository also
  contains Korean game data, which must not be redistributed.
- Snapshot examined: commit `512c780` (as recorded in the private inventory).

What we used:

- `uw2-ssot.md` — offset tables between the English and Korean releases and
  the `KOUKAI2.DAT` save-container layout. Each offset was treated as a
  hypothesis to be confirmed against our files; one ship-catalogue offset did
  not match and was corrected;
- historical save-editor sources `C HDD/HORIEDIT.C` and `HORIEDIT.H` — save
  structures and addresses;
- `C HDD/SIZER.C` — independent evidence for save sizes;
- DOSBox 0.74 and `run.bat` — a working reference environment for the original.

No Korean release files, extracted data or `work/` assets from that project are
included here. Page images and extracted data from the project were only used
as visual sanity checks where they came from the English release; they were
never treated as authoritative bytes.

### 4. UWNHTools / `ru.old_games.uwnh`

A Java toolkit (`graph`, `lzw`, `str` parsers and low-level utilities) consulted
locally for early format cross-checks. Its redistribution license was not
established, so no code from it is included and it is not a required
dependency. It helped confirm that the image and archive containers were
understood correctly.

### 5. Earlier snapshots and cross-check material

The private working tree also kept an older snapshot of the JohanLi research
for comparison, and an older public browser-site data export. These were used
only to compare versions and to establish which findings had changed. They are
not distributed here.

## Tool documentation used during the early stages

### Ghidra

- Project: <https://ghidra-sre.org/>
- Used for disassembly/decompilation of the 16-bit MZ executable. The Ghidra
  MZ loader placed the image at base `0x1000:0000`; the resulting address
  conversion (`Ghidra address = 0x10000 + image offset`) is documented in
  [../research/binary-map.md](../research/binary-map.md).
- We also used Ghidra's headless mode and small Java scripts to export
  functions and apply names. Ghidra is not required to run the port.

### DOSBox and DOSBox-X

- DOSBox: <https://www.dosbox.com/>
- DOSBox-X: <https://dosbox-x.com/>
- Used to run the original game, observe startup and gameplay, automate input,
  take screenshots, inspect memory and compare frames. The port aims to
  reproduce the behaviour observed under DOS, not the emulator itself.

### JWasm and the byte-exact toolchain

- JWasm: <https://github.com/Baron-von-Riedesel/JWasm>
- Used in the private stage-1 pipeline to assemble 16-bit MASM-syntax sources.
  A custom MZ writer/relocation linker (`link16.py` in the private tree) was
  used to reproduce the original MZ header and relocation table. These tools are
  not part of the public runtime snapshot.
- Microsoft C 6.0 runtime (from a legally obtained copy) was used only as a
  local oracle for the C layer. It is not redistributed.
- Capstone (disassembly library) and Python scripts were used for the analysis
  pipeline. The tools are credited in [../CREDITS.md](../CREDITS.md).

### SDL3

- Project: <https://github.com/libsdl-org/SDL>
- Documentation: <https://wiki.libsdl.org/SDL3/>
- Used for the native platform layer: window creation, input events, software
  display of the indexed frame and timing. SDL3 is an external dependency and
  is not bundled in this repository.

### Nuked-OPL3 (planned audio)

- Project: <https://github.com/nukeykt/Nuked-OPL3>
- License: LGPL-2.1.
- Chosen for the future OPL2/OPL3 synthesis backend. It is **not integrated in
  this snapshot**, and no audio code from it is present here.

## General technical references

Where the documentation above did not cover a DOS or VGA detail, the team used
the original binary and reproducible experiments, plus standard platform
references (MZ executable format, DOS interrupt conventions and VGA register
behaviour). General references were consulted as background; the project's
claims are tied to commands or file evidence in the research notes rather than
to a general reference alone.

## How the sources were used

1. **Container formats** were implemented from two independent public
   descriptions and validated against our own files.
2. **File offsets** from public research were checked against the same
   `MAIN.EXE` (matching SHA-256) before being adopted.
3. **Behaviour** was implemented from the behavioural game-detail documents and
   then checked with the original game where possible. Where differences were
   found, the original won.
4. **No third-party code** was copied into the public runtime snapshot. If that
   changes, the copied parts will carry their original license and attribution.

## External source checksums

The SHA-256 values of the three reference files that tied the public research
to our working copy were:

```
575afe977111c10f66d444219d2e032a8b1e009c445f013b44d70c90570df28b  SNR1.DAT
0ad7f6ed42c9e22956d4b3973aacceffacb58e42880788019b7e74930d5562b1  SNR1.MES
6a02745af59b9a95918b42c2e5f8fe249a05f2d48bb33a6d54599536cb1a3eeb  MAIN.EXE
```

Only the hashes are published here; the files are not. See
[../research/target-release.md](../research/target-release.md).

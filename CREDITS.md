# Credits and prior work

## The game

**Uncharted Waters: New Horizons** / **大航海時代II** / **Daikoukai Jidai II**
(MS-DOS, 1994) was developed and published by **KOEI** (now **Koei Tecmo Games
Co., Ltd.**). All rights in the game and its content belong to Koei Tecmo Games
and its affiliates. The game is credited here as the subject of preservation and
interoperability research; this project is not affiliated with or endorsed by
the rights holders.

## Public research used by this project

The following public projects were important sources of documentation and
cross-checks during the reverse-engineering and porting work. They are not
bundled with this repository, and their licenses remain their own.

- **JohanLi — Uncharted Waters: New Horizons Research**
  <https://github.com/JohanLi/uncharted-waters-2-research>
  (MIT). Data formats, the story-script VM, the dialog system, save-editor
  format and a large set of behavioural game-detail documents. This was the
  main external reference for the script VM and dialogue/building logic.
  The related site/remake work at <https://github.com/JohanLi/uncharted-waters-2>
  was also consulted for data-model structure, but its data was treated as
  hypothesis, not as ground truth.

- **ASKA C. — daikoukai2-resource-tools and daikoukai2-starter**
  <https://github.com/askac/daikoukai2-resource-tools>,
  <https://github.com/askac/daikoukai2-starter>
  (MIT). The resource tools provided independent implementations of the
  LS10/LS11/LW11 archive, image and text formats, used to cross-check our
  decoders and to document format limitations. The Godot-based starter project
  served as a secondary behavioural reference for the duel, tavern-gambling,
  sea and naval-battle rules; its rules were treated as hypotheses and no code
  was copied into this port.

- **KaronLabs — Uncharted Waters 2**
  <https://github.com/KaronLabs/Uncharted-Waters-2>
  (remake code under MIT; game data is not redistributable). Information about
  the Korean release, the `KOUKAI2.DAT` save layout, and the historical save
  editor sources (`HORIEDIT.C/H`) helped confirm save structures and offsets.
  No Korean game data from that project is included here.

- **UWNHTools / `ru.old_games.uwnh`** (Java format toolkit). Used locally for
  early cross-checks of image and archive formats; not redistributed.

- **JohanLi's DOS save editor, `main-exe.ts`, `REVERSE_ENGINEERING.md` and
  `game-details/*`** were consulted for file offsets and behavioural
  specifications. See [docs/sources.md](docs/sources.md) for the details.

## Tools that made the work possible

- **SDL3** — window, input and display layer (zlib license).
- **DOSBox / DOSBox-X** — running and observing the original DOS game.
- **Ghidra** — disassembly and decompilation of the 16-bit `MAIN.EXE`.
- **JWasm** — MASM-compatible assembler used in the byte-exact reconstruction
  stage (Sybase Open Watcom Public License).
- **Microsoft C 6.0 runtime** — used only as a legally obtained local oracle for
  the byte-exact stage; it is not distributed with this project.
- **Nuked-OPL3** (LGPL-2.1) — planned OPL2/OPL3 synthesis backend for the audio
  phase; not yet integrated into the code in this snapshot.
- **Python**, **CMake**, **MinGW-w64/GCC**, **Ghidra**, **Capstone** and other
  standard development tools used for analysis and builds.

## AI assistance

Parts of the analysis, code, documentation and translations were prepared with
the help of AI coding agents. All AI-assisted changes are expected to be
reviewed and validated by humans against the original data and the evidence
markers described in [docs/research-methodology.md](docs/research-methodology.md).
See [docs/ai-collaboration.md](docs/ai-collaboration.md) if you want to help with
frontier AI models or agents.

## Contributors

The project is maintained by its contributors. Add yourself to a pull request
or release notes when you make a substantial contribution. Individual authors
of third-party material retain their own copyright and license notices.

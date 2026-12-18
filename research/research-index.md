# Index of research topics

The private development tree kept a working notebook under `notes/findings/`.
Some source comments still cite those notes (for example
`notes/findings/port-screen.md §42`). Those files are **not** part of this
repository. This index explains what each referenced topic covers and where its
public counterpart is, so that a reader can follow the trail.

Keys:

- **Published** — a public document exists in this repository.
- **Summarised** — the topic is covered in a public document, but not at the
  depth of the private note.
- **Not yet published** — the private note is not public; some knowledge may be
  reflected in the source comments or public summaries, but the detailed
  evidence is not available here yet.

| Private note (historical citation) | Topic | Public status |
|---|---|---|
| `asm-encoding-notes.md` | MASM/JWasm encoding details for the byte-exact stage | Summarised in [../docs/research-methodology.md](../docs/research-methodology.md) |
| `char-sprites.md` | Character sprite records, plane order, masks | Summarised in [data-formats.md](data-formats.md) |
| `citizens.md` | Townspeople data, spawning, walking, frames and replies | Summarised in [../docs/status.md](../docs/status.md) |
| `c-layer-oracle.md` | Using the Microsoft C layer as a byte-exact oracle | Summarised in [../docs/research-methodology.md](../docs/research-methodology.md) |
| `dialog-layer.md` | Dialog panels, pages, tiles, font and input | Summarised in [../docs/architecture.md](../docs/architecture.md) and [vm.md](vm.md) |
| `difftest-stand.md` | DOSBox differential test stand | Not yet published; described at a high level in [../docs/research-methodology.md](../docs/research-methodology.md) |
| `doc-first.md` | Doc-first strategy, evidence markers and registry | Published in [../docs/research-methodology.md](../docs/research-methodology.md) |
| `grp480c-driver.md` | Original graphics-driver contract and VGA behaviour | Summarised in [../docs/architecture.md](../docs/architecture.md) and [../docs/sources.md](../docs/sources.md) |
| `harbor.md` | Harbour supply/moor functions | Summarised in [../docs/status.md](../docs/status.md) |
| `johanli-crosscheck.md` | Differences found against public research | Summarised in [../docs/sources.md](../docs/sources.md) |
| `kao-format.md` | Portrait archive and rendering | Summarised in [data-formats.md](data-formats.md) |
| `load-save.md` | Save-slot screen, slot format, writeback | Published in [save-format.md](save-format.md) |
| `market.md` | Market buy/sell/rate pricing and UI | Summarised in [../docs/status.md](../docs/status.md) |
| `memory-model.md` | Instruction census, segment model, data model | Summarised in [binary-map.md](binary-map.md) |
| `msc-runtime.md` | Microsoft C runtime reconstruction notes | Not yet published |
| `new-game.md` | New-game flow, party initialisation, slot creation | Summarised in [../docs/status.md](../docs/status.md) |
| `open-intro.md` | `OPEN.EXE` opening sequence and title | Summarised in [../docs/status.md](../docs/status.md) |
| `palette-fade.md` | Palette tables, fades and transition timing | Summarised in [../docs/status.md](../docs/status.md) |
| `platform-layer.md` | Platform layer requirements and DOS replacement map | Summarised in [../docs/architecture.md](../docs/architecture.md) |
| `port-screen.md` | Large running log of town/port screen porting | Summarised in [../docs/status.md](../docs/status.md) and [../docs/architecture.md](../docs/architecture.md); not fully published |
| `port-toolchain.md` | Build and verification toolchain for the port | Summarised in [../docs/building.md](../docs/building.md) |
| `pub.md` | Pub services and hiring | Summarised in [../docs/status.md](../docs/status.md) |
| `resource-formats.md` | Archive, text and image format findings | Published in [data-formats.md](data-formats.md) |
| `shipyard.md` | Shipyard services | Summarised in [../docs/status.md](../docs/status.md) |
| `splash-intro.md` | Opening sequence scenes, palettes, timing | Summarised in [../docs/status.md](../docs/status.md) |
| `splash-sprites.md` | Opening sprite formats and trajectories | Summarised in [data-formats.md](data-formats.md) |
| `start-menu.md` | Start menu layout and logic | Summarised in [../docs/status.md](../docs/status.md) |
| `tables.md` | Data tables and their typing | Not yet published; see [open-questions.md](open-questions.md) |
| `time.md` | Calendar, daily/monthly economy, payroll | Summarised in [../docs/status.md](../docs/status.md) |
| `vm-actions.md` | Action handlers and their mapping to public research | Published in [vm.md](vm.md) |
| `vm-interpreter.md` | VM structure, opcodes, route matching, validation | Published in [vm.md](vm.md) |

The public research pack will grow as notes are cleaned up and translated. If
you need a specific topic that is not yet public, open an issue describing what
you want to verify; that is a good way to help prioritise publication.

## Other private material not published here

- Reconstructed assembly and byte-exact build artifacts.
- The original and reconstructed executables.
- Data-driven test executables and Python gates.
- The complete instruction/function/name CSVs.
- Original game files, extracted assets, save files and reference frames.
- The DOSBox autotest rig and its captures.

Some of this material cannot be published for copyright reasons; some is simply
not cleaned up yet. See [../LEGAL.md](../LEGAL.md) and
[../docs/roadmap.md](../docs/roadmap.md).

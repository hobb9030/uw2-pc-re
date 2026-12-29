# Documentation index

All documentation in this repository is written in English. The runtime source
comments, debug output and the port's own UI strings are English as well. The
original game's text is not stored in this repository; it is read from your
legally obtained data files at runtime.

Start with the project [README](../README.md) and [LEGAL.md](../LEGAL.md).

## Core documents

| Document | What it answers |
|---|---|
| [project-overview.md](project-overview.md) | What the project is and is not, scope, targets and principles. |
| [status.md](status.md) | What works today, what is missing, and known limitations. |
| [architecture.md](architecture.md) | How the port is structured and what each source module does. |
| [building.md](building.md) | How to build, where to put the original files, how to run. |
| [sources.md](sources.md) | Which external documentation and prior research we relied on. |
| [research-methodology.md](research-methodology.md) | The byte-exact stage, the doc-first porting strategy and evidence markers. |
| [roadmap.md](roadmap.md) | Milestones and the next high-value tasks. |
| [collaboration.md](collaboration.md) | How to contribute, what skills are useful, what data is needed. |
| [ai-collaboration.md](ai-collaboration.md) | Guidance for contributors with frontier AI models or agent tooling. |
| [glossary.md](glossary.md) | Terms used in the source, research notes and issues. |
| [../src_dos/README.md](../src_dos/README.md) | C-source recovery workspace: recovered C, reconstructed assembly, recovery tools and setup. |

## Research notes

The public research pack lives in [../research/](../research). It covers the
target release, binary layout, data formats, the script VM and save files.
Historical working notes from the private development tree are not all
published yet; [../research/research-index.md](../research/research-index.md)
maps the topics and explains the status.

## Documentation conventions

- `[F]` — verified against the original files or a reproducible observation
  ("fact").
- `[D]` — implemented from documentation or a behavioural oracle, but not yet
  verified byte-for-byte against the original ("doc-first").
- `[G]` — a guess or approximation; revisit it later ("guess").
- Addresses are normally **image offsets** (file offset minus `0x5600` for
  `MAIN.EXE`) unless a document explicitly says "file offset" or "Ghidra
  address". See [../research/binary-map.md](../research/binary-map.md).

# Research pack

This directory holds selected technical notes from the reverse-engineering
work behind the port. They are written in English and contain no game files.
They are intended to let a new contributor understand the original binary, the
data formats and the open questions without access to the private working
tree.

## Important limits

- The original game files are not included. You need a legally obtained copy
  of the target English MS-DOS release to reproduce observations.
- This is a **selected** public pack, not the complete private research
  notebook. Code comments sometimes cite private notes such as
  `notes/findings/port-screen.md`. Those citations are historical references;
  see [research-index.md](research-index.md) for what has been published so
  far and what the referenced topics cover.
- Addresses in this repository are **image offsets** unless stated otherwise.
  See [binary-map.md](binary-map.md) for the conversion rules.
- Unverified statements are marked `[D]` or `[G]`; verified ones are `[F]`.
  Read [../docs/research-methodology.md](../docs/research-methodology.md) for the
  marker meanings.
- The research is for interoperability and preservation. Do not use it to
  redistribute the game. See [../LEGAL.md](../LEGAL.md).

## Documents

| Document | Contents |
|---|---|
| [target-release.md](target-release.md) | Identification of the target release, reference hashes and the original executables' roles. |
| [binary-map.md](binary-map.md) | MZ layout, compiler/memory model, segment map and address conversions. |
| [data-formats.md](data-formats.md) | Archives, text banks, images, portraits, sprites and related formats. |
| [vm.md](vm.md) | The story-script VM: state, container format, opcode families, route matching and action hooks. |
| [save-format.md](save-format.md) | `KOUKAI2.DAT`: container, header, slots and byte-preserving writeback. |
| [research-index.md](research-index.md) | Map of private research topics to public documents and their status. |
| [open-questions.md](open-questions.md) | Open technical questions and useful research directions. |

## Reusing this material

You may cite and reuse the text under the project's MIT license, provided the
project is attributed. Third-party facts retain their original attribution;
see [../docs/sources.md](../docs/sources.md) and [../CREDITS.md](../CREDITS.md).
Game content is not covered by the license.

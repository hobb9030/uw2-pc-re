# Save container (`KOUKAI2.DAT`)

`KOUKAI2.DAT` is the game's save container. The port reads it and writes
selected state fields into a **copy**; the original file is not modified by the
current demonstration/test paths.

## Container layout

- File size: **319,591 bytes** (`0x4E067`).
- Header area: `0x97` bytes.
- 10 slots, `0x7CC8` bytes each: `0x97 + 10 × 0x7CC8 = 319,591`.

The slot-selection screen reads a 150-byte preview area (`10 × 15` bytes), where
each 15-byte record contains:

- bytes `0..11`: a 12-byte date label, e.g. `May/17/1522\0`;
- byte `12`: the slot's town/port index;
- byte `13`: the protagonist/hero index.

The 15-byte preview records and the slot images are not separate files; they
are read from the same container. The slot's panel/date/time values are also
present inside the slot image.

The number `0x7CC8` and the total file size were confirmed against the original
file and against the independent save-editor research. (Some historical notes
quote a different slot size; `0x7CC8` is the value that matches the reference
file.)

## Fields identified in the slot image

The port writes and reads a subset of fields. Slot-relative offsets identified
in the research include:

| Field | Slot offset | Notes |
|---|---|---|
| Date and time bytes | `+0x06`…`+0x09` | Day/month/year and time-of-day are stored in compact fields; edits also update the preview label. |
| Town screen frame | `+0x10`…`+0x17` | The screen frame/state shown when the save was made. |
| Townsperson slots | `+0x18 + 3·i` | Records for the town's people; only some are active. |
| Gold | `+0x060A` (u32) | A 32-bit value. |
| Hero records | `+0x05B6 + 14·hero` | Fame and related per-hero bytes; six heroes in the original. |
| Port metadata | `+0x5968 + 0x25·port` | 37-byte per-port metadata records. |
| Protagonist reference | `+0x0612 + 0x2A·hero` | Includes the fleet id used by the hero. |
| Fleet records | `+0x1DE0 + 0x85·fleet` | Fleet data; partly understood. |

The offsets above are useful starting points, not a complete schema. The port's
`uw2_savegame.c` contains the verified subset, and the private research notes
describe the field-by-field evidence. Large parts of the original state
(crew, items, unexplored bytes) are not yet typed.

## Save writeback semantics

The important property of the port's writer is **preservation**:

1. The source container is opened read-only.
2. A copy is made.
3. Only the fields the port understands are modified.
4. The rest of the slot and all other slots are preserved byte for byte.
5. Reading a slot and writing it back without changes reproduces the same
   slot bytes.

This was verified for the implemented fields. The screen for selecting a save
slot in write mode, plus some scrollbar/window behaviour, is still incomplete
in the public snapshot.

## Header and preview details

- The preview table covers 10 slots. The date label is ASCII
  `Mon/DD/YYYY`-style text using month names from the executable's data.
- Empty slots are detected from zero fields in the preview record.
- Load/Save confirmation messages are stored in `MESSAGE.DAT`; the port reads
  them from the user's copy.

## Important caveats

- These layouts apply to the reference English DOS release. Other regional
  releases may use different sizes or layouts.
- Do not treat every byte of the slot image as understood. The byte-preserving
  writer exists specifically to avoid corrupting unknown data.
- Never attach a real `KOUKAI2.DAT` to a public issue or pull request: it can
  contain a player's saved progress and is derived from game data. Describe the
  layout or use synthetic bytes in tests.

## Related documents and code

- [../docs/status.md](../docs/status.md) — current save/load state.
- `src/uw2_save.c` — container and slot reading.
- `src/uw2_savegame.c` — state model and byte-preserving slot writes.
- `src/uw2_loadsave.c` — slot selection and confirmation UI.

# The story-script VM

The game's story, dialogue and event logic are driven by a custom virtual
machine. Understanding it was one of the central research tasks, and it is
implemented in `src/uw2_vm.c` with action hooks supplied by the application and
the building modules.

## Where the VM lives

In `MAIN.EXE`, the VM and its handlers are in code segment 3 (image offsets
`0x2DFF`–`0x3BB6F`; file `0x335F0`–`0x3BB6F`). The dispatcher and four handler
families are at image offsets around `0x3308B`–`0x3394F`. These addresses are
image offsets; see [binary-map.md](binary-map.md) for conversions. The handler
table has 64 words and matched the opcode map in a separate disassembly check.

## Script container (`SNR*.DAT`)

Summary of the format confirmed in the research:

```
0x00  "SNDT" magic
0x04  header bytes (several words; meanings not all established)
0x10  array of big-endian u32 absolute section offsets, terminated by 0xFFFFFFFF

At section offset V:
  V+0      big-endian u16: length of table 1 in bytes (including itself)
  V+2      big-endian u16: offsets of route sub-tables (relative to V), ...
  V+len    table 2: route entries (key, destination), both big-endian u16
  B1+dest  script code for the route
```

A route key has two bytes: a selector and a qualifier. Route matching uses:

- selector `0xFF` terminates the table;
- selector `0xA3` is a wildcard for "any ordinary port";
- qualifier `0xFF` is a wildcard for any context;
- selectors at or above `0x82` are compared differently from ordinary ones.

Story files are `SNR0.DAT`…`SNR6.DAT`; the text for messages comes from the
matching `SNR*.MES` bank. The port's parser decodes all 745 routes of all
`SNR*.DAT` files without invalid opcodes (verified in the private tree).

## Two contexts

The VM has two independent contexts:

- the **hero context** (per-protagonist script variables and flags);
- the **common context** (general story/guild/port logic, `SNR0`).

Each context has 64 variables and 64 flag bits plus a small section/subsection
position state. The port stores a 64 KB near-data image so that operations that
compute data offsets and indirect references behave like the original.

## Opcode families

The top two bits of an opcode choose a family:

| Opcode range | Family | Examples of operations |
|---|---|---|
| `0x00`–`0x3F` | Assignment | word/byte/system values, variable/indirect/flag/immediate operands |
| `0x40`–`0x7F` | Arithmetic and bit operations | add, subtract, multiply, divide, bitwise and shifts |
| `0x80`–`0xBF` | Comparison and branch | equality, inequality, less/equal, greater/equal with a jump target |
| `0xC0`–`0xFF` | Actions | call into the game through a 64-entry action table |

Important encoding rules established by the research:

- multi-byte values in the script stream are **big-endian**;
- an immediate 16-bit value is stored high byte first;
- the assignment family encodes operand forms in bits 2–5 (variable, indirect,
  flag, immediate);
- division by zero produces `0xFFFF` and raises VM error `0x170`;
- shifts use the low three bits of the shift count;
- the code stream's instruction pointer is relative to a loaded section buffer
  (not a CPU address).

The port interpreter should keep these edge cases. RNG-dependent script
actions are especially sensitive to the order of calls.

## Actions and the game boundary

Opcodes `0xC0`–`0xFF` dispatch through a table of 64 handlers. Some are
implemented entirely inside the VM; others call back into game logic:

- display a panel (text window) from game data;
- print game text in the game font;
- wait for a key;
- modify state used by buildings, time, ports, events, etc.

The port models these as hooks so that the VM can be tested without a window
and so that game services can be implemented incrementally. The dialog and
panel modules render the hooks used by the current snapshot.

## Verification status

- The opcode map matched 64 of 64 entries against the original dispatch table.
- All routes in all `SNR*.DAT` files parsed with valid opcodes.
- Structure and offsets were cross-checked against public research.
- Some action semantics are still implemented from documentation or behaviour
  (`[D]`) and a few details, including how the final destination addition is
  applied during route matching, remain marked as open questions (`[G]`).

The VM is functional enough to drive the port's dialog and building flows, but
it is not yet the complete story engine of a finished game. See
[open-questions.md](open-questions.md) and [../docs/roadmap.md](../docs/roadmap.md).

## Related source modules

- `uw2_vm.c` / `uw2_vm.h` — interpreter and hooks.
- `uw2_dialog.c`, `uw2_panel.c`, `uw2_text.c` — presentation of VM output.
- `uw2_bldact.c`, `uw2_market.c`, `uw2_pub.c`, `uw2_shipyard.c`,
  `uw2_harbor.c`, `uw2_time.c` — game services called by actions.

The game's story text and scripts remain the property of the rights holders and
are not included in this repository.

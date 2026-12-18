# Binary map of `MAIN.EXE`

This note summarises the layout derived from the MZ header, the relocation
table and startup code. The private stage-1 work verified this map and used it
to reconstruct a byte-identical executable. The public port uses it as a guide
to function boundaries and data layouts.

## Header facts

| Property | Value |
|---|---|
| File size | 293,537 bytes (`0x47AA1`) |
| MZ image start | file offset `0x5600` (1,376-paragraph header) |
| Relocations | 5,422 entries |
| Entry point | `CS:IP = 0000:3344` (file `0x8944`) |
| Stack | `SS:SP = 42D0:3800` (outside the image, in the extra allocation area) |
| Compiler | Microsoft C 6.0 |
| Code model | huge code, near data (one DGROUP) |
| Video mode | VGA `0x12` (640x480x16), 400 rows used |

The MZ header contains no overlay information. The relocation table starts at
file offset `0x001E` and has the usual `(offset, segment)` entries.

## Seven image objects

Using relocation segments as object boundaries and the data-segment base
resolution described below, the image is covered without gaps by seven objects:

| # | Base paragraph | File offsets | Size | Role |
|---:|---|---|---:|---|
| 0 | `0x0000` | `0x005600–0x01523F` | 64,576 | Code: entry point, MS C startup/runtime, game code. |
| 1 | `0x0FC4` | `0x015240–0x023BEF` | 59,824 | Code. |
| 2 | `0x1E5F` | `0x023BF0–0x0335EF` | 64,000 | Code. |
| 3 | `0x2DFF` | `0x0335F0–0x03BB6F` | 34,176 | Code and data: story-script VM, runtime, strings. |
| 4 | `0x3657` | `0x03BB70–0x03BBAF` | 64 | DGROUP prefix and the Microsoft runtime copyright lines. |
| 5 | `0x365B` | `0x03BBB0–0x04799F` | 48,624 | Near data: tables, strings and format strings. |
| 6 | `0x423A` | `0x0479A0–0x047AA0` | 257 | Microsoft C runtime error messages (`R6000`…). |

The sum of the sizes equals the image size. The relocation table was also used
to verify object boundaries and pointer semantics.

## Data segment base (`DS`/`SS`)

The data segment base is paragraph `0x3657` from the image start, i.e. file
offset `0x3BB70`. The near data starts at `0x365B`, 64 bytes later. The mismatch
between the relocation table's base and the actual `DS` base is explained by a
64-byte prefix object: the relocation table numbers data pointers from the
`_DATA` base (`0x365B`), while `DS` points at the preceding 64-byte object.

Useful rules:

- `DS:NNNN` → file offset `0x3BB70 + NNNN`;
- near data from the `DS` base is initialised up to `DS:0xBE30`;
- the BSS ranges up to `DS:0xC790` and is zeroed by startup code.

## Address conversions

For `MAIN.EXE`:

```
image_start     = 0x5600
image_offset    = file_offset - 0x5600
file_offset     = 0x5600 + image_offset

Ghidra_address  = 0x10000 + image_offset     (base 1000:0000 in the Ghidra project)
image_offset    = Ghidra_address - 0x10000
file_offset     = 0x5600 + (Ghidra_address - 0x10000)
```

The private research notes use **image offsets** in most places. When a note
quotes a "Ghidra address" it is converted as above. Public source comments
should be read as image offsets unless they explicitly say otherwise.

For story-VM runtime offsets in segment 3, JohanLi's research uses a constant
delta that matches our map:

```
file_offset = runtime_offset + 0x335F0    (segment-3 code, verified [F])
```

Do not apply that delta to other segments.

## Notes on the memory model

- The 222,576 bytes of code are split across four physical segments (the
  logical modules were packed by the linker). This is why the code uses many
  far calls (about 64% of direct calls in the instruction census).
- Data is mostly near (one DGROUP); far data is limited to a few uses.
- Code that dereferences A000h/VGA, INT 10h, INT 16h, INT 33h, EMS (`INT 67h`)
  and external drivers is the part that has to be replaced by the port's
  platform layer.
- The VM uses a near 64 KB state block in the port to preserve indirect
  addressing semantics. See [vm.md](vm.md).

## Verification status

The map, entry point, data base, relocation count, image size and reference
SHA-256 were verified against the original files in the private research. The
object table is also documented in public prior research in different address
coordinates; the facts here are our own verified version.

The original binary is not included. See [target-release.md](target-release.md)
for the reference hashes and [../LEGAL.md](../LEGAL.md) for the asset policy.

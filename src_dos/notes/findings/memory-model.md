# Memory model and instruction census (Q1)

Tool: `tools/icensus.py` (capstone, 16-bit, with `skipdata`), data — `work/icensus.json`.
Date: 2026-12-09; census corrected 2026-12-10 (see the inset below the table);
**memory model corrected to medium `/AM` on 2026-12-28** (see §2).

## 1. Census by code segments [F]

| Indicator | SEG0 | SEG1 | SEG2 | SEG3 | Total |
|---|---:|---:|---:|---:|---:|
| code bytes | 64 576 | 59 824 | 64 000 | 34 176 | 222 576 |
| instructions | 29 339 | 23 026 | 24 023 | 13 402 | **89 790** |
| `ret far` | 549 | 360 | 348 | 244 | **1 501** |
| `ret near` | 21 | 0 | 0 | 0 | **21** |
| `call near` (`E8`) | 1 403 | 615 | 410 | 466 | 2 894 |
| **`call far` (`9A`)** | 284 | 1 850 | 2 241 | 827 | **5 202** |
| `call far` indirect (`FF /3`) | 26 | 8 | 25 | 6 | 65 |
| `jmp near` (`E9`/`EB`) | 740 | 742 | 981 | 540 | 3 003 |
| `jmp far` (`EA`) | 0 | 0 | 1 | 1 | **2** |
| `jmp far` indirect (`FF /5`) | 14 | 6 | 11 | 7 | 38 |
| `jcc` | 1 711 | 1 636 | 1 751 | 1 037 | 6 135 |
| `les` / `lds` (far pointers) | 45 / 7 | 23 / 0 | 81 / 0 | 12 / 0 | 168 |
| `push seg` / `pop seg` | 1 482 / 133 | 618 / 7 | 410 / 0 | 478 / 9 | 3 137 |
| `mov seg` | 162 | 7 | 30 | 3 | 202 |
| `imul` / `mul` | 135 / 95 | 182 / 56 | 123 / 71 | 53 / 57 | 772 |
| `int 21h` | 44 | 0 | 0 | 1 | 45 |
| `int 10h` / `int 16h` / `int 33h` | 3 / 3 / 3 | 0 | 0 | 0 | 9 |
| **`int 67h` (EMS)** | 0 | 0 | 0 | **9** | 9 |

> **Correction (session 2).** The first edition of this table had `call far (9A) = 1` and
> `jmp far = 34`. This was an error in `tools/icensus.py`: capstone in 16-bit mode calls a
> direct far call (`9A`) **`lcall`** (and a direct far jump — `ljmp`), so the condition
> "`call` with `:` in the operands" never triggered. The real numbers are **5 202** direct
> far calls, 65 indirect, 2 direct far jumps, 38 indirect. Check: `& $PY tools/icensus.py`.
> The conclusion about the memory model did not change from this, but the reasoning became more precise (see §2, item 2).

Code density: 222 576 bytes / 89 790 instructions ≈ **2.48 bytes per instruction** — typical for 8086.
Relocations inside the code segments — **5 224 of 5 422** (96 %): the code is saturated with segment
values (far pointers, `mov ax,seg`), which is expected for the far model. **5 307 far
transfers (5 202 + 65 + 2 + 38) versus 5 224 relocations** — it adds up: every far transfer in the code
corresponds to a fixup of the segment word.

A caveat on the method: this is a linear pass over the **whole** segment, including areas outside
Ghidra functions (tables, strings, alignments — 31 901 B), so the counters are inflated. The second slice —
only Ghidra-covered code (`tools/mkmonolith.py`, 76 777 instructions): `lcall` 4 296,
`call near` 2 486, `retf` 1 107, `ret near` 16, `mov` 24 973, `push` 9 721.

## 2. What follows from this

1. **The code is "far"**: `ret far` 1 501 versus `ret near` 21, that is, functions are called
   as far and return via `retf`. So the model is not small/compact.
2. **Calls are mostly far**: direct `call far` (`9A` with a segment word) **5 202** versus
   `call near` 2 894, that is, ≈ 64 % of calls are intersegment. This is what a **far-code model**
   gives after `/PACKCODE`: modules are packed into four physical segments; calls to another
   physical segment stay `9A` (the segment word is a relocation, 5 224 relocations in code
   segments ≈ 5 307 far transfers), and `/FARCALLTRANSLATION` turns same-segment far calls into
   the idiom `push cs` + `call near` (`0E E8`, no `9A`; the pushed CS provides the `retf` return
   address). This is not evidence for the huge model specifically: medium, large and huge all
   have far code.
3. **But there are only 4 segments, not "one per module"**: 222 576 B of code does not fit into 64 KB,
   so the linker packed modules into 4 segments pressed against 64 KB (64 576 / 59 824 / 64 000 /
   34 176). This is `/PACKCODE`: there are many logical segments, four physical ones.
4. **Data is near**: one DGROUP of 48 624 bytes + a 64-byte prefix; far data loads
   (`les`/`lds`) are only 168 out of 89 790 instructions. The only separate far segment is `SEG6`
   (runtime messages). Default C data pointers are 2 bytes:
   `f_0B12A` builds menu strings in near data and reads the pointer at `DS:0x0A03C` as a word,
   and the printf-like formatter `f_04977` consumes `%s` arguments as near pointers.

### Q1 conclusion (corrected 2026-12-28)

**The game was compiled in the medium model (`/AM`): code is far, data is near; the four
physical code segments come from `/PACKCODE` + `/FARCALLTRANSLATION`, as before.**

The previous huge-model hypothesis reasoned only from call/return shapes and was wrong about
medium model: in MSC 6.0 medium model **code is far** (function calls are far too), while
**data pointers are near** (2 bytes); large/huge make data pointers far by default. The decisive
test was a C function with string literals and a data pointer (`f_0B12A`, recovered as
`menu_print` in `src/main/c/menu.c`):

```
cl /c /AM /Ox /Os   -> 81 B, byte-identical to MAIN.EXE (near data pointers, DS offsets)
cl /c /AH /Ox /Os   -> 120 B (far pointers: push ds + push ax, 4-byte cleanup)
cl /c /AL /Ox /Os   -> 120 B (same far-pointer shape)
```

Therefore the per-file compiler flags are `/AM /Ox /Os` (`/Gs` is implied by `/Ox`). The far
calls in the image are the expected result of medium model + packing, and the near pointers in
the data references confirm the medium data model.

### Remaining verification

The pointer-width test closes Q1. A separate link test with the same `LINK.EXE 5.10` from the
kit (see `msc-runtime.md`) in DOSBox-X, once without `/PACKCODE`, once with it, can still verify
our rule for the segment structure and MZ header:
`e_cparhdr·16 = round_up(0x1E + 4·e_crlc, 512)`.

## 3. Side findings important for the port

- **EMS (`int 67h`) entirely in `SEG3`** (9 calls), that is, the expanded-memory manager —
  game code, not MSC runtime. For stage 2 this is a separate module `game/ems`.
- Video (`int 10h`), keyboard (`int 16h`), mouse (`int 33h`) in `MAIN.EXE` itself occur
  3 times each — the main work goes through `GRPDRV.EXE` drivers / the interrupts they set up. This confirms:
  the driver contract is key to the port (see `docs/05`).
- File input-output — `int 21h` 45 times, of which 44 in `SEG0` (MSC runtime: `_open/_read/_write`)
  and 1 in `SEG3`. So the game uses standard `fopen/fread` wrappers, not its own DOS layer.

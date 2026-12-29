# Microsoft C 6.00A: kit, unpacking, libraries

Date: 2026-12-09. Everything below was verified in this working folder; scripts — `tools/floppy.py`,
`tools/expand.py`, `tools/omf.py`.

## 1. What the kit is

| Source | Contents |
|---|---|
| `work/toolchain/micSoftC6/C600/` | previously unpacked set: `BIN` (CL/C1/C1L/C2/C3, NMAKE, QCC, CV), `BINB` (LINK, LIB, ILINK, EXEHDR, SETUP), `LIB` (**only `SLIBC7.LIB`** — small, 8087), `INCLUDE`, `HELP` |
| `msc6/DISK1..8.IMG` | 8 images of 5.25″ 1.2 MB (volume labels `C600A`, on DISK8 — `C600AX`), files are compressed as `*.EX$`, `*.LI$` |

Tool self-identification **[F]**:

- `CL.EXE`, `C2.EXE`, `C3.EXE` — strings `C 6.00A Sep 6/7 1990`;
- `BINB/LINK.EXE` — `Microsoft (R) Segmented-Executable Linker 5.10`;
- `BINB/LIB.EXE` — `Microsoft (R) Library Manager 3.17`;
- `README.DOC` — "Release Notes … Version 6.0";
- runtime strings in the libraries and our EXEs match: `MS Run-Time Library - Copyright (c) 1990`,
  `R6000/R6003/R6009`, `<<NMSG>>`, `_C_FILE_INFO`.

Important: `DISK7.IMG` **is not readable** — the file is occupied by another process (probably mounted in DOSBox-X).
We do not need it for now: the libraries are on DISK3 (model libraries) and DISK6 (protected mode / OS/2).

## 2. File packing format on the floppies [F]

Header 12 bytes: `53 5A 20 88 F0 27 33 D1` + `u32 LE` — size of the unpacked data.
Then the stream: a flag byte, then up to 8 elements (LSB-first bits):

* bit set → literal (1 byte);
* bit clear → reference (2 bytes): `pos = ((b1 >> 4) << 8) | b0` (**absolute index** into the ring),
  `len = (b1 & 0x0F) + 3`.

Ring buffer 4096 bytes, **initialized to zeros**, the write pointer starts at `4096-18`.

Unpacker check: `C1.EX$ → C1.EXE` (148 060 B) and `LIB.EX$ → LIB.EXE` (54 736 B)
matched **byte-for-byte** the files unpacked earlier (see `tools/expand.py check`).

## 3. Libraries (unpacked to `work/toolchain/msc6-libs/`)

| File | Size | What it is |
|---|---:|---|
| `SLIBCR.LI` / `MLIBCR.LI` / `CLIBCR.LI` / `LLIBCR.LI` | 141 003 / 142 539 / 147 687 / **148 711** | runtime by memory model (small/medium/compact/large), no FP |
| `SLIBFA/FP`, `MLIBFA/FP`, `CLIBFA/FP`, `LLIBFA/FP` | ~59–75 thousand | FP support variants (A/P) |
| `EM.LI` (17 433) | | floating point emulator |
| `87.LI` (4 633) | | 8087 support |
| `LIBH.LI` (21 033) | | huge model |
| `GRAPHICS.LI`, `PGCHART.LI`, `CRTCOM.LI` | | graphics (not needed) |
| `LLIBCMT.LI`, `LLIBCDLL.LI`, `OS2.LI`, `CDLL*` (DISK6) | | protected mode / OS/2 — **not our case** |

## 4. OMF reader and first results

`tools/omf.py` parses OMF records (THEADR/COMENT/LNAMES/SEGDEF/GRPDEF/EXTDEF/PUBDEF/LEDATA/MODEND).
By `LLIBCR.LI`: **343 modules**, meaningful names (`dos\crt0.asm`, `crt0dat.asm`, `fopen.c`,
`printf.c`, `nmalloc.asm`, `wild.c`, …), segments — `_TEXT`, `_DATA`, `CONST`, `_BSS`, `MSG`,
`HDR`, `PAD`, `EPAD`, `DBDATA`, `STACK`; the modules have public symbols with names and offsets.

### Key proof that this is the same library [F]

Module `dos\crt0.asm`, segment `_TEXT` (255 bytes) aligns to **image `0x3344`**
(file `0x8944` — that very entry point) and matches everywhere except where the linker substituted
values:

```
LIB: b4 30 cd 21 3c 02 73 05 33 c0 06 50 cb bf 00 00 8b 36 02 00 2b f7 ...
EXE: b4 30 cd 21 3c 02 73 05 33 c0 06 50 cb bf 57 36 8b 36 02 00 2b f7 ...
                                                    ^^^^^^ mov di,0x3657 (0x0000 in the object)
EXE: ... 8e d7 81 c4 8e c7 ...     LIB: ... 8e d7 81 c4 00 00 ...   (add sp,0xC78E)
EXE: ... 0e e8 83 05 ...           LIB: ... 0e e8 00 00 ...         (call rel16)
```

Runs of discrepancies: `14:2, 36:2, 45:2, 52:2, 68:4, 105:2, 126:2, 132:4, 147:2, 153:10, 165:4,
174:2, 178:2` and a tail of 72 bytes. All short runs are exactly the fixup locations.

**Consequence:** naive substring search in `.LIB` is useless (a fixup every 10–20 bytes), what is needed
is a search with a fixup mask — this is the next task (`tools/rtmatch.py`, a draft exists).

Useful names already obtained for `crt0`: `__astart` (+0x0000), `__dataseg` (+0x00FD),
`__cintDIV` (+0x00CB), `__amsg_exit` (+0x00DB), `__atopsp`, `__aseghi`, `__aseglo`, `__asizds`.

## 5. What remains

1. `tools/rtmatch.py`: matching with a fixup mask (a prototype on 12-byte "voices" already
   finds `crt0` and `nmalloc.asm`, but optimization is needed: an image index by 8-byte keys and
   limiting the number of candidates).
2. Exporting names to `notes/rt-match.csv` → `tools/ghidra/MarkFunctions.java` (renaming).
3. Check which FP variant was linked (`EM` or `87`) and confirm `LIBH`/large.
4. Optionally — confirm the header rule by linking a test program in DOSBox-X
   with `LINK.EXE 5.10`.

## 6. Check with the real LINK 5.10 (2026-12-09) [F]

We set up DOS automation (`tools/dosrun.py`, DOSBox 0.74 — it is the only one of the two that
started without a window and exits by itself with `exit` in autoexec). We built a trial project with the same
MSC 6.00A kit:

```
cl /nologo /c probe.c                     -> PROBE.OBJ  379 B
link probe.obj,probe.exe,nul,c:\msc\lib\slibcr+c:\msc\lib\87;   -> PROBE.EXE  2909 B
```

Header of the resulting EXE:

```
e_cblp=349  e_cp=6  e_crlc=5  e_cparhdr=32 (0x20 = 512 B)  e_lfarlc=0x1E
end of the relocation table = 0x32 -> round_up(0x32, 512) = 512 = e_cparhdr*16   ✅
e_res[0] (0x1C) = 0x0001
e_csum = 0x8A94 (in MAIN.EXE it is 0 — the linker does not always compute the checksum)
```

Conclusions:
1. Our rule `e_cparhdr·16 = round_up(0x1E + 4·e_crlc, 512)` and the constant `e_res[0]=1`
   were confirmed **independently** by the real `LINK.EXE 5.10`.
2. `e_csum` differs between builds: in `MAIN.EXE` it is 0, in the trial one it is nonzero.
   In `tools/link16.py` we write 0 — this matches the target file.
3. The compiler and linker are functional under DOSBox, so the **C layer (solution D4) is technically
   feasible**: we can compile C hypotheses and compare bytes with `MAIN.EXE`.

Repro: `work/msc6-run/build.bat` + `python tools/dosrun.py --dir work/msc6-run --bat build.bat`.

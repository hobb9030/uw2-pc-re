# Target release and reference files

## Identification

| Property | Value |
|---|---|
| Title | **Uncharted Waters: New Horizons** (大航海時代II, *Daikoukai Jidai II*) |
| Developer / publisher | KOEI (now Koei Tecmo Games Co., Ltd.) |
| Original release | 1994, MS-DOS |
| Target edition | English-language MS-DOS release, the CD-era "New Horizons" edition |
| Target executable | `MAIN.EXE` |
| Executable size | 293,537 bytes (`0x47AA1`) |
| Container | MZ (16-bit DOS EXE, no NE/PE/LE, no overlays) |
| Compiler | Microsoft C 6.0 (1990) |

The project focuses on `MAIN.EXE`; the opening (`OPEN.EXE`), ending (`END.EXE`),
graphics driver (`GRPDRV.EXE`) and sound driver (`FMDRV.COM`) are separate
subjects and are studied as needed.

## Reference hashes

These SHA-256 values identify the exact files used to anchor the public
research. They are published so that a contributor can check that their own
legally obtained copy matches the version the offsets were derived from.

```
6a02745af59b9a95918b42c2e5f8fe249a05f2d48bb33a6d54599536cb1a3eeb  MAIN.EXE
575afe977111c10f66d444219d2e032a8b1e009c445f013b44d70c90570df28b  SNR1.DAT
0ad7f6ed42c9e22956d4b3973aacceffacb58e42880788019b7e74930d5562b1  SNR1.MES
```

The `SNR1` hashes tie the target to the public JohanLi research snapshot, which
recorded the same values. They are not game content; they are identifiers only.

If your `MAIN.EXE` has a different hash, the offsets in these notes and in the
source comments may not apply to your copy. Record the difference before using
absolute addresses. Do not upload the files to the project.

## Executables in the original release

Sizes and roles observed on the reference copy:

| File | Size | Role and selected facts |
|---|---:|---|
| `KOEI.COM` | 776 | Launcher. Refers to `FMDRV.COM`, `OPEN.EXE`, `MAIN.EXE`, `END.EXE`. |
| `OPEN.EXE` | 45,157 | Opening sequence/title. MZ, Microsoft C runtime. |
| `MAIN.EXE` | 293,537 | Main game executable. Target of the disassembly. |
| `END.EXE` | 53,081 | Ending/credits. |
| `GRPDRV.EXE` | 22,063 | KOEI graphics driver. |
| `GRP480C.EXE` | 22,063 | Same file as `GRPDRV.EXE` (identical hash); called by the installer. |
| `FMDRV.COM` | 5,055 | OPL-II sound driver version 3.11, Copyright (C) 1991 KOEI. |
| `INSTMAIN.EXE` | 113,887 | Installer; not part of normal gameplay. |

The game uses `GRPDRV.EXE` for most drawing and `FMDRV.COM` for sound. The
port replaces these interfaces with native code. The driver contracts are
therefore important research subjects, not implementation details that can be
ignored.

## Required environment of the original

The original checked for EMS (`EMMXXXX0` is present in the binary) and DOS
versions. The installer configuration mentions conventional and expanded
memory requirements. For the port these facts matter because:

- some data may live in EMS pages in the original;
- the original video mode is VGA 640x480x16 (mode `0x12`), with the game using
  the first 400 rows;
- the original video and audio are driven through separate driver files.

## Assets and legal status

All game files remain the property of the rights holders. This repository
publishes research about them, not the files themselves. See
[../LEGAL.md](../LEGAL.md).

## Related documents

- [binary-map.md](binary-map.md) — what is inside `MAIN.EXE`.
- [data-formats.md](data-formats.md) — how the data files are structured.
- [../docs/sources.md](../docs/sources.md) — public prior research that recorded
  the same reference hashes.

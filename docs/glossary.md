# Glossary

Terms are listed alphabetically. "Original" means the 1994 English MS-DOS
release of *Uncharted Waters: New Horizons* unless stated otherwise.

| Term | Meaning |
|---|---|
| **Archive / `.LZW`** | One of the game's compressed resource containers (LS10, LS11 or LW11 family). Records contain images, text banks, maps, etc. |
| **Byte-exact stage (stage 1)** | The private reconstruction that produced an executable identical to the original, including MZ header, relocations and hash. Used as a behavioural oracle. |
| **`CHAR.LZW`** | Archive containing character sprite records. |
| **Doc-first** | The porting strategy: implement from written documentation and the behavioural oracle, verify selected points against the original, and mark anything unverified. |
| **`[D]`** | Doc-first: implemented from documentation/oracle but not yet byte-verified. |
| **`[F]`** | Fact: verified against the original files or a reproducible observation. |
| **`[G]`** | Guess: an approximation or hypothesis, usually UI geometry or timing. |
| **`GRAPH.DAT` / `GRAPH2.DAT`** | Image-set files containing full-screen art, tiles, sprites and other graphics. |
| **Ghidra address** | Address used in the private Ghidra project. For `MAIN.EXE` it is normally `0x10000 + image offset`. |
| **GRPDRV** | The original KOEI graphics driver (`GRPDRV.EXE`). Its interface is being replaced by the port's renderer. |
| **Image offset** | Offset of a byte relative to the start of the loaded MZ image. For `MAIN.EXE`, image start = file offset `0x5600`. |
| **`KAO.LZW`** | Archive of portrait images. |
| **`KOUKAI2.DAT`** | Original save container: a 150-byte header followed by 10 save slots. Not distributed with the project. |
| **LS10 / LS11** | Container formats used by the game's archives. They share the literal-dictionary/LZSS design but differ in header details. |
| **LW11** | A related archive variant that can also store uncompressed records; not present in the files examined for the English DOS release. |
| **`MAIN.EXE`** | Main executable of the original DOS game; target of the disassembly and byte-exact reconstruction. |
| **`MES`** | Text-bank format indexed by message number (for example `SNR*.MES`, `MESSAGE.DAT`). |
| **MZ / MZ EXE** | The 16-bit DOS executable format (also called MS-DOS EXE). `MAIN.EXE` is a pure MZ executable. |
| **Near / far pointer** | 16-bit x86 pointer forms. The original code uses a multi-segment (`huge`) code model and near data group. |
| **OPL2 / OPL3** | Yamaha FM synthesis chips/revisions. The original uses OPL2; the port plans to use Nuked-OPL3. |
| **`SNR*.DAT` / `SNR*.MES`** | Story-script data and text banks for the six characters/general script. |
| **Tick** | Base time unit of the original, approximately 18.2 Hz. The port models it with a fixed accumulator. |
| **VM** | Here: the story-script **virtual machine** implemented in `uw2_vm.c`, plus its action hooks. Not to be confused with a generic CPU emulator. |
| **World map / `WORLDMAP.LZW`** | World map archive and its views. |
| **`ZA_DAT.DAT`** | Data file used for townspeople and related town data. |

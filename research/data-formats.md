# Data formats

This is a summary of the container and resource formats confirmed on the
reference English DOS files. Format descriptions are public research; the
files themselves are not included. The port's decoders live in `src/uw2_arch.c`,
`uw2_img.c`, `uw2_text.c`, `uw2_kao.c`, `uw2_char.c` and related modules.

## Archive files (`.LZW`)

Families observed:

- **LS10** and **LS11** are the common archive formats. They are Wyle-coded
  LZSS streams with a 256-byte literal dictionary and a directory. The directory
  stores compressed size, uncompressed size and offset for each record.
- **LW11** is a related variant that can also store uncompressed records. It is
  implemented in the format documentation but is not present in the reference
  English DOS files.

On the reference copy all of these archives decoded without modification:

| Archive | Records | Unpacked bytes (approx.) |
|---|---:|---:|
| `CHAR.LZW` | 7 | 46,080 |
| `DATA1.LZW` | 19 | 196,539 |
| `IAE1.LZW` | 35 | 112,776 |
| `IAP1`…`IAP6.LZW` | 35 each | 841,200 total |
| `KAO.LZW` | 270 | 368,448 |
| `OPGRAPH.LZW` | 16 | 525,225 |
| `PORTCHIP.LZW` | 14 | 215,068 |
| `PORTMAP.LZW` | 101 | 930,816 |
| `WORLDMAP.LZW` | 3 | 71,274 |

Total: 14 archives, 675 records, about 3.3 MB unpacked.

The format was cross-checked against two independent public implementations
(JohanLi's LS11 codec and ASKA C.'s resource tools). The PC-98 description in
the latter matched our DOS containers, but the meaning of individual records
was derived from our own executable.

## Text banks

| File | Offset table | Record layout | Records on the reference copy |
|---|---|---|---:|
| `MENU.DAT` | 2-byte big-endian entries | width/count metadata, NUL-terminated strings | 61 |
| `MESSAGE.DAT` | 2-byte big-endian entries | NUL-terminated string with zero padding | 1,000 |
| `MESSAGE2.DAT` | 2-byte big-endian entries | NUL-terminated string with zero padding | 423 |
| `SNR0.MES` | 4-byte big-endian entries | NUL-terminated string with zero padding | 272 |
| `SNR1.MES` | 4-byte big-endian entries | NUL-terminated string with zero padding | 1,189 |
| `SNR2.MES` | 4-byte big-endian entries | NUL-terminated string with zero padding | 929 |
| `SNR3.MES` | 4-byte big-endian entries | NUL-terminated string with zero padding | 551 |
| `SNR4.MES` | 4-byte big-endian entries | NUL-terminated string with zero padding | 264 |
| `SNR5.MES` | 4-byte big-endian entries | NUL-terminated string with zero padding | 344 |
| `SNR6.MES` | 4-byte big-endian entries | NUL-terminated string with zero padding | 962 |

Text is single-byte and compatible with the CP932 single-byte subset for the
English release. The game text contains control/communication markup:

- a leading `|Speaker|` block is metadata and is not displayed in the body;
- `$n` and `$s` insert the player's given name and surname;
- `$dNN` and `$rNN` reference scenario variables;
- `ESC C n` selects a palette colour, `ESC F n` selects a style (bold, shadow),
  `ESC B7` fills the background cell; other escape sequences are skipped by the
  current renderer.

The semantic behaviour of these codes is implemented in `uw2_text.c` and the
dialog/font layers; the exact text of each record remains the game's content.

## Image sets (`GRAPH*.DAT`, `GRAPH2.DAT`)

- An image set starts with a big-endian offset table of 4-byte entries. The
  first entry is the length of the table itself. `GRAPH.DAT` has 65 frames;
  `GRAPH2.DAT` has 2.
- Each frame stores dimensions, a small dictionary and row-oriented compressed
  data for four bit planes. The game uses 16-colour indexed frames up to
  640x400.
- The logical screen is 640x400, 16 colours. The original sets VGA mode `0x12`
  (640x480x16) and uses the first 400 rows.

The port decodes these sets into indexed frames and converts them to RGB for
the platform layer. The corresponding tests compare decoded bytes and rendered
frames with independently generated expectations.

## Portraits and character sprites

- `KAO.LZW` contains 270 portrait records on the reference copy. The
  hero-selection screen indexes the first six portraits; the
  dialog/greeting/card screens use portraits by index.
- `CHAR.LZW` contains character sprite records. A record can combine image and
  mask blocks; the port's renderer has to preserve plane order and
  transparency, not just copy pixels.
- The exact record indexes and frame selection rules are documented in the
  private notes and implemented in the corresponding modules. Treat any simple
  "portrait = frame N" assumption with suspicion until checked.

## Save data

`KOUKAI2.DAT` is a 10-slot save container. See [save-format.md](save-format.md).

## Files that are not fully described here

The following were not completely decoded when these notes were prepared and
remain research opportunities:

- `EVENT0`…`EVENT6.DAT` (likely event/dialogue data);
- `COLONY.DAT`, `MONSTER.DAT`, `CHIP_NO.DAT`, `ZA_DAT.DAT`, `WINDCUR.DAT`,
  `TRANSIT.DAT` (data tables);
- `HDAT.PUT`, `ENDGRP.DAT`, `END_PUT.DAT` (ending/loading graphics);
- `ITEM.MES` (item descriptions; a text bank with a different kind/width);
- `NAME.TBL`, `NAMELIST.TBL` (fixed-record name tables);
- `D2.MML` and the OPL2 driver (music).

Some of these are partly understood in the source and private notes; this list
means their public documentation is incomplete, not that the port does not use
them.

## Verification status and caveats

- The archive, text and image formats above were confirmed against the
  reference files with reproducible checks; the counts in the tables are from
  those runs.
- The initial format documentation was validated with independent decoders.
  A format description is not a specification of semantics: the same bytes can
  mean different things depending on the current screen, hero and story state.
- The target is the English DOS release. Offsets and record counts in other
  regional versions may differ.
- The source of truth for any semantic question is the original executable and
  data, not this summary.

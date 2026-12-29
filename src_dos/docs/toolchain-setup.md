# Local toolchain setup

The recovery workspace needs three things that are **not** part of the
repository:

1. the user's legally obtained `MAIN.EXE`;
2. Microsoft C 6.00A (`msc/BIN`, `msc/INCLUDE`, `msc/LIB`);
3. a DOSBox executable.

The helper `tools/setup_toolchain.py` validates these paths and writes
`work/toolchain.json`.  The other tools read that file (or environment
variables) and never require a hardcoded absolute path.

## Expected layout

The MSC kit path must contain one of these:

```text
<kit>\msc\BIN\CL.EXE
<kit>\msc\INCLUDE
<kit>\msc\LIB
```

or the `--msc` argument may point directly at `<kit>\msc`; the script then
uses its parent as the kit directory.

DOSBox may be DOSBox 0.74 (`DOSBox.exe`) or a compatible DOSBox-X executable.
The original recovery environment uses DOSBox 0.74.

The game executable must be the English MS-DOS `MAIN.EXE` with the layout
recorded in `src/segmap.json`.

## Configure

From the `src_dos` directory:

```sh
python tools/setup_toolchain.py \
  --msc "C:\path\to\msc6-run" \
  --dosbox "C:\path\to\DOSBox-0.74\DOSBox.exe" \
  --game "C:\path\to\uw2_orig\MAIN.EXE"
```

Then verify:

```sh
python tools/setup_toolchain.py --check
```

The output lists `msc_kit`, `dosbox` and `main_exe` as `OK` or `FAIL`.  Example
`work/toolchain.json`:

```json
{
  "msc_kit": "C:/path/to/msc6-run",
  "dosbox": "C:/path/to/DOSBox-0.74/DOSBox.exe",
  "main_exe": "C:/path/to/uw2_orig/MAIN.EXE"
}
```

`work/toolchain.json` is gitignored.  You may instead set:

```text
UW2_MSC_KIT
UW2_DOSBOX
UW2_MAIN_EXE
```

Environment variables take precedence over the JSON file.  If `main_exe` is
not configured, the default is `uw2_orig/MAIN.EXE` inside `src_dos`; that
directory is also gitignored, so the game can be kept there locally if you
prefer.

## Run the baseline

```sh
python tools/ccheck.py
```

Expected output:

```text
checked 292: full 292, partial 0, failed 0, regressions 0
```

The first run is slower because DOSBox compiles every C file in one batch.
The compiled sources and objects go to `work/crec/` (gitignored).

For a single function:

```sh
python tools/ccheck.py --only add_crew_member --diff
```

## How `ccheck` invokes the compiler

For each source file, `ccheck.py` writes a short DOS batch file under
`work/crec/` and runs DOSBox with:

```text
mount c <src_dos root>
mount d <msc_kit>
set include=d:\msc\include
set lib=d:\msc\lib
set path=d:\msc\bin;d:\msc\binb
cl /nologo /c /AM /Ox /Os /I... work\crec\cNNNN.c > cNNNN.log
```

The OMF object `cNNNN.obj` is then parsed by `tools/omf.py`.  `ccheck` copies
the source to a short name so the DOS command line stays within limits.

## Troubleshooting

- **"DOSBox not found"**: pass `--dosbox` to `setup_toolchain.py`, set
  `UW2_DOSBOX`, or put `DOSBox.exe` under `work/dosbox/`.
- **"incomplete MSC 6.00A kit"**: check that the path has `msc/BIN/CL.EXE`,
  `msc/INCLUDE` and `msc/LIB`; the toolchain is 16-bit and must run in DOSBox.
- **compile errors**: read the tail of the printed log or the file
  `work/crec/cNNNN.log`.  Check that the source file is valid MSC 6.00A C,
  includes the right headers where needed and does not use a modern C
  construct.
- **image not MZ / wrong layout**: verify that `MAIN.EXE` is the expected
  English DOS release.  `src/segmap.json` records the target file size and
  SHA-256 of the image.
- **wrong Python packages**: `ccheck` uses only the standard library.  Install
  `capstone` (`pip install capstone`) for `cclassify.py` and `ccheck --diff`.
- **DOSBox exits immediately**: try a different DOSBox build or check that the
  path is absolute and contains no characters the DOS batch cannot handle.

## Cleanup

`work/crec/`, `work/toolchain.json`, `uw2_orig/MAIN.EXE` and
`_dosrun.conf` are local/generated.  They are ignored by `.gitignore` and
must not be committed.

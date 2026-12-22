# Building and running

## Requirements

- CMake 3.21 or newer.
- A C11 compiler. The project is developed with MinGW-w64 GCC and should build
  with GCC, Clang or MSVC.
- SDL3 development files, version 3.2 or newer. The CMake package shipped with
  SDL3 (`SDL3Config.cmake`) is used, so a system package or the official SDL3
  development package both work.
- A legally obtained copy of the original English MS-DOS release of
  *Uncharted Waters: New Horizons*.

## Windows (MinGW-w64 or MSVC)

1. Install CMake, a compiler and SDL3.
   - MinGW-w64 from MSYS2 is a convenient option.
   - Download an official SDL3 development package, or use an SDL3 package from
     your package manager.
2. Point CMake at SDL3:
   - If SDL3 is installed as a normal CMake package, `find_package(SDL3)` may
     find it automatically.
   - Otherwise set `SDL3_DIR` to the directory that contains
     `SDL3Config.cmake`, or add an appropriate prefix to `CMAKE_PREFIX_PATH`.
3. Configure, build and run from the repository root:

```powershell
cmake -S . -B build -G "MinGW Makefiles" `
  -DSDL3_DIR="C:/path/to/SDL3/cmake" `
  -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
.\build\bin\uw2_port.exe
```

For a single-config generator such as MinGW Makefiles or Ninja, use
`-DCMAKE_BUILD_TYPE=Release` and no `--config`. For Visual Studio, use its
multi-config generator and `cmake --build build --config Release`.

The executable is written to `build/bin/`. If SDL3 is linked dynamically, make
sure the SDL3 runtime library is beside the executable or on `PATH` (or add
`-DSDL3_DIR=...` with an SDL3 build that provides a static/import library as
appropriate).

## Linux

Install a C compiler, CMake and SDL3 development files. Package names vary by
distribution; for example, install the SDL3 development package or build SDL3
from source and point CMake at the installed prefix.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/usr/local
cmake --build build --parallel
./build/bin/uw2_port
```

This snapshot has **not** been validated on Linux. The C sources and the CMake
build are portable, but the application still contains Windows-style default
paths and path handling. Until that debt is removed, the reliable way to run
the snapshot is from the repository root with an `uw2_orig/` folder. See
[../docs/status.md](status.md).

## Preparing the original game files

The repository does not contain game data. Create an `uw2_orig/` directory in
the repository root and copy a legally obtained, complete English MS-DOS
installation there. The directory should contain at least:

- `MAIN.EXE`, `OPEN.EXE`, and the other original executables/drivers;
- `DATA1.LZW`, `GRAPH.DAT`, `GRAPH2.DAT`, `KAO.LZW`, `OPGRAPH.LZW`,
  `PORTCHIP.LZW`, `WORLDMAP.LZW` and the other `*.LZW` archives;
- `MENU.DAT`, `MESSAGE.DAT`, `MESSAGE2.DAT`, `SNR*.DAT` and `SNR*.MES`;
- `KOUKAI2.DAT`, `USERNAME.DAT` and the remaining data files from the release.

Some demonstration paths need only a subset, but the safest setup is the
complete installed game directory. Do not commit `uw2_orig/`; it is ignored by
`.gitignore`. See [../LEGAL.md](../LEGAL.md) and [../research/target-release.md](../research/target-release.md).

## Running

From the repository root, with `uw2_orig/` present:

```sh
# Windows build
.\build\bin\uw2_port.exe

# Linux build
./build/bin/uw2_port
```

With no arguments the current application follows the implemented startup
path: opening scenes, title, start menu, hero selection, new-game flow and then
the town, where those pieces are connected. Many actions inside the game are
still incomplete.

Useful developer options (see `main.c` for the full list) include:

- `--exe FILE` — path to the original `MAIN.EXE`;
- `--no-window` — run without opening an SDL window (useful for dumps);
- `--dump FILE.bmp` — save a rendered frame;
- `--city N --save-slot N` — open an existing town/save path;
- `--new-game N` — enter the new-game flow for hero N;
- `--scale N` — window scale factor.

These switches are development interfaces and may change without notice.

## Known build limitations of this snapshot

- No tests are built yet. The private development tree has a data-driven test
  harness, but it is not part of this public snapshot.
- There is no install target for game data, no packaging and no CI
  configuration yet.
- Linux runtime support has not been validated, despite the portable build.
- Some code paths use Windows path separators or hard-coded `uw2_orig/`
  locations. This is a known portability debt.
- Warning flags are enabled (`-Wall -Wextra -Wshadow -Wconversion`; GCC also
  uses `-Wno-format-truncation` for one existing `snprintf` site). If you use a
  different compiler and find new warnings, please report them with the
  compiler version and flags. `-DUW2_WARNINGS_AS_ERRORS=ON` turns warnings into
  errors.

## Verification history

- 2026-12-22: the updated public source set (70 C files, including the new
  sea, duel, naval-battle and story-host modules) was compiled and linked
  directly with MinGW-w64 GCC 16.2.0 and SDL3 3.4.20 on Windows x64 with the
  warning flags above, both at `-O2` and with Release-style `-O3 -DNDEBUG`,
  and produced no compiler warnings. The CMake configure step could not be
  re-run for this update; the earlier CMake verification below refers to the
  previous snapshot.
- 2026-12-18: the public snapshot was configured and built with CMake 4.4.4
  (Ninja generator), MinGW-w64 GCC 16.2.0 and SDL3 3.4.20 on Windows x64. All
  50 build steps completed without compiler warnings. Linux was not tested.
  The same source tree was also compiled directly with that compiler/SDL3 as a
  cross-check.

If you successfully build on another compiler or platform, please open an
issue or pull request with the compiler version, CMake flags and SDL3 version.

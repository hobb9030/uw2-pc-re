# Local game directory

Place your legally obtained English MS-DOS `MAIN.EXE` here if you want the
default path (`uw2_orig/MAIN.EXE`) to work.  The game files are **not**
tracked by git and must never be committed.

You can instead keep the game elsewhere and configure it:

```sh
python tools/setup_toolchain.py --game "C:\path\to\MAIN.EXE"
```

or set `UW2_MAIN_EXE`.

Do not add data archives, extracted graphics, music, text banks or save files
to this directory or to the repository.

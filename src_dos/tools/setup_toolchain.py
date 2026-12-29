#!/usr/bin/env python3
"""Record local paths to MSC 6.00A, DOSBox and MAIN.EXE.

The src_dos recovery workspace does not distribute the Microsoft compiler,
DOSBox or the original game executable.  This helper only validates paths that
the user already owns and writes them to ``work/toolchain.json`` for the other
tools.

Examples (from the src_dos directory):

    python tools/setup_toolchain.py --msc C:\\msc6-run --dosbox C:\\DOSBox-0.74\\DOSBox.exe
    python tools/setup_toolchain.py --game C:\\games\\uw2\\MAIN.EXE
    python tools/setup_toolchain.py --check

The --msc path may point either to a directory containing an ``msc`` subfolder
(``BIN/CL.EXE``, ``INCLUDE``, ``LIB``) or directly to that ``msc`` folder.
"""

from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CONFIG = ROOT / "work" / "toolchain.json"


def ci_path(base: Path, *parts: str) -> Path | None:
    """Resolve *parts* under *base* ignoring case, returning the first match."""
    current = base
    for part in parts:
        if not current.is_dir():
            return None
        match = next((child for child in current.iterdir()
                      if child.name.lower() == part.lower()), None)
        if match is None:
            return None
        current = match
    return current


def resolve_msc_kit(raw: str) -> Path:
    path = Path(raw).expanduser().resolve()
    if not path.is_dir():
        raise SystemExit(f"--msc: directory not found: {path}")
    if (path / "msc").is_dir() or ci_path(path, "msc") is not None:
        kit = path
    elif ci_path(path, "BIN", "CL.EXE") or ci_path(path, "bin", "cl.exe"):
        kit = path.parent
    else:
        raise SystemExit(
            f"--msc: expected a directory with msc/BIN/CL.EXE or the msc "
            f"directory itself: {path}")
    if not (ci_path(kit, "msc", "BIN", "CL.EXE")
            and ci_path(kit, "msc", "INCLUDE")
            and ci_path(kit, "msc", "LIB")):
        raise SystemExit(
            f"--msc: incomplete MSC 6.00A kit (need msc/BIN/CL.EXE, "
            f"msc/INCLUDE and msc/LIB): {kit}")
    return kit


def resolve_dosbox(raw: str) -> Path:
    path = Path(raw).expanduser().resolve()
    if path.is_dir():
        for name in ("DOSBox.exe", "dosbox.exe", "dosbox-x.exe",
                     "DOSBox-X.exe"):
            candidate = ci_path(path, name)
            if candidate is not None and candidate.is_file():
                return candidate
        raise SystemExit(f"--dosbox: no DOSBox executable in {path}")
    if not path.is_file():
        raise SystemExit(f"--dosbox: executable not found: {path}")
    return path


def resolve_game(raw: str) -> Path:
    path = Path(raw).expanduser().resolve()
    if not path.is_file():
        raise SystemExit(f"--game: file not found: {path}")
    if path.read_bytes()[:2] != b"MZ":
        raise SystemExit(f"--game: not an MZ executable: {path}")
    return path


def load_config() -> dict:
    if not CONFIG.is_file():
        return {}
    try:
        data = json.loads(CONFIG.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return {}
    return data if isinstance(data, dict) else {}


def check_path(kind: str, value: str | None) -> tuple[bool, str]:
    if not value:
        return False, f"{kind}: not configured"
    path = Path(value)
    if not path.exists():
        return False, f"{kind}: not found: {path}"
    if kind == "msc_kit":
        ok = (ci_path(path, "msc", "BIN", "CL.EXE")
              and ci_path(path, "msc", "INCLUDE")
              and ci_path(path, "msc", "LIB"))
        return (bool(ok), f"{kind}: {path}" if ok else
                f"{kind}: incomplete MSC kit: {path}")
    if kind == "dosbox":
        return path.is_file(), f"{kind}: {path}"
    if kind == "main_exe":
        if not path.is_file():
            return False, f"{kind}: not found: {path}"
        if path.read_bytes()[:2] != b"MZ":
            return False, f"{kind}: not an MZ executable: {path}"
        return True, f"{kind}: {path}"
    return path.exists(), f"{kind}: {path}"


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--msc", metavar="DIR",
                        help="MSC 6.00A kit directory (msc6-run or its msc dir)")
    parser.add_argument("--dosbox", metavar="EXE",
                        help="path to DOSBox.exe or DOSBox-X executable")
    parser.add_argument("--game", metavar="EXE",
                        help="path to the user's MAIN.EXE")
    parser.add_argument("--check", action="store_true",
                        help="only validate the current configuration")
    args = parser.parse_args(argv)

    config = load_config()
    changed = False
    if args.msc:
        config["msc_kit"] = str(resolve_msc_kit(args.msc))
        changed = True
    if args.dosbox:
        config["dosbox"] = str(resolve_dosbox(args.dosbox))
        changed = True
    if args.game:
        config["main_exe"] = str(resolve_game(args.game))
        changed = True

    if changed:
        CONFIG.parent.mkdir(parents=True, exist_ok=True)
        CONFIG.write_text(json.dumps(config, indent=2) + "\n",
                          encoding="utf-8")
        print(f"wrote {CONFIG}")

    if args.check or not changed:
        ok = True
        for key in ("msc_kit", "dosbox", "main_exe"):
            good, line = check_path(key, config.get(key))
            print(("OK   " if good else "FAIL ") + line)
            ok = ok and good
        if not ok:
            print("\nConfigure the missing paths with:")
            print("  python tools/setup_toolchain.py --msc <dir> --dosbox <exe> "
                  "--game <MAIN.EXE>")
            print("Alternatively place MAIN.EXE at uw2_orig/MAIN.EXE and set "
                  "UW2_MSC_KIT / UW2_DOSBOX.")
            return 1
        print("\nToolchain is ready. Run: python tools/ccheck.py")
        return 0

    print("\nNext: python tools/ccheck.py")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

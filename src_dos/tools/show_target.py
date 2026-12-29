#!/usr/bin/env python3
"""Print one target function's assembly from the monolithic ASM sources.

The address is an image offset, the same coordinate used by
notes/c-functions.csv and notes/c-triage.csv:

    python tools/show_target.py 0x32C39
    python tools/show_target.py 0x2D4A8 --context 40

The function is found by its ``loc_<image-offset>:`` label in
src/main/asm/seg*_mono.asm and printed until the next function label.  For a
Ghidra address (image offset + 0x10000) pass --ghidra.
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ASM_DIR = ROOT / "src" / "main" / "asm"

LABEL = re.compile(r"^[A-Za-z_@$?][A-Za-z0-9_@$?]*:\s*$")
LOC_LABEL = re.compile(r"^loc_[0-9A-Fa-f]+:\s*$")
FUNC_LABEL = re.compile(r"^f_[0-9A-Fa-f]+:\s*$")


def find_lines(address: int) -> tuple[Path, list[str], int] | None:
    loc = f"loc_{address:05X}:"
    fallback = None
    for path in sorted(ASM_DIR.glob("seg*_mono.asm")):
        lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
        for index, line in enumerate(lines):
            if line.strip() == loc:
                return path, lines, index
            if fallback is None and line.strip() == f"f_{address:05X}:":
                fallback = (path, lines, index)
    return fallback


def function_end(lines: list[str], start: int) -> int:
    for index in range(start + 1, len(lines)):
        line = lines[index]
        stripped = line.strip()
        if LOC_LABEL.match(stripped):
            continue
        if FUNC_LABEL.match(stripped):
            return index
        if LABEL.match(stripped) and not stripped.startswith("loc_"):
            if index + 1 < len(lines) and LOC_LABEL.match(lines[index + 1].strip()):
                return index
    return len(lines)


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("address",
                        help="image offset (hex or decimal); add --ghidra for "
                             "image+0x10000 addresses")
    parser.add_argument("--ghidra", action="store_true",
                        help="the address is in Ghidra coordinates (subtract 0x10000)")
    parser.add_argument("--context", type=int, default=0,
                        help="also print N lines before the function (default 0)")
    args = parser.parse_args(argv)

    address = int(args.address, 0)
    if args.ghidra:
        if address < 0x10000:
            raise SystemExit("--ghidra: address must be at least 0x10000")
        address -= 0x10000
    found = find_lines(address)
    if found is None:
        raise SystemExit(
            f"no loc_{address:05X} or f_{address:05X} label in {ASM_DIR}")
    path, lines, start = found
    end = function_end(lines, start)
    lo = max(0, start - args.context)
    print(f"; {path.relative_to(ROOT)} (image offset 0x{address:05X})")
    for line in lines[lo:end]:
        print(line)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

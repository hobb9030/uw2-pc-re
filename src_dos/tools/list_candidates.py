#!/usr/bin/env python3
"""List small, complete unknown functions with resolved call targets.

This is the helper that produced work/calls_resolved2.txt.  A candidate is an
unknown triage row that has a C-like frame/body class, a complete return
instruction, and only far calls or calls to known functions:

    python tools/list_candidates.py
    python tools/list_candidates.py --max-size 60 --limit 40

The output is sorted by function extent.  The candidate is still only a lead:
read the target assembly and verify the recovered C with ccheck.py.
"""

from __future__ import annotations

import argparse
import csv
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import ccheck  # noqa: E402
from capstone import CS_ARCH_X86, CS_MODE_16, Cs  # noqa: E402


def read_rows(path: Path) -> list[dict[str, str]]:
    with path.open(newline="", encoding="utf-8") as handle:
        return list(csv.DictReader(handle, delimiter=";"))


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--min-size", type=int, default=6)
    parser.add_argument("--max-size", type=int, default=90)
    parser.add_argument("--limit", type=int, default=0,
                        help="print at most this many rows (0 = all)")
    args = parser.parse_args(argv)

    image = ccheck.read_image()
    segments = ccheck.load_segments()
    md = Cs(CS_ARCH_X86, CS_MODE_16)

    triage = {}
    for row in read_rows(ROOT / "notes" / "c-triage.csv"):
        triage[int(row["image_offset"], 16)] = row
    classes = {}
    for row in read_rows(ROOT / "notes" / "c-classes.csv"):
        try:
            classes[int(row["image_offset"], 16)] = row["class"]
        except (KeyError, ValueError):
            pass
    recovered = {int(row["image_offset"], 16): row["symbol"]
                 for row in read_rows(ROOT / "notes" / "c-functions.csv")}
    known = {}
    for row in read_rows(ROOT / "notes" / "functions-reloc.csv"):
        try:
            known[int(row["addr"], 16) - 0x10000] = row["name"]
        except (KeyError, ValueError):
            pass
    alias = {}
    for row in read_rows(ROOT / "notes" / "names.csv"):
        try:
            addr = int(row["addr"], 16)
        except (KeyError, ValueError):
            continue
        if addr >= 0x10000 and row["name"].startswith("FUN_"):
            alias.setdefault(addr - 0x10000, row["name"])

    def segment_of(offset: int):
        for segment in segments:
            if segment["base"] <= offset < segment["base"] + segment["size"]:
                return segment
        return None

    def returns_ok(offset: int, extent: int) -> bool:
        instructions = list(md.disasm(image[offset:offset + extent], offset))
        return bool(instructions) and instructions[-1].mnemonic in ("ret", "retf") \
            and instructions[-1].address + instructions[-1].size == offset + extent

    rows = []
    for offset, tri in triage.items():
        if tri.get("class") != "unknown":
            continue
        extent = int(tri["size"])
        if extent < args.min_size or extent > args.max_size:
            continue
        body_class = classes.get(offset, "")
        if body_class not in ("c-frame", "c-frameless", "c-frame-bp"):
            continue
        if not returns_ok(offset, extent):
            continue
        segment = segment_of(offset)
        if segment is None:
            continue
        instructions = list(md.disasm(image[offset:offset + extent], offset))
        calls = []
        intra = 0
        for index, instruction in enumerate(instructions):
            if instruction.mnemonic == "call":
                rel = int.from_bytes(instruction.bytes[1:3], "little", signed=True)
                target_ip = (instruction.address - segment["base"]
                             + instruction.size + rel) & 0xFFFF
                target = target_ip + segment["base"]
                translated = (index >= 2
                              and instructions[index - 1].mnemonic == "push"
                              and instructions[index - 1].op_str == "cs"
                              and instructions[index - 2].mnemonic == "nop")
                calls.append((target, "T" if translated else "I"))
                if not translated:
                    intra += 1
            elif instruction.mnemonic == "lcall" and "[" not in instruction.op_str:
                parts = instruction.op_str.replace(" ", "").split(",")
                try:
                    seg = int(parts[0], 16)
                    ip = int(parts[1], 16)
                except (IndexError, ValueError):
                    continue
                calls.append((seg * 16 + ip, "F"))
        rows.append((offset, extent, tri["symbol"], body_class, calls, intra))

    rows.sort(key=lambda row: row[1])
    if args.limit:
        rows = rows[:args.limit]
    for offset, extent, symbol, body_class, calls, intra in rows:
        names = []
        for target, tag in calls:
            name = (recovered.get(target) or known.get(target)
                    or alias.get(target) or "?")
            names.append(f"{tag}:{target:05X}{name}")
        print(f"{offset:05X} ext={extent:3d} {symbol:22s} {body_class:12s} "
              f"intra={intra} {' '.join(names)}")
    print("total", len(rows))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

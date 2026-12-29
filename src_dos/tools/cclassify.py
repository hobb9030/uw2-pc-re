#!/usr/bin/env python3
"""Provisional C/asm classification of the triage `unknown` rows.

Reads:
  notes/c-triage.csv           existing classes (recovered/runtime/artifact/...)
  work/function-ranges.csv     Ghidra body chunks per function
  uw2_orig/MAIN.EXE            code bytes

For every row that the triage still marks `unknown`, disassembles its body
chunks and records two facts: whether it has a C frame (`push bp; mov bp,sp`
and a `mov sp,bp`/`leave` restore) and whether it contains low-level
instructions (`int`, `in`, `out`, `cli`, `sti`, `iret`, `hlt`).  The resulting
class is a **heuristic lead**, not proof of origin:
  c-frame            frame + mov sp,bp, no low-level: strongest C candidate
  c-frame-bp         frame without mov sp,bp, no low-level: C with no locals,
                     or an epilogue in a body chunk Ghidra did not export
  c-frameless        no frame, no low-level: leaf/frameless C candidate
  c-frame-inline-asm frame + low-level: C with inline assembly (needs review)
  asm-lowlevel       low-level instructions, no frame
  asm-bp-noframe     no frame but uses the caller's BP (assembly helper)
  frame-lowlevel     frame + low-level without sp restore (assembly lead)

Output: notes/c-classes.csv
  image_offset;size;symbol;class;evidence
"""

from __future__ import annotations

import argparse
import csv
import sys
from pathlib import Path

from capstone import CS_ARCH_X86, CS_MODE_16, Cs

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import toolconfig  # noqa: E402

IMAGE = toolconfig.configured_path("main_exe",
                                   ROOT / "uw2_orig" / "MAIN.EXE")
TRIAGE = ROOT / "notes" / "c-triage.csv"
RANGES = ROOT / "work" / "function-ranges.csv"
OUT = ROOT / "notes" / "c-classes.csv"

LOWLEVEL = {"int", "in", "out", "cli", "sti", "iret", "hlt"}
IMAGE_OFFSET = 0x10000


def read_csv(path: Path) -> list[dict[str, str]]:
    with path.open(newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f, delimiter=";"))


def image_bytes() -> bytes:
    data = IMAGE.read_bytes()
    header = int.from_bytes(data[8:10], "little") * 16
    return data[header:]


def load_ranges() -> dict[int, list[tuple[int, int]]]:
    out: dict[int, list[tuple[int, int]]] = {}
    for row in read_csv(RANGES):
        try:
            addr = int(row["addr"], 16) - IMAGE_OFFSET
        except (ValueError, KeyError):
            continue
        chunks = []
        for part in row.get("ranges", "").split(","):
            part = part.strip()
            if "-" not in part:
                continue
            lo, hi = part.split("-", 1)
            chunks.append((int(lo, 16) - IMAGE_OFFSET, int(hi, 16) - IMAGE_OFFSET + 1))
        out[addr] = chunks
    return out


def disassemble(image: bytes, chunks: list[tuple[int, int]]) -> list[tuple[int, str, str]]:
    md = Cs(CS_ARCH_X86, CS_MODE_16)
    out = []
    for lo, hi in chunks:
        blob = image[lo:hi]
        for insn in md.disasm(blob, lo):
            out.append((insn.address, insn.mnemonic, insn.op_str))
    return out


def classify(insns: list[tuple[int, str, str]]) -> tuple[str, str]:
    if not insns:
        return "unknown", "no body chunks"
    mn = [i[1] for i in insns]
    low = sorted({m for m in mn if m in LOWLEVEL})
    first = [f"{m} {o}".strip() for _a, m, o in insns[:4]]
    frame = (len(insns) >= 2 and insns[0][1] == "push" and insns[0][2] == "bp"
             and insns[1][1] == "mov" and insns[1][2].replace(" ", "") == "bp,sp")
    restore = any(m == "mov" and o.replace(" ", "") == "sp,bp" for _a, m, o in insns) \
        or any(m == "leave" for _a, m, o in insns)
    uses_bp = any("bp" in o for _a, m, o in insns if m not in ("push", "pop"))
    calls = sum(1 for m in mn if m in ("call", "lcall"))
    if low:
        if frame and restore:
            return "c-frame-inline-asm", f"frame; low-level: {','.join(low)}; calls {calls}"
        if frame:
            return "frame-lowlevel", f"frame, no sp restore; low-level: {','.join(low)}"
        return "asm-lowlevel", f"no frame; low-level: {','.join(low)}; calls {calls}"
    if frame:
        if restore:
            return "c-frame", f"frame push bp/mov bp,sp + mov sp,bp; no low-level; calls {calls}"
        return "c-frame-bp", f"frame without mov sp,bp; no low-level; calls {calls}"
    if uses_bp:
        return "asm-bp-noframe", f"no frame but uses bp; no low-level; calls {calls}"
    return "c-frameless", f"no frame; no low-level; calls {calls}"


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", type=Path, default=OUT)
    args = ap.parse_args(argv)

    image = image_bytes()
    ranges = load_ranges()
    rows = []
    counts: dict[str, int] = {}
    for row in read_csv(TRIAGE):
        off = int(row["image_offset"], 0)
        if row["class"] != "unknown":
            klass = row["class"]
            evidence = row["evidence"]
        else:
            chunks = ranges.get(off, [])
            klass, evidence = classify(disassemble(image, chunks))
        counts[klass] = counts.get(klass, 0) + 1
        rows.append([row["image_offset"], row["size"], row["symbol"], klass, evidence])

    with args.out.open("w", newline="", encoding="utf-8") as f:
        writer = csv.writer(f, delimiter=";", lineterminator="\n")
        writer.writerow(["image_offset", "size", "symbol", "class", "evidence"])
        writer.writerows(rows)

    print("classes:")
    for klass, count in sorted(counts.items(), key=lambda kv: -kv[1]):
        print(f"  {klass:<20} {count}")
    print(f"written: {args.out.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

#!/usr/bin/env python3
"""Regenerate notes/c-triage.csv — the C-recovery conversion triage.

Inputs:
  notes/functions-reloc.csv  relocated Ghidra inventory (1352 code entries)
  notes/c-functions.csv      recovered C functions (registered symbols)
  notes/names.csv            manual name registry (known ASM wrappers)
  notes/data_ranges.csv      audited jump tables (switch sites)

Classification (first match wins):
  recovered-C       image offset in c-functions.csv (verified C)
  runtime           start in the contiguous runtime region [0x3344, 0x3FE8)
  artifact          Ghidra caseD_*/thunk_* label (not a standalone C function)
  asm-known         known low-level ASM wrapper (names.csv: palette/kbd/mouse/ems)
  switch-candidate  function contains a real `jmp word ptr cs:[bx+disp]` whose
                    table is declared in data_ranges.csv
  unknown           not triaged yet (neither proof of C nor of ASM)

`size` is the extent to the next inventory entry (or the segment end), not the
Ghidra body-address count.  The `ghidra_addr` column is image + 0x10000.

Usage:
    python tools/ctriage.py                 # rewrite notes/c-triage.csv
    python tools/ctriage.py --out -         # print to stdout
"""

from __future__ import annotations

import argparse
import csv
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import toolconfig  # noqa: E402

FUNCTIONS = ROOT / "notes" / "functions-reloc.csv"
RECOVERED = ROOT / "notes" / "c-functions.csv"
NAMES = ROOT / "notes" / "names.csv"
DATA_RANGES = ROOT / "notes" / "data_ranges.csv"
SEGMAP = ROOT / "src" / "segmap.json"
IMAGE = toolconfig.configured_path("main_exe",
                                   ROOT / "uw2_orig" / "MAIN.EXE")
OUT = ROOT / "notes" / "c-triage.csv"

RUNTIME_START = 0x3344
RUNTIME_END = 0x3FE8
ASM_PREFIXES = ("kbd_", "mouse_", "ems_")
ASM_EXACT = {"palette_set_color"}
JMP_PATTERN = b"\x2e\xff\xa7"       # jmp word ptr cs:[bx + disp16]
IMAGE_OFFSET = 0x10000               # Ghidra address = image + 0x10000


def read_csv(path: Path) -> list[dict[str, str]]:
    with path.open(newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f, delimiter=";"))


def image_bytes() -> bytes:
    data = IMAGE.read_bytes()
    header = int.from_bytes(data[8:10], "little") * 16
    return data[header:]


def switch_sites(image: bytes) -> dict[int, list[int]]:
    """function image offset -> ascending switch site image offsets."""
    segmap = json.loads(SEGMAP.read_text(encoding="utf-8"))
    image_file = segmap["image"]["fileOffset"]
    segments = [
        (obj["index"], obj["fileStart"] - image_file, obj["size"])
        for obj in segmap["objects"]
        if obj["kind"].startswith("code")
    ]
    sites: list[int] = []
    for row in read_csv(DATA_RANGES):
        table = int(row["addr"], 16) - IMAGE_OFFSET
        for _index, base, size in segments:
            if base <= table < base + size:
                disp = table - base
                pattern = JMP_PATTERN + disp.to_bytes(2, "little")
                blob = image[base:base + size]
                at = blob.find(pattern)
                while at >= 0:
                    sites.append(base + at)
                    at = blob.find(pattern, at + 1)
                break
    return sites


def symbol_row(rows: list[dict[str, str]]) -> dict[str, dict[str, str]]:
    return {row["name"]: row for row in rows}


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", type=Path, default=OUT)
    args = ap.parse_args(argv)

    image = image_bytes()
    funcs = []
    for row in read_csv(FUNCTIONS):
        if row["seg"] not in ("0", "1", "2", "3"):
            continue
        funcs.append({
            "image": int(row["addr"], 16) - IMAGE_OFFSET,
            "name": row["name"],
        })
    funcs.sort(key=lambda r: r["image"])

    segmap = json.loads(SEGMAP.read_text(encoding="utf-8"))
    image_file = segmap["image"]["fileOffset"]
    segments = [
        (obj["fileStart"] - image_file, obj["size"])
        for obj in segmap["objects"]
        if obj["kind"].startswith("code")
    ]
    segment_ends = [base + size for base, size in segments]

    recovered = {}
    for row in read_csv(RECOVERED):
        off = int(row["image_offset"], 0)
        recovered[off] = row
    names = {}
    for row in read_csv(NAMES):
        try:
            names[int(row["addr"], 16) - IMAGE_OFFSET] = row["name"]
        except (ValueError, KeyError):
            continue

    sites = switch_sites(image)
    by_function: dict[int, list[int]] = {}
    for site in sites:
        owner = None
        for index, fn in enumerate(funcs):
            nxt = funcs[index + 1]["image"] if index + 1 < len(funcs) else None
            if fn["image"] <= site and (nxt is None or site < nxt):
                owner = fn["image"]
                break
        if owner is None:
            raise SystemExit(f"switch site 0x{site:X} is outside the inventory")
        by_function.setdefault(owner, []).append(site)
    expected = sum(1 for row in read_csv(DATA_RANGES))
    if len(sites) != expected:
        raise SystemExit(f"switch sites: found {len(sites)}, tables {expected}")

    out_rows: list[list[str]] = []
    counts: dict[str, int] = {}
    for index, fn in enumerate(funcs):
        off = fn["image"]
        seg_end = next(base + size for base, size in segments
                       if base <= off < base + size)
        if index + 1 < len(funcs):
            end = min(funcs[index + 1]["image"], seg_end)
        else:
            end = seg_end
        size = end - off
        symbol = fn["name"]
        row = recovered.get(off)
        if row is not None:
            klass = "recovered-C"
            symbol = row["symbol"]
            evidence = f"c-functions:{row['source']}"
            status = row.get("status") or "unverified"
        elif RUNTIME_START <= off < RUNTIME_END:
            klass = "runtime"
            evidence = "runtime region 0x3344-0x3FE8"
            status = "leave-runtime"
        elif symbol.startswith("caseD_") or symbol.startswith("thunk_"):
            klass = "artifact"
            evidence = "Ghidra artifact (case label/thunk)"
            status = "exclude-artifact"
        elif off in names and (names[off] in ASM_EXACT
                               or names[off].startswith(ASM_PREFIXES)):
            klass = "asm-known"
            evidence = f"names.csv:{names[off]}"
            status = "leave-asm"
        elif off in by_function:
            klass = "switch-candidate"
            evidence = "switch@" + ",".join(
                f"0x{site:X}" for site in sorted(by_function[off]))
            status = "needs-review"
        else:
            klass = "unknown"
            evidence = ""
            status = "needs-triage"
        counts[klass] = counts.get(klass, 0) + 1
        out_rows.append([
            f"0x{off:05X}", str(size), symbol,
            f"0x{off + IMAGE_OFFSET:05X}", klass, evidence, status,
        ])

    if str(args.out) == "-":
        stream = sys.stdout
        close = False
    else:
        args.out.parent.mkdir(parents=True, exist_ok=True)
        stream = args.out.open("w", newline="", encoding="utf-8")
        close = True
    writer = csv.writer(stream, delimiter=";", lineterminator="\n")
    writer.writerow(["image_offset", "size", "symbol", "ghidra_addr",
                     "class", "evidence", "status"])
    writer.writerows(out_rows)
    if close:
        stream.close()

    order = ["recovered-C", "switch-candidate", "asm-known", "runtime",
             "artifact", "unknown"]
    print("triage rows:", len(out_rows))
    print("  " + ", ".join(f"{k} {counts.get(k, 0)}" for k in order))
    print(f"switch sites: {len(sites)}")
    if str(args.out) != "-":
        print(f"written: {args.out.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

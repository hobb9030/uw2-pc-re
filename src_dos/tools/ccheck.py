#!/usr/bin/env python3
"""Check recovered C against MAIN.EXE with the original MSC 6.00A toolchain.

The game was built with the medium model:
    cl /c /AM /Ox /Os
    link /PACKCODE /FARCALLTRANSLATION

The linker rewrites a far call to a function in the same segment into
    NOP; PUSH CS; CALL NEAR rel16
(5 bytes, so layouts stay stable).  ccheck compiles the recovered C in
DOSBox, masks OMF relocation fields (FIXUPP) for the code compare, normalizes
that far-call form and compares the remaining bytes with the original image.
After a code match it verifies the masked relocation targets too: internal
labels / switch-table entries, and calls resolved through the project's name
tables.

Manifest: notes/c-functions.csv
    image_offset;size;symbol;source;flags;status
image_offset is relative to the image start (MAIN.EXE file offset minus the
MZ header).  flags is optional (default /AM /Ox /Os).  status is maintained
by --update.

Statuses:
  codegen-match          code matches and every fixup target was verified
  codegen-match-partial  code matches, but some fixup targets are unresolved
                         (typically data references not mapped yet)
  fixup-mismatch         code matches, but a call/table target is wrong
  size-mismatch          compiled function length differs from the manifest size
  mismatch               compiled code bytes differ outside relocation fields
  compile-error / missing-symbol / source-missing / object-short / image-range

Notes:
* An assembly helper declared extern compiles to CALL FAR; the linker
  rewrite is normalized automatically, so it does not need a C definition.
* C functions that called each other inside one original source module must
  be recovered in the same C file.  If only the caller is present, MSC emits
  a far call instead of the original push-cs/near call and the codegen will
  deliberately not match.

Examples:
    python tools/ccheck.py
    python tools/ccheck.py --source src/main/c/kbd.c
    python tools/ccheck.py --diff
    python tools/ccheck.py --update
"""

from __future__ import annotations

import argparse
import csv
import json
import shutil
import subprocess
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import omf  # noqa: E402
import toolconfig  # noqa: E402

IMAGE = toolconfig.configured_path("main_exe",
                                   ROOT / "uw2_orig" / "MAIN.EXE")
MANIFEST = ROOT / "notes" / "c-functions.csv"
WORKDIR = ROOT / "work" / "crec"
KITDIR = toolconfig.configured_path("msc_kit",
                                    ROOT / "work" / "msc6-run")
FIELDS = ["image_offset", "size", "symbol", "source", "status"]
DEFAULT_FLAGS = "/AM /Ox /Os"
SEGMAP = ROOT / "src" / "segmap.json"
SYMBOL_FILES = (
    (ROOT / "notes" / "names.csv", "name", "addr"),
    (ROOT / "notes" / "targets.csv", "name", "addr"),
    # Relocated Ghidra inventory (MZ relocations applied, data far-pointer
    # targets marked): correct function starts; notes/functions.csv comes from
    # the raw import and has bodies split at far calls.
    (ROOT / "notes" / "functions-reloc.csv", "name", "addr"),
    # Runtime symbols of the original MSC 6.00A library (image offsets in a
    # Ghidra-coordinate column); needed for C code that calls runtime helpers
    # such as __aFlmul (long multiply).
    (ROOT / "notes" / "rt-match.csv", "symbol", "ghidra"),
)


def read_image() -> bytes:
    data = IMAGE.read_bytes()
    if data[:2] != b"MZ":
        raise SystemExit(f"{IMAGE}: not an MZ executable")
    header = int.from_bytes(data[8:10], "little") * 16
    return data[header:]


def read_manifest(path: Path) -> tuple[list[str], list[dict[str, str]]]:
    with path.open(newline="", encoding="utf-8") as f:
        reader = csv.DictReader(f, delimiter=";")
        fieldnames = reader.fieldnames or []
        rows = [dict(r) for r in reader]
    missing = [f for f in FIELDS if f not in fieldnames]
    if missing:
        raise SystemExit(f"{path}: missing columns: {', '.join(missing)}")
    for row in rows:
        row["status"] = row.get("status") or ""
        row["flags"] = row.get("flags") or ""
    return fieldnames, rows


def write_manifest(path: Path, fieldnames: list[str], rows: list[dict[str, str]]) -> None:
    tmp = path.with_name(path.name + ".tmp")
    with tmp.open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=fieldnames, delimiter=";",
                                extrasaction="ignore")
        writer.writeheader()
        for row in rows:
            writer.writerow({k: row.get(k, "") for k in fieldnames})
    tmp.replace(path)


def validate_entries(rows: list[dict[str, str]]) -> None:
    """Reject malformed, duplicate or overlapping manifest entries early."""
    errors: list[str] = []
    seen_symbols: dict[str, str] = {}
    spans: list[tuple[int, int, str]] = []
    for row in rows:
        symbol = (row.get("symbol") or "").strip()
        try:
            offset = int(row["image_offset"], 0)
            size = int(row["size"], 0)
        except (KeyError, ValueError) as exc:
            errors.append(f"{symbol or '?'}: bad range ({exc})")
            continue
        if size <= 0:
            errors.append(f"{symbol or '?'}: non-positive size {size}")
            continue
        if symbol in seen_symbols:
            errors.append(f"duplicate symbol {symbol}: {seen_symbols[symbol]} "
                          f"and {row['source']}")
        seen_symbols[symbol] = row["source"]
        spans.append((offset, offset + size, symbol or "?"))
    for (a0, a1, an), (b0, _b1, bn) in zip(sorted(spans), sorted(spans)[1:]):
        if b0 < a1:
            errors.append(f"overlapping ranges: {an} and {bn}")
    if errors:
        raise SystemExit("\n".join(errors))


def dos_path(path: Path) -> str:
    """Absolute host path inside the project -> DOS path on the C: mount."""
    try:
        rel = path.resolve().relative_to(ROOT)
    except ValueError:
        raise SystemExit(f"{path}: outside the project, not visible in DOSBox")
    return "C:\\" + str(rel).replace("/", "\\")


def load_segments() -> list[dict]:
    data = json.loads(SEGMAP.read_text(encoding="utf-8"))
    image_file_offset = data["image"]["fileOffset"]
    segments: list[dict] = []
    for obj in data["objects"]:
        segments.append({
            "index": obj["index"],
            "base": obj["fileStart"] - image_file_offset,
            "size": obj["size"],
            "basePara": obj["basePara"],
            "kind": obj["kind"],
        })
    return segments


def segment_of(segments: list[dict], image_offset: int) -> dict | None:
    for seg in segments:
        if seg["base"] <= image_offset < seg["base"] + seg["size"]:
            return seg
    return None


def load_symbols(rows: list[dict[str, str]]) -> dict[str, int]:
    """name -> image offset, from the project's name tables and the manifest."""
    symbols: dict[str, int] = {}
    for path, name_col, addr_col in SYMBOL_FILES:
        if not path.exists():
            continue
        with path.open(newline="", encoding="utf-8") as f:
            for row in csv.DictReader(f, delimiter=";"):
                name = (row.get(name_col) or "").strip()
                raw = (row.get(addr_col) or "").strip()
                if not name or not raw:
                    continue
                try:
                    addr = int(raw, 0)
                except ValueError:
                    continue
                if addr >= 0x10000:
                    symbols.setdefault(name, addr - 0x10000)
    for row in rows:
        name = (row.get("symbol") or "").strip()
        raw = (row.get("image_offset") or "").strip()
        if name and raw:
            try:
                symbols.setdefault(name, int(raw, 0))
            except ValueError:
                pass
    return symbols


def resolve_symbol(symbols: dict[str, int], name: str) -> int | None:
    # cdecl uses a leading `_`, _fastcall a leading `@`.
    base = name.lstrip("@_")
    for candidate in (name, base, "_" + base, "@" + base):
        if candidate in symbols:
            return symbols[candidate]
    return None


def find_ds_range(segments: list[dict]) -> tuple[int, int] | None:
    """Image range addressed by DS: the DGROUP prefix segment, near data and BSS.

    The near data ends at DS:0xBE30, but BSS continues up to DS:0xC790 (see
    docs/02-target-binary.md §4.1); game globals in BSS (e.g. the PRNG seed at
    DS:0xC1CC) are valid near-data targets even though they are not in the file.
    """
    prefix = next((s for s in segments if s["kind"] == "data-runtime-prefix"), None)
    near = next((s for s in segments if s["kind"] == "data-near"), None)
    if prefix is None or near is None:
        return None
    return prefix["base"], prefix["base"] + 0xC790


def c_string_at(data: bytes, off: int) -> bytes | None:
    """NUL-terminated printable ASCII string at an object data offset, or None."""
    if off < 0 or off >= len(data):
        return None
    end = data.find(b"\0", off)
    if end < 0 or end - off < 4 or end - off > 200:
        return None
    value = data[off:end]
    if any(b < 0x20 or b >= 0x7F for b in value):
        return None
    return data[off:end + 1]


def unique_position(data: bytes, needle: bytes) -> tuple[int | None, int]:
    """Return (position, 1), (None, 0) if absent, or (None, -1) if ambiguous."""
    first = data.find(needle)
    if first < 0:
        return None, 0
    if data.find(needle, first + 1) >= 0:
        return None, -1
    return first, 1


def load_table_ranges() -> list[tuple[int, int]]:
    """Known data tables inside code segments (image offset, size)."""
    path = ROOT / "notes" / "data_ranges.csv"
    if not path.exists():
        return []
    rows: list[tuple[int, int]] = []
    with path.open(newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f, delimiter=";"):
            try:
                addr = int((row.get("addr") or "").strip(), 0)
                size = int((row.get("size") or "").strip(), 0)
            except ValueError:
                continue
            if addr >= 0x10000 and size > 0:
                rows.append((addr - 0x10000, size))
    return rows


def _disassemble_16(code: bytes, skips: list[tuple[int, int]]) -> list[tuple]:
    """Linear 16-bit disassembly, jumping over known data tables."""
    from capstone import CS_ARCH_X86, CS_MODE_16, Cs

    md = Cs(CS_ARCH_X86, CS_MODE_16)
    result: list[tuple] = []
    i = 0
    while i < len(code):
        jump = None
        for start, end in skips:
            if start <= i < end:
                jump = end
                break
        if jump is not None:
            i = min(jump, len(code))
            continue
        insn = next(md.disasm(code[i:i + 16], i, count=1), None)
        if insn is None:
            result.append((i, bytes([code[i]]), "db", f"0x{code[i]:02X}"))
            i += 1
            continue
        result.append((i, bytes(insn.bytes), insn.mnemonic, insn.op_str))
        i += insn.size
    return result


def format_instruction_diff(image_offset: int, obj_display: bytes, original: bytes,
                            tables: list[tuple[int, int]]) -> list[str]:
    """Original | compiled disassembly, with the first difference marked."""
    lo = image_offset
    hi = image_offset + len(original)
    skips: list[tuple[int, int]] = []
    for addr, size in tables:
        if addr < hi and addr + size > lo:
            skips.append((max(0, addr - lo), min(len(original), addr + size - lo)))
    try:
        orig_dis = _disassemble_16(original, skips)
        comp_dis = _disassemble_16(obj_display, skips)
    except ImportError:
        return ["instruction diff unavailable: capstone is not installed"]

    count = max(len(orig_dis), len(comp_dis))
    differing = [
        i for i in range(count)
        if (orig_dis[i][1:] if i < len(orig_dis) else None)
        != (comp_dis[i][1:] if i < len(comp_dis) else None)
    ]
    if not differing:
        return ["instruction diff: no instruction differs outside relocation bytes"]
    first = differing[0]
    start = max(0, first - 8)
    end = min(count, first + 12)
    lines = ["instruction diff (original | compiled; relocation bytes substituted):"]
    for i in range(start, end):
        o = orig_dis[i] if i < len(orig_dis) else None
        c = comp_dis[i] if i < len(comp_dis) else None
        left = f"{o[0]:04X} {o[2]:<8} {o[3]}" if o else ""
        right = f"{c[0]:04X} {c[2]:<8} {c[3]}" if c else ""
        mark = " " if (o is not None and c is not None and o[1:] == c[1:]) else "*"
        lines.append(f"  {mark} {left:<42} | {right}")
    if end < count:
        lines.append("  ... (more instructions follow)")
    return lines


def compile_sources(sources: list[Path], includes: list[Path],
                    flags_by_source: dict[str, str]) -> dict[str, dict]:
    sources = [src.resolve() for src in sources]
    WORKDIR.mkdir(parents=True, exist_ok=True)
    for pattern in ("c*.c", "c*.obj", "c*.log", "run.bat"):
        for old in WORKDIR.glob(pattern):
            old.unlink()

    jobs: list[tuple[Path, str]] = []
    for idx, src in enumerate(sorted(set(sources), key=str), 1):
        if not src.is_file():
            jobs.append((src, ""))
            continue
        short = f"c{idx:04d}"
        shutil.copyfile(src, WORKDIR / (short + ".c"))
        jobs.append((src, short))

    inc_dirs = {p.resolve() for p in includes}
    inc_dirs.update(p.parent.resolve() for p in sources if p.is_file())
    inc_flags = " ".join("/I" + dos_path(d) for d in sorted(inc_dirs, key=str))

    lines = [
        "@echo off",
        "set include=d:\\msc\\include",
        "set lib=d:\\msc\\lib",
        "set path=d:\\msc\\bin;d:\\msc\\binb",
        "c:",
        "cd \\work\\crec",
    ]
    for src, short in jobs:
        if short:
            flags = flags_by_source.get(str(src), DEFAULT_FLAGS).strip() or DEFAULT_FLAGS
            # > log is deliberate: "2>&1" breaks a DOSBox batch line.
            lines.append(f"cl /nologo /c {flags} {inc_flags} {short}.c > {short}.log")
    batch = WORKDIR / "run.bat"
    batch.write_text("\r\n".join(lines) + "\r\n", encoding="ascii")

    result = subprocess.run(
        [sys.executable, str(ROOT / "tools" / "dosrun.py"),
         "--dir", str(ROOT), "--bat", r"work\crec\run.bat",
         "--mount", f"d={KITDIR}", "--timeout", "180"],
        cwd=str(ROOT), capture_output=True, text=True,
    )
    out: dict[str, dict] = {}
    for src, short in jobs:
        key = str(src)
        if not short:
            out[key] = {"ok": False, "status": "source-missing", "log": "",
                        "obj": None}
            continue
        obj = WORKDIR / (short + ".obj")
        log_path = WORKDIR / (short + ".log")
        log = log_path.read_text(errors="replace") if log_path.exists() else ""
        out[key] = {
            "ok": obj.exists(),
            "status": "ok" if obj.exists() else "compile-error",
            "log": log or result.stdout + result.stderr,
            "obj": obj if obj.exists() else None,
        }
    return out


def find_public(mod: omf.Module, symbol: str) -> tuple[str, int, int] | None:
    # cdecl publics are `_name`; _fastcall publics are `@name`.
    candidates = {symbol, "_" + symbol, "@" + symbol, "@_" + symbol}
    for name, seg, off in mod.publics:
        if name in candidates:
            return name, seg, off
    return None


def verify_fixups(image_offset: int, size: int, mod: omf.Module, seg_idx: int,
                  func_off: int, obj_raw: bytes, original: bytes, image: bytes,
                  segments: list[dict], symbols: dict[str, int]) -> tuple[dict, list[str]]:
    """Check the values the linker fills in (FIXUPP), which the code compare masks."""
    stats = {"total": 0, "internal": 0, "call": 0, "data": 0, "unresolved": 0, "bad": 0,
             "unresolved_kinds": Counter()}
    problems: list[str] = []
    func_seg = segment_of(segments, image_offset)
    func_fixups = [
        f for f in mod.fixups
        if f.seg == seg_idx and f.offset + f.size > func_off
        and f.offset < func_off + size
    ]
    stats["total"] = len(func_fixups)
    if func_seg is None:
        stats["unresolved"] = len(func_fixups)
        stats["unresolved_kinds"]["no-segment"] = len(func_fixups)
        problems.append("function image offset is outside the segment map")
        return stats, problems
    orig_func_off = image_offset - func_seg["base"]
    ds_range = find_ds_range(segments)
    ds_base = ds_range[0] if ds_range else None
    ds_end = ds_range[1] if ds_range else None
    ds_blob = image[ds_range[0]:ds_range[1]] if ds_range else b""

    def bad(rel: int, what: str, got: int, expected: int) -> None:
        stats["bad"] += 1
        problems.append(f"+0x{rel:X} {what}: got 0x{got:04X}, "
                        f"expected 0x{expected:04X}")

    for f in func_fixups:
        rel = f.offset - func_off
        if rel < 0 or rel + f.size > size:
            stats["unresolved"] += 1
            stats["unresolved_kinds"]["outside"] += 1
            continue

        far_call = (f.loc == 3 and f.size == 4 and rel >= 1
                    and obj_raw[rel - 1] == 0x9A)
        near_call = (f.loc == 1 and f.size == 2 and rel >= 1
                     and obj_raw[rel - 1] == 0xE8)

        # Near-data references (16-bit offsets into DGROUP).
        if f.loc == 1 and f.size == 2:
            if f.target_kind == "ext" and 1 <= f.target_index <= len(mod.externs):
                data_name = mod.externs[f.target_index - 1]
                data_target = resolve_symbol(symbols, data_name)
                if (data_target is not None and ds_base is not None
                        and ds_end is not None
                        and ds_base <= data_target < ds_end):
                    # A `long` global produces two word references; the second
                    # one carries an addend (+2) in the object bytes.
                    addend = int.from_bytes(obj_raw[rel:rel + 2], "little")
                    expected = (data_target - ds_base + addend) & 0xFFFF
                    got = int.from_bytes(original[rel:rel + 2], "little")
                    if got == expected:
                        stats["data"] += 1
                    else:
                        bad(rel, f"data reference {data_name}", got, expected)
                    continue
            elif f.target_kind == "seg" and f.target_index != seg_idx:
                target_name = mod.seg_names.get(f.target_index, "")
                if target_name and not target_name.endswith("_TEXT"):
                    obj_data = mod.segments.get(f.target_index)
                    if obj_data is not None:
                        addend = int.from_bytes(obj_raw[rel:rel + 2], "little")
                        data_off = (f.displacement + addend) & 0xFFFF
                        key = c_string_at(obj_data, data_off)
                        if key is not None and ds_blob:
                            pos, kind = unique_position(ds_blob, key)
                            if pos is not None:
                                expected = pos & 0xFFFF
                                got = int.from_bytes(original[rel:rel + 2], "little")
                                if got == expected:
                                    stats["data"] += 1
                                else:
                                    bad(rel, f"data string {key!r}", got, expected)
                            else:
                                stats["unresolved"] += 1
                                stats["unresolved_kinds"][
                                    "data-string-ambiguous" if kind == -1
                                    else "data-string-not-found"] += 1
                            continue
                        stats["unresolved"] += 1
                        stats["unresolved_kinds"]["data-nonstring"] += 1
                        continue

        if far_call or near_call:
            if f.target_kind != "ext" or not (1 <= f.target_index <= len(mod.externs)):
                stats["unresolved"] += 1
                stats["unresolved_kinds"][f"{f.target_kind}#{f.target_index}"] += 1
                continue
            name = mod.externs[f.target_index - 1]
            target = resolve_symbol(symbols, name)
            if target is None:
                stats["unresolved"] += 1
                stats["unresolved_kinds"][f"unknown:{name}"] += 1
                continue
            target_seg = segment_of(segments, target)
            if target_seg is None:
                stats["unresolved"] += 1
                stats["unresolved_kinds"][f"segment:{name}"] += 1
                continue
            target_off = target - target_seg["base"]

            if far_call:
                if original[rel - 1] == 0x9A:
                    # Not translated: the image keeps the whole far pointer.
                    got_off = int.from_bytes(original[rel:rel + 2], "little")
                    got_seg = int.from_bytes(original[rel + 2:rel + 4], "little")
                    exp_off = target_off & 0xFFFF
                    exp_seg = target_seg["basePara"] & 0xFFFF
                    if got_off == exp_off and got_seg == exp_seg:
                        stats["call"] += 1
                    else:
                        stats["bad"] += 1
                        problems.append(
                            f"+0x{rel:X} far call {name}: got {got_seg:04X}:{got_off:04X}, "
                            f"expected {exp_seg:04X}:{exp_off:04X}")
                    continue
                if (rel >= 1 and original[rel - 1] == 0x90
                        and original[rel:rel + 2] == b"\x0E\xE8"):
                    # /FARCALLTRANSLATION: NOP; PUSH CS; CALL NEAR rel16.
                    if target_seg["index"] != func_seg["index"]:
                        stats["bad"] += 1
                        problems.append(
                            f"+0x{rel:X} translated far call {name}: target segment "
                            f"{target_seg['index']} != function segment {func_seg['index']}")
                        continue
                    rel16 = int.from_bytes(original[rel + 2:rel + 4], "little",
                                           signed=True)
                    got = (orig_func_off + rel + 4 + rel16) & 0xFFFF
                    if got == (target_off & 0xFFFF):
                        stats["call"] += 1
                    else:
                        bad(rel, f"translated far call {name}", got,
                            target_off & 0xFFFF)
                    continue
                stats["unresolved"] += 1
                stats["unresolved_kinds"]["far-call"] += 1
                continue

            # near call (push cs; call near or a direct near call)
            if target_seg["index"] != func_seg["index"]:
                stats["bad"] += 1
                problems.append(
                    f"+0x{rel:X} near call {name}: target segment "
                    f"{target_seg['index']} != function segment {func_seg['index']}")
                continue
            rel16 = int.from_bytes(original[rel:rel + 2], "little", signed=True)
            got = (orig_func_off + rel + 2 + rel16) & 0xFFFF
            if got == (target_off & 0xFFFF):
                stats["call"] += 1
            else:
                bad(rel, f"near call {name}", got, target_off & 0xFFFF)
            continue

        # A branch's displacement is already compared (relative offsets are the
        # same after relocation); do not apply the segment-offset rule to it.
        if (f.target_kind == "seg" and f.target_index == seg_idx
                and f.loc == 1 and f.size == 2):
            if rel >= 1 and obj_raw[rel - 1] in (0xE8, 0xE9, 0xEB):
                stats["unresolved"] += 1
                stats["unresolved_kinds"]["branch"] += 1
                continue
            if (rel >= 2 and obj_raw[rel - 2] == 0x0F
                    and (obj_raw[rel - 1] & 0xF0) == 0x80):
                stats["unresolved"] += 1
                stats["unresolved_kinds"]["branch"] += 1
                continue
            addend = int.from_bytes(obj_raw[rel:rel + 2], "little")
            obj_target = (f.displacement + addend) & 0xFFFF
            original_word = int.from_bytes(original[rel:rel + 2], "little")
            if orig_func_off <= original_word < orig_func_off + size:
                expected = (orig_func_off + obj_target - func_off) & 0xFFFF
                if original_word == expected:
                    stats["internal"] += 1
                else:
                    bad(rel, "internal target", original_word, expected)
            else:
                stats["unresolved"] += 1
                stats["unresolved_kinds"]["target-outside-function"] += 1
            continue

        stats["unresolved"] += 1
        stats["unresolved_kinds"][f"{f.target_kind}#{f.target_index}"] += 1

    return stats, problems


def check_entry(entry: dict[str, str], image: bytes, object_path: Path,
                segments: list[dict], symbols: dict[str, int],
                tables: list[tuple[int, int]], diff_mode: bool) -> tuple[str, str]:
    """Return (status, detail).  status == 'codegen-match' on success."""
    try:
        image_offset = int(entry["image_offset"], 0)
        size = int(entry["size"], 0)
    except ValueError as exc:
        return "bad-entry", str(exc)

    mod = omf.Module(object_path.name, 0)
    omf.parse_module(object_path.read_bytes(), mod)
    pub = find_public(mod, entry["symbol"].strip())
    if pub is None:
        return "missing-symbol", "symbol not found in " + object_path.name
    _name, seg_idx, func_off = pub

    seg_bytes = bytes(mod.segments.get(seg_idx, b""))
    # The manifest size is the length of the function as it appears in MAIN.EXE.
    # Check the compiled function's extent (to the next public symbol in the
    # same segment) so a too-small manifest entry cannot pass by comparing only
    # its prefix.  Trailing 0x90 bytes are alignment padding between functions.
    next_off = min(
        (o for _n, s, o in mod.publics if s == seg_idx and o > func_off),
        default=len(seg_bytes))
    compiled_len = next_off - func_off
    if compiled_len < size:
        return "size-mismatch", (
            f"compiled function is {compiled_len} B, manifest says {size}")
    if compiled_len > size and any(
            b != 0x90 for b in seg_bytes[func_off + size:next_off]):
        return "size-mismatch", (
            f"compiled function is {compiled_len} B, manifest says {size}")
    if func_off + size > len(seg_bytes):
        return "object-short", (f"object segment has {len(seg_bytes)} B, need "
                                f"0x{func_off + size:X}")
    original = image[image_offset:image_offset + size]
    if len(original) != size:
        return "image-range", f"image has only {len(original)} B at 0x{image_offset:X}"
    obj_raw = bytes(seg_bytes[func_off:func_off + size])
    obj = bytearray(obj_raw)

    # Mask relocation bytes (all bytes touched by an OMF fixup).
    mask = bytearray(size)
    for f in mod.fixups:
        if f.seg != seg_idx:
            continue
        rel = f.offset - func_off
        if rel + f.size <= 0 or rel >= size:
            continue
        for k in range(max(0, rel), min(size, rel + f.size)):
            mask[k] = 1

    # /FARCALLTRANSLATION: CALL FAR (9A + 4 operand bytes) that the linker
    # turned into NOP; PUSH CS; CALL NEAR.  The operand relocation still covers
    # all four old operand bytes; after normalization only the near displacement
    # (the last two) stays masked.
    translated = 0
    i = 0
    while i + 5 <= size:
        if (obj[i] == 0x9A and original[i:i + 3] == b"\x90\x0E\xE8"
                and all(mask[i + 1:i + 5])):
            obj[i:i + 3] = b"\x90\x0E\xE8"
            mask[i + 1] = 0
            mask[i + 2] = 0
            translated += 1
            i += 5
            continue
        i += 1

    diffs = [k for k in range(size) if not mask[k] and obj[k] != original[k]]
    if not diffs:
        stats, problems = verify_fixups(
            image_offset, size, mod, seg_idx, func_off, obj_raw, original,
            image, segments, symbols)
        if stats["bad"]:
            status = "fixup-mismatch"
        elif stats["unresolved"]:
            status = "codegen-match-partial"
        else:
            status = "codegen-match"
        detail = (f"masked {sum(mask)} B in {stats['total']} fixups; "
                  f"translated {translated} far call(s)\n"
                  f"fixups: {stats['internal']} internal target(s), "
                  f"{stats['call']} call target(s), {stats['data']} data target(s), "
                  f"{stats['unresolved']} unresolved, {stats['bad']} bad")
        if stats["unresolved_kinds"]:
            kinds = ", ".join(f"{k} x{v}"
                              for k, v in stats["unresolved_kinds"].most_common())
            detail += f"\nunresolved fixup kinds: {kinds}"
        for problem in problems:
            detail += f"\n      {problem}"
        return status, detail

    first = diffs[0]
    lo = max(0, first - 8)
    hi = min(size, first + 8)
    detail = (f"first difference at +0x{first:X}: got 0x{obj[first]:02X}, "
              f"expected 0x{original[first]:02X}")
    detail += f"\n      got    {obj[lo:hi].hex(' ')}"
    detail += f"\n      expect {original[lo:hi].hex(' ')}"
    if diff_mode:
        obj_display = bytearray(obj)
        for k in range(size):
            if mask[k]:
                obj_display[k] = original[k]
        detail += "\n" + "\n".join(
            format_instruction_diff(image_offset, bytes(obj_display), original, tables))
    return "mismatch", detail


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--manifest", type=Path, default=MANIFEST)
    ap.add_argument("--source", type=Path, default=None,
                    help="only check manifest entries from this C source")
    ap.add_argument("--only", action="append", default=[],
                    help="only check this symbol (repeatable)")
    ap.add_argument("--flags", default=None,
                    help="override compiler flags for this run (diagnostics)")
    ap.add_argument("--include", type=Path, action="append", default=[],
                    help="extra include directory (repeatable)")
    ap.add_argument("--update", action="store_true",
                    help="write result statuses back to the manifest")
    ap.add_argument("--verbose", action="store_true")
    ap.add_argument("--diff", action="store_true",
                    help="on a code mismatch, print an instruction-level diff")
    args = ap.parse_args(argv)

    fieldnames, rows = read_manifest(args.manifest)
    validate_entries(rows)
    wanted = args.source.resolve() if args.source else None
    wanted_symbols = {s.strip() for s in args.only}

    checked: list[dict[str, str]] = []
    for row in rows:
        if wanted is not None:
            try:
                if (ROOT / row["source"]).resolve() != wanted:
                    continue
            except OSError:
                continue
        if wanted_symbols and row["symbol"].strip() not in wanted_symbols:
            continue
        checked.append(row)
    if not checked:
        raise SystemExit("no manifest entries matched")

    sources = [(ROOT / row["source"]).resolve() for row in checked]
    flags_by_source: dict[str, str] = {}
    if args.flags is not None:
        override = args.flags.strip()
        if not override:
            raise SystemExit("--flags must not be empty")
        for src in sources:
            flags_by_source[str(src)] = override
    else:
        for row in checked:
            src = (ROOT / row["source"]).resolve()
            flags = row.get("flags", "").strip() or DEFAULT_FLAGS
            previous = flags_by_source.get(str(src))
            if previous is not None and previous != flags:
                raise SystemExit(f"{row['source']}: conflicting flags in manifest")
            flags_by_source[str(src)] = flags
    compiled = compile_sources(sources, args.include, flags_by_source)
    image = read_image()
    segments = load_segments()
    symbols = load_symbols(rows)
    tables = load_table_ranges()

    print(f"image: {IMAGE}  (image start at file 0x{int.from_bytes(IMAGE.read_bytes()[8:10], 'little') * 16:X})")
    print(f"{'offset':<8} {'size':>6}  {'symbol':<32} result")
    print("-" * 78)
    full = partial = failed = 0
    regressions = 0
    for row in checked:
        previous_status = (row.get("status") or "").strip()
        src_key = str((ROOT / row["source"]).resolve())
        info = compiled[src_key]
        if not info["ok"]:
            status = info["status"]
            detail = info["log"].strip()
            if len(detail) > 600:
                detail = detail[-600:]
        else:
            status, detail = check_entry(row, image, info["obj"], segments, symbols,
                                         tables, args.diff)
        if previous_status == "codegen-match" and status != "codegen-match":
            regressions += 1
            print(f"      REGRESSION: {row['symbol']} was codegen-match, now {status}")
        row["status"] = status
        if status == "codegen-match":
            full += 1
        elif status == "codegen-match-partial":
            partial += 1
        else:
            failed += 1
        print(f"{row['image_offset']:<8} {row['size']:>6}  {row['symbol']:<32} {status}")
        if args.verbose or status != "codegen-match":
            for line in detail.splitlines():
                print("      " + line)

    print(f"checked {len(checked)}: full {full}, partial {partial}, "
          f"failed {failed}, regressions {regressions}")
    if args.update:
        write_manifest(args.manifest, fieldnames, rows)
        print(f"manifest updated: {args.manifest}")
    return 1 if (partial or failed) else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

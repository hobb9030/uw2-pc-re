#!/usr/bin/env python3
"""Minimal reader for Microsoft C 6.00A OMF libraries (.LIB).

Why: extract runtime modules (code + public symbols) from the libraries in order to
match them against the bytes of our MAIN.EXE and name the runtime functions.

    python tools/omf.py list  work/toolchain/msc6-libs/LLIBCR.LI
    python tools/omf.py pubs  work/toolchain/msc6-libs/LLIBCR.LI crt0

OMF record structure: <type u8><length u16 LE><payload of length length>,
where length includes the trailing checksum byte.

Supported records: THEADR 0x80, COMENT 0x88, MODEND 0x8A/0x8B, EXTDEF 0x8C,
PUBDEF 0x90/0x91, LNAMES 0x96, SEGDEF 0x98/0x99, LEDATA 0xA0/0xA1 and
FIXUPP 0x9C/0x9D (THREAD + fixup subrecords).

Standard library only.
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path
from typing import NamedTuple

THEADR, LHEADR, COMENT, MODEND, MODEND32 = 0x80, 0x82, 0x88, 0x8A, 0x8B
EXTDEF, EXTDEF32 = 0x8C, 0x8D
PUBDEF, PUBDEF32 = 0x90, 0x91
LNAMES = 0x96
SEGDEF, SEGDEF32 = 0x98, 0x99
GRPDEF = 0x9A
LEDATA, LEDATA32 = 0xA0, 0xA1
FIXUPP, FIXUPP32 = 0x9C, 0x9D

# Number of bytes touched by a FIXUPP Location value.
LOC_SIZE = {0: 1, 1: 2, 2: 2, 3: 4, 4: 1, 5: 2, 6: 6, 7: 0, 8: 0,
            9: 4, 10: 0, 11: 6, 12: 0, 13: 4}

TARGET_KIND = {0: "seg", 1: "grp", 2: "ext", 3: "?", 4: "seg", 5: "grp",
               6: "ext", 7: "?"}


class Fixup(NamedTuple):
    """One FIXUP subrecord, in segment coordinates of the target object."""
    seg: int             # segment index of the location
    offset: int          # segment offset of the location
    size: int            # bytes patched by the linker
    loc: int             # LOC field (0=8-bit, 1=offset16, 2=seg16, 3=ptr32, ...)
    mode: int            # M bit: 1 = segment-relative, 0 = self-relative
    target_kind: str     # "seg", "grp" or "ext"
    target_index: int    # index of the segment/group/external (1-based)
    displacement: int    # target displacement (addend), 0 for methods 4..6

KNOWN = {THEADR, LHEADR, COMENT, MODEND, MODEND32, EXTDEF, EXTDEF32, PUBDEF, PUBDEF32,
         LNAMES, SEGDEF, SEGDEF32, GRPDEF, LEDATA, LEDATA32, 0x92, 0x94, 0x95, 0x97,
         FIXUPP, FIXUPP32, 0x9B, 0xA2, 0xA3, 0xB0, 0xB2, 0xB4, 0xB6, 0xB8, 0xB9}


class Module:
    __slots__ = ("name", "offset", "end", "segments", "seg_names", "publics",
                 "records", "fixups", "externs", "groups")

    def __init__(self, name: str, offset: int):
        self.name = name
        self.offset = offset
        self.end = offset
        self.segments: dict[int, bytearray] = {}   # segdef_index -> bytes
        self.seg_names: dict[int, str] = {}
        self.publics: list[tuple[str, int, int]] = []  # (name, segdef_index, offset)
        self.records: list[tuple[int, int]] = []       # (type, file offset)
        self.fixups: list[Fixup] = []
        self.externs: list[str] = []
        self.groups: list[tuple[int, list[int]]] = []

    def code_bytes(self) -> int:
        return sum(len(v) for v in self.segments.values())


def record_valid(data: bytes, pos: int, end: int) -> bool:
    """OMF record validation: length within bounds and checksum (sum of bytes ≡ 0 mod 256)."""
    if pos + 3 > end:
        return False
    length = data[pos + 1] | (data[pos + 2] << 8)
    if length < 1 or pos + 3 + length > end:
        return False
    return sum(data[pos:pos + 3 + length]) & 0xFF == 0


def iter_records(data: bytes, pos: int, end: int):
    while pos + 3 <= end:
        if not record_valid(data, pos, end):
            return
        rtype = data[pos]
        length = data[pos + 1] | (data[pos + 2] << 8)
        yield rtype, pos + 3, length - 1, pos      # payload without the checksum
        pos += 3 + length


def find_modules(data: bytes) -> list[Module]:
    modules: list[Module] = []
    pos = 0
    n = len(data)
    while pos < n - 4:
        if data[pos] == THEADR and record_valid(data, pos, n):
            length = data[pos + 1] | (data[pos + 2] << 8)
            if 3 <= length <= 128 and pos + 3 + length <= n:
                nl = data[pos + 3]
                raw = data[pos + 4:pos + 4 + nl]
                if nl == length - 2 and raw and all(32 <= c < 127 for c in raw):
                    mod = Module(raw.decode("latin-1"), pos)
                    parse_module(data, mod, limit=pos + 400_000)
                    modules.append(mod)
                    pos = mod.end
                    continue
        pos += 1
    return modules


def parse_module(data: bytes, mod: Module, limit: int | None = None) -> None:
    lnames: list[str] = []
    seg_attrs: dict[int, int] = {}
    segdef_index = 0
    # Nearest previous LEDATA record: (segment index, segment offset, length).
    last_ledata: tuple[int, int, int] | None = None
    # THREAD subrecords: (method, index or None), four frames and four targets.
    frame_threads: list[tuple[int, int | None] | None] = [None] * 4
    target_threads: list[tuple[int, int | None] | None] = [None] * 4
    pos = mod.offset
    end = min(len(data), limit) if limit else len(data)
    for rtype, payload, plen, rec_off in iter_records(data, pos, end):
        mod.records.append((rtype, rec_off))
        p = data[payload:payload + plen]
        if rtype == LNAMES:
            i = 0
            while i < len(p):
                ln = p[i]
                if i + 1 + ln > len(p):
                    break
                lnames.append(p[i + 1:i + 1 + ln].decode("latin-1", "replace"))
                i += 1 + ln
        elif rtype in (SEGDEF, SEGDEF32):
            i = 0
            attr = p[i]
            i += 1
            if (attr >> 5) == 0:      # absolute segment: frame + offset
                i += 3
            if rtype == SEGDEF32:
                seg_len = int.from_bytes(p[i:i + 4], "little")
                i += 4
            else:
                seg_len = int.from_bytes(p[i:i + 2], "little")
                i += 2
            name_idx, i = read_index(p, i)
            class_idx, i = read_index(p, i)
            if attr & 0x04:           # overlay name present
                _, i = read_index(p, i)
            segdef_index += 1
            seg_attrs[segdef_index] = attr
            if 1 <= name_idx <= len(lnames):
                mod.seg_names[segdef_index] = lnames[name_idx - 1]
            mod.segments.setdefault(segdef_index, bytearray(seg_len))
        elif rtype in (LEDATA, LEDATA32):
            seg_idx, i = read_index(p, 0)
            if rtype == LEDATA32:
                offset = int.from_bytes(p[i:i + 4], "little")
                i += 4
            else:
                offset = p[i] | (p[i + 1] << 8)
                i += 2
            chunk = p[i:]
            buf = mod.segments.setdefault(seg_idx, bytearray())
            if len(buf) < offset + len(chunk):
                buf.extend(b"\x00" * (offset + len(chunk) - len(buf)))
            buf[offset:offset + len(chunk)] = chunk
            last_ledata = (seg_idx, offset, len(chunk))
        elif rtype in (EXTDEF, EXTDEF32):
            i = 0
            while i < len(p):
                ln = p[i]
                if ln == 0 or i + 1 + ln > len(p):
                    break
                mod.externs.append(p[i + 1:i + 1 + ln].decode("latin-1", "replace"))
                i += 1 + ln
                _, i = read_index(p, i)            # type index
        elif rtype == GRPDEF:
            i = 0
            name_idx, i = read_index(p, i)
            members: list[int] = []
            while i < len(p) and p[i] == 0xFF:
                i += 1
                seg_idx, i = read_index(p, i)
                members.append(seg_idx)
            mod.groups.append((name_idx, members))
        elif rtype in (PUBDEF, PUBDEF32):
            i = 0
            group_idx, i = read_index(p, i)
            seg_idx, i = read_index(p, i)
            if seg_idx == 0 and rtype == PUBDEF:      # absolute: frame + offset
                i += 3
            while i < len(p):
                ln = p[i]
                if ln == 0 or i + 1 + ln > len(p):
                    break
                name = p[i + 1:i + 1 + ln].decode("latin-1", "replace")
                i += 1 + ln
                if rtype == PUBDEF32:
                    off = int.from_bytes(p[i:i + 4], "little")
                    i += 4
                else:
                    off = p[i] | (p[i + 1] << 8)
                    i += 2
                i += 1 if i < len(p) and p[i] <= 0x7F and _type_slot(p, i) else 0
                mod.publics.append((name, seg_idx, off))
        elif rtype in (FIXUPP, FIXUPP32):
            i = 0
            n = len(p)
            wide = rtype == FIXUPP32
            while i < n:
                b = p[i]
                if b & 0x80:                       # FIXUP subrecord
                    if i + 3 > n:
                        break
                    loc = (b >> 2) & 0x0F
                    mode = (b >> 6) & 1            # 1 = segment-relative
                    rec_off = ((b & 0x03) << 8) | p[i + 1]
                    i += 2
                    fixdat = p[i]
                    i += 1
                    f_thread = (fixdat >> 7) & 1
                    frame_field = (fixdat >> 4) & 0x07
                    t_thread = (fixdat >> 3) & 1
                    no_disp = (fixdat >> 2) & 1
                    targt = fixdat & 0x03
                    if f_thread:
                        th = frame_threads[frame_field & 3]
                        frame_method = th[0] if th else 0
                    else:
                        frame_method = frame_field
                        if frame_method in (0, 1, 2):
                            _, i = read_index(p, i)
                    if t_thread:
                        th = target_threads[targt]
                        target_method = (no_disp << 2) | ((th[0] & 3) if th else 0)
                        target_index = th[1] if th and th[1] is not None else 0
                    else:
                        target_method = (no_disp << 2) | targt
                        target_index = 0
                        if targt <= 2:                 # T0..T2 have an index datum
                            target_index, i = read_index(p, i)
                    displacement = 0
                    if not no_disp and (target_method & 3) <= 2:
                        n = 4 if wide else 2
                        displacement = int.from_bytes(p[i:i + n], "little")
                        i += n                            # target displacement
                    size = LOC_SIZE.get(loc, 0)
                    if last_ledata is not None and size:
                        seg_idx, seg_off, _ = last_ledata
                        mod.fixups.append(Fixup(
                            seg=seg_idx, offset=seg_off + rec_off, size=size,
                            loc=loc, mode=mode,
                            target_kind=TARGET_KIND.get(target_method, "?"),
                            target_index=target_index,
                            displacement=displacement))
                else:                              # THREAD subrecord
                    if i + 1 > n:
                        break
                    is_frame = (b >> 6) & 1
                    method = (b >> 2) & 0x07
                    thread_no = b & 0x03
                    i += 1
                    idx: int | None = None
                    if method in (0, 1, 2):
                        idx, i = read_index(p, i)
                    if is_frame:
                        frame_threads[thread_no] = (method, idx)
                    else:
                        target_threads[thread_no] = (method, idx)
        elif rtype in (MODEND, MODEND32):
            mod.end = rec_off + 3 + (data[rec_off + 1] | (data[rec_off + 2] << 8))
            return
        elif rtype == 0x88:          # COMENT — skip
            continue
    mod.end = min(mod.end or end, end)


def _type_slot(p: bytes, i: int) -> bool:
    """Heuristic: the type byte after the offset is present if after it comes
    a valid length of the next name (or the payload ends)."""
    if i >= len(p):
        return False
    nxt = i + 1
    if nxt == len(p):
        return True
    ln = p[nxt]
    return ln == 0 or nxt + 1 + ln <= len(p)


def read_index(p: bytes, i: int) -> tuple[int, int]:
    """OMF index: 1 byte, or 2 bytes when the high bit is set."""
    b0 = p[i]
    if b0 & 0x80:
        return ((b0 & 0x7F) << 8) | p[i + 1], i + 2
    return b0, i + 1


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description="OMF library reader for MSC 6.00A")
    ap.add_argument("cmd", choices=("list", "pubs"))
    ap.add_argument("lib", type=Path)
    ap.add_argument("module", nargs="?", default=None)
    args = ap.parse_args(argv)

    data = args.lib.read_bytes()
    mods = find_modules(data)

    if args.cmd == "list":
        print(f"{args.lib.name}: modules {len(mods)}")
        print(f"{'module':<24} {'code':>7} {'segs':>5} {'publics':>7}  segments")
        for m in mods:
            segs = ", ".join(f"{m.seg_names.get(k, f'#{k}')}:{len(v)}" for k, v in m.segments.items())
            print(f"{m.name:<24} {m.code_bytes():>7} {len(m.segments):>5} {len(m.publics):>7}  {segs[:70]}")
        return 0

    if not args.module:
        raise SystemExit("specify a module")
    for m in mods:
        if args.module.lower() in m.name.lower():
            print(f"module {m.name} (offset in library 0x{m.offset:X})")
            for k, v in m.segments.items():
                print(f"  segment {k} '{m.seg_names.get(k, '?')}' {len(v)} B")
            for name, seg, off in m.publics:
                print(f"  public {name:<24} seg {seg} +0x{off:04X}")
            return 0
    print("module not found")
    return 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

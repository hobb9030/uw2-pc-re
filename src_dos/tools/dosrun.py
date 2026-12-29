#!/usr/bin/env python3
"""Running DOS commands in DOSBox 0.74 (automation, without manual intervention).

Why: compiling MSC 6.00A (C layer, gate D4), running the original game (gate A6),
differential runs (TSR logger), linking LINK 5.10 to check header rules.

    python tools/dosrun.py --dir work/msc6-run --bat build.bat --timeout 90

    # game on C: (it hard-addresses C:MAIN.EXE), rig and MSC on other drives
    python tools/dosrun.py --dir work/run/a6 --bat d:\\bin\\a6.bat \\
        --mount d=work/difftest --mount e=work/msc6-run --timeout 60

The script creates a DOSBox configuration with `mount c <dir>` (+ additional `--mount`),
runs `<bat>` inside and exits; returns 0 if DOSBox exited on its own, and prints the
files `*.log` from the C: directory.

Standard library only.
"""

from __future__ import annotations

import argparse
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import toolconfig  # noqa: E402


def find_dosbox() -> Path | None:
    """Locate DOSBox using the local toolchain config or common locations."""
    configured = toolconfig.configured_path("dosbox")
    if configured is not None:
        return configured
    candidates = (
        ROOT / "work" / "dosbox" / "DOSBox.exe",
        ROOT / "work" / "dosbox" / "dosbox-x.exe",
        ROOT / "work" / "DOSBox-0.74" / "DOSBox.exe",
        ROOT / "DOSBox-0.74" / "DOSBox.exe",
        ROOT / "DOSBox-X" / "dosbox-x.exe",
        # Compatibility with the original development tree.
        ROOT / "Karon" / "Uncharted-Waters-2" / "DOSBox-0.74" / "DOSBox.exe",
    )
    for candidate in candidates:
        if candidate.is_file():
            return candidate
    return None


DOSBOX = find_dosbox()

CONF_TEMPLATE = """[sdl]
output=surface
fullscreen=false
autolock=false
[dosbox]
machine=svga_s3
memsize=16
captures=capture
[render]
frameskip=0
[cpu]
core=normal
cycles=fixed {cycles}
[autoexec]
@echo off
mount c "{mount}"
{extra_mounts}c:
call {bat}
{machine_hook}exit
"""


def parse_mounts(specs: list[str]) -> list[tuple[str, Path]]:
    out: list[tuple[str, Path]] = []
    for spec in specs:
        if "=" not in spec:
            raise SystemExit(f"--mount expects <letter>=<path>, got: {spec}")
        letter, _, path = spec.partition("=")
        out.append((letter.strip().rstrip(":").lower(), Path(path).resolve()))
    return out


def mount_lines(mounts: list[tuple[str, Path]], cdrom: bool, label: str) -> str:
    lines = []
    for letter, path in mounts:
        if not path.is_dir():
            raise SystemExit(f"mount: directory not found: {path}")
        if len(letter) != 1:
            raise SystemExit(f"mount: invalid drive letter: {letter!r}")
        if cdrom:
            lines.append(f'mount {letter} "{path}" -t cdrom -label {label}\n')
        else:
            lines.append(f'mount {letter} "{path}"\n')
    return "".join(lines)


CAPTURE_PS = (
    "$w = New-Object -ComObject WScript.Shell;"
    "$null = $w.AppActivate('{title}');"
    "Start-Sleep -Milliseconds 400;"
    "$w.SendKeys('^{{F5}}');"
    "Start-Sleep -Milliseconds 600;"
    "'sent'"
)


def send_capture(title: str) -> bool:
    """Press Ctrl+F5 in the DOSBox window (built-in screenshot)."""
    try:
        out = subprocess.run(
            ["powershell", "-NoProfile", "-Command", CAPTURE_PS.format(title=title)],
            capture_output=True, text=True, timeout=60)
    except (OSError, subprocess.SubprocessError) as exc:  # pragma: no cover
        print(f"capture: failed to send keys: {exc}")
        return False
    if "sent" not in (out.stdout or ""):
        print(f"capture: window '{title}' not activated: {out.stdout or out.stderr}".strip())
        return False
    return True


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description="Automated DOS script run in DOSBox 0.74")
    ap.add_argument("--dir", type=Path, required=True, help="directory mounted as C:")
    ap.add_argument("--bat", default="build.bat", help="BAT file: name in the --dir directory or a DOS path")
    ap.add_argument("--mount", action="append", default=[], metavar="D=PATH",
                    help="additional drive (repeatable)")
    ap.add_argument("--cdrom", action="store_true",
                    help="mount additional drives from --mount as CD-ROM (-t cdrom)")
    ap.add_argument("--cdlabel", default="UW2", help="CD-ROM label for --cdrom")
    ap.add_argument("--cycles", type=int, default=50000)
    ap.add_argument("--timeout", type=int, default=90)
    ap.add_argument("--dosbox", type=Path, default=None)
    ap.add_argument("--exec-after", default=None,
                    help="DOS command run in autoexec after call (for example dir > after.log)")
    ap.add_argument("--capture-after", type=float, action="append", default=[],
                    metavar="SEC", help="press Ctrl+F5 after SEC seconds (DOSBox screenshot)")
    ap.add_argument("--capture-title", default="DOSBox", help="DOSBox window title")
    ap.add_argument("--captures-dir", type=Path, default=None,
                    help="DOSBox screenshot directory (default <dosbox>/capture)")
    ap.add_argument("--no-logs", action="store_true", help="do not print *.log from the C: directory")
    ap.add_argument("--quiet", action="store_true", help="do not print the configuration name and elapsed time")
    args = ap.parse_args(argv)

    mount = args.dir.resolve()
    if not mount.is_dir():
        raise SystemExit(f"directory not found: {mount}")
    bat_is_dos_path = (":" in args.bat) or ("\\" in args.bat) or ("/" in args.bat)
    if not bat_is_dos_path and not (mount / args.bat).exists():
        raise SystemExit(f"missing {mount / args.bat}")
    dosbox = args.dosbox or DOSBOX
    if dosbox is None:
        raise SystemExit(
            "DOSBox not found. Run tools/setup_toolchain.py --dosbox <path>, "
            "set UW2_DOSBOX, or put DOSBox.exe under work/dosbox/.")
    if not dosbox.exists():
        raise SystemExit(f"DOSBox not found: {dosbox}")

    captures = (args.captures_dir or (dosbox.parent / "capture")).resolve()

    extra = parse_mounts(args.mount)
    extra_lines = mount_lines(extra, args.cdrom, args.cdlabel)
    machine_hook = ""
    if args.exec_after:
        machine_hook = args.exec_after + "\n"

    conf = mount / "_dosrun.conf"
    conf.write_text(
        CONF_TEMPLATE.format(cycles=args.cycles, mount=mount, bat=args.bat,
                             extra_mounts=extra_lines, machine_hook=machine_hook),
        encoding="ascii")

    before: set[Path] = set(captures.glob("*")) if captures.is_dir() else set()

    started = time.time()
    proc = subprocess.Popen(
        [str(dosbox), "-conf", str(conf), "-noconsole"],
        cwd=str(dosbox.parent),
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )
    deadline = started + args.timeout
    shots = sorted(args.capture_after)
    while proc.poll() is None and time.time() < deadline:
        now = time.time()
        if shots and now - started >= shots[0]:
            shots.pop(0)
            ok = send_capture(args.capture_title)
            print(f"capture: requesting Ctrl+F5 at {now - started:.1f} c: "
                  f"{'sent' if ok else 'NOT sent'}")
        time.sleep(1)
    elapsed = time.time() - started
    if proc.poll() is None:
        proc.kill()
        proc.wait()
        print(f"TIMEOUT {args.timeout} s — DOSBox forcibly stopped")
        code = 124
    else:
        # DOSBox 0.74 returns -1 on normal exit — treat it as success
        code = 0 if proc.returncode in (0, -1) else proc.returncode

    if not args.quiet:
        print(f"DOSBox: {elapsed:.1f} s, code {code}, configuration {conf.name}")

    if args.capture_after:
        after = sorted(p for p in captures.glob("*") if p not in before) if captures.is_dir() else []
        if after:
            print("--- screenshots ---")
            for p in after:
                print(f"{p}  ({p.stat().st_size} B)")
        else:
            print(f"--- screenshots: none (directory {captures}) ---")

    if not args.no_logs:
        logs = sorted(mount.glob("*.log"))
        if logs:
            print("--- logs ---")
            for log in logs:
                print(f"== {log.name} ==")
                text = log.read_text(encoding="latin-1", errors="replace").strip()
                print(text if text else "(empty)")
    return code


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

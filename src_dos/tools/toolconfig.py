"""Local tool paths for the standalone src_dos recovery workspace.

The recovery package never ships the proprietary compiler, DOSBox or the
original game executable.  The user supplies those locally with
``tools/setup_toolchain.py`` (or environment variables).

Resolution order for every setting:

1. environment variable (``UW2_MAIN_EXE``, ``UW2_MSC_KIT``, ``UW2_DOSBOX``)
2. ``work/toolchain.json``, written by ``tools/setup_toolchain.py``
3. the caller's default
"""

from __future__ import annotations

import json
import os
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CONFIG = ROOT / "work" / "toolchain.json"
ENV_NAMES = {
    "main_exe": "UW2_MAIN_EXE",
    "msc_kit": "UW2_MSC_KIT",
    "dosbox": "UW2_DOSBOX",
}


def load_config() -> dict:
    """Return work/toolchain.json, or an empty dict when it is absent/invalid."""
    if not CONFIG.is_file():
        return {}
    try:
        data = json.loads(CONFIG.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return {}
    return data if isinstance(data, dict) else {}


def configured_path(key: str, default: Path | None = None) -> Path | None:
    """Resolve a configured path for *key* (relative paths use src_dos root)."""
    env_name = ENV_NAMES.get(key)
    if env_name:
        value = os.environ.get(env_name)
        if value:
            return Path(value)
    raw = load_config().get(key)
    if raw:
        path = Path(raw)
        if not path.is_absolute():
            path = ROOT / path
        return path
    return default

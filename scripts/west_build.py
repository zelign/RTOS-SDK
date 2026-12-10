#!/usr/bin/env python3
"""`west build`: build the configuration saved by `west config`."""

from __future__ import annotations

import subprocess
import sys
from pathlib import Path

SDK_DIR = Path(__file__).resolve().parent.parent
STATE_PATH = SDK_DIR / ".west" / "config"


def read_build_config() -> str | None:
    if not STATE_PATH.exists():
        return None
    section = None
    for line in STATE_PATH.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#") or line.startswith(";"):
            continue
        if line.startswith("[") and line.endswith("]"):
            section = line[1:-1].strip()
            continue
        if section == "build" and "=" in line:
            key, value = line.split("=", 1)
            if key.strip() == "config":
                return value.strip()
    return None


def main() -> int:
    if len(sys.argv) > 1:
        print("west build takes no options; edit `west config` instead.",
              file=sys.stderr)
        return 2
    config = read_build_config()
    if not config:
        print("no saved configuration; run `west config` first.", file=sys.stderr)
        return 2
    if not Path(config).exists():
        print(f"saved configuration not found: {config}", file=sys.stderr)
        print("run `west config` again.", file=sys.stderr)
        return 2
    cmd = [sys.executable, str(SDK_DIR / "scripts" / "sdk_build.py"),
           "--config", config]
    print("[west build] " + " ".join(cmd))
    return subprocess.call(cmd)


if __name__ == "__main__":
    raise SystemExit(main())

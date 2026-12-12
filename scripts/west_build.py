#!/usr/bin/env python3
"""`west build`: build the defconfig selected by `west config`."""

from __future__ import annotations

import subprocess
import sys
from pathlib import Path

SDK_DIR = Path(__file__).resolve().parent.parent
STATE_PATH = SDK_DIR / ".west" / "config"


def read_value(key: str) -> str | None:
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
            k, v = line.split("=", 1)
            if k.strip() == key:
                return v.strip()
    return None


def main() -> int:
    if len(sys.argv) > 1:
        print("west build takes no options; select a config with west config.",
              file=sys.stderr)
        return 2
    defconfig = read_value("defconfig")
    config = read_value("config")
    if defconfig:
        if not (SDK_DIR / "boards" / "configs" / defconfig).exists():
            print(f"saved defconfig not found: {defconfig}", file=sys.stderr)
            print("run `west config` to select a current configuration.",
                  file=sys.stderr)
            return 2
        cmd = [sys.executable, str(SDK_DIR / "scripts" / "sdk_build.py"),
               "--defconfig", defconfig]
    elif config and Path(config).exists():
        cmd = [sys.executable, str(SDK_DIR / "scripts" / "sdk_build.py"),
               "--config", config]
    else:
        print("no saved configuration; run `west config` first.",
              file=sys.stderr)
        return 2
    print("[west build] " + " ".join(cmd))
    return subprocess.call(cmd)


if __name__ == "__main__":
    raise SystemExit(main())

#!/usr/bin/env python3
"""Minimal `west build` front-end for the SDK.

`west build` uses the configuration selected by `west config`, or a config
passed with `-b/--config`.  It always delegates to the defconfig pipeline so
`make <name>_defconfig` remains the single source of truth.
"""

from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path

SDK_DIR = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(SDK_DIR / "scripts"))
from west_config import read_saved, save_selection  # noqa: E402


def main() -> int:
    parser = argparse.ArgumentParser(add_help=True)
    parser.add_argument("-b", "--board", "--config", dest="config")
    parser.add_argument("-p", "--pristine", action="store_true")
    parser.add_argument("--no-build", action="store_true")
    args = parser.parse_args()

    selected = args.config or read_saved()
    if not selected:
        print("no configuration selected; run `west config` first",
              file=sys.stderr)
        return 2
    if not selected.endswith("_defconfig"):
        selected += "_defconfig"

    cmd = [sys.executable, str(SDK_DIR / "scripts" / "sdk_build.py"),
           "--defconfig", selected]
    if args.pristine:
        cmd.append("--clean")
    if args.no_build:
        cmd.append("--no-build")
    save_selection(selected)
    print("[west build] " + " ".join(cmd))
    return subprocess.call(cmd)


if __name__ == "__main__":
    raise SystemExit(main())

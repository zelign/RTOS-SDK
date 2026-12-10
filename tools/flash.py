#!/usr/bin/env python3
"""`west flash`: flash the saved build for the configured board/soc.

ARM STM32 targets use the st-flash binary built under tools/stlink.  The
firmware path is derived from the same {arch}-{board}-{kernel}-{soc} layout
used by `west build`.  8051 targets need an STC ISP programmer and are not
handled by st-flash.
"""

from __future__ import annotations

import os
import re
import subprocess
import sys
from pathlib import Path

SDK_DIR = Path(__file__).resolve().parent.parent
STATE = SDK_DIR / ".west" / "config"
OUTPUT = SDK_DIR / "output"


def read_state() -> dict[str, str]:
    values: dict[str, str] = {}
    if not STATE.exists():
        return values
    section = None
    for line in STATE.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        if line.startswith("[") and line.endswith("]"):
            section = line[1:-1]
            continue
        if section == "build" and "=" in line:
            k, v = line.split("=", 1)
            values[k.strip()] = v.strip()
    return values


def main() -> int:
    state = read_state()
    ident = "-".join(state.get(k, "") for k in ("arch", "board", "kernel", "soc"))
    if not all(state.get(k) for k in ("arch", "board", "kernel", "soc")):
        print("no saved build identity; run west config and west build first.",
              file=sys.stderr)
        return 2
    build_dir = OUTPUT / ident
    candidates = ["z100mini.hex", "demo.hex", "firmware.hex"]
    image = next((build_dir / c for c in candidates if (build_dir / c).exists()),
                 None)
    if image is None:
        print(f"no firmware image under {build_dir}", file=sys.stderr)
        return 2

    if state.get("arch") == "8051":
        print("8051 firmware:", image)
        cmd = os.environ.get("STC_ISP_CMD")
        if cmd:
            print("[west flash]", cmd, str(image))
            return subprocess.call(cmd.split() + [str(image)])
        print("Use STC-ISP: select the STC89C51/STC89C52 MCU, COM port,")
        print("open this HEX file, then power-cycle the board.")
        print("Or set STC_ISP_CMD (e.g. 'stcgal -P stc89') for a CLI programmer.")
        return 2

    st_flash = SDK_DIR / "tools" / "stlink" / "build" / "bin" / "st-flash"
    if not st_flash.exists():
        st_flash = Path("st-flash")
    cmd = [str(st_flash), "--reset", "write", str(image), "0x08000000"]
    print("[west flash]", " ".join(cmd))
    return subprocess.call(cmd)


if __name__ == "__main__":
    raise SystemExit(main())

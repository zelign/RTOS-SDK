#!/usr/bin/env python3
"""`west flash`: flash the saved build for the configured board/soc.

ARM STM32 targets use the st-flash binary built under tools/stlink.  The
firmware path is derived from the same {arch}-{board}-{kernel}-{soc} layout
used by `west build`.  8051 targets need an STC ISP programmer and are not
handled by st-flash.
"""

from __future__ import annotations

import argparse
import os
import subprocess
import sys
import termios
from pathlib import Path

from serial_log import DEFAULT_PORT, board_uart, build_baud, console, st_flash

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
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--console", action="store_true",
                        help="keep the F407 UART open for interactive commands")
    parser.add_argument("--port", default=DEFAULT_PORT)
    args = parser.parse_args()
    state = read_state()
    if args.console and state.get("board") != "f407t100":
        parser.error("--console requires f407t100")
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

    cmd = [st_flash(), "--connect-under-reset", "--reset",
           "--format", "ihex", "write", str(image)]
    print("[west flash]", " ".join(cmd), flush=True)
    if state["board"] != "f407t100":
        return subprocess.call(cmd)

    baud = build_baud(build_dir)
    try:
        with board_uart(args.port, baud, shared=True) as fd:
            if fd is not None:
                termios.tcflush(fd, termios.TCIFLUSH)
            ret = subprocess.call(cmd)
            if ret or fd is None:
                return ret

            print(f"[west flash] {args.port} @ {baud}", flush=True)
            if args.console:
                console(fd, 0, interactive=True)
            else:
                log = build_dir / "boot.log"
                count = console(fd, 2.0, output=log)
                if count:
                    print(f"\n[west flash] {count} UART bytes saved to {log}", flush=True)
                else:
                    print("[west flash] write verified but no UART data received",
                          file=sys.stderr)
                print("[west flash] Run west console to restart and use the CLI.")
    except (OSError, RuntimeError, ValueError, termios.error) as exc:
        print(f"[west flash] {exc}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

#!/usr/bin/env python3
"""`west config`: one menuconfig-style UI, saved to .west/sdk.config.

No command-line options: the UI itself is the configuration interface.  The
saved configuration is consumed by `west build`.
"""

from __future__ import annotations

import os
import sys
from pathlib import Path

import kconfiglib
import menuconfig

SDK_DIR = Path(__file__).resolve().parent.parent
WEST_DIR = SDK_DIR / ".west"
CONFIG_PATH = WEST_DIR / "sdk.config"
STATE_PATH = WEST_DIR / "config"


def write_state(values: dict[str, str]) -> None:
    WEST_DIR.mkdir(exist_ok=True)
    text = ""
    if STATE_PATH.exists():
        text = STATE_PATH.read_text(encoding="utf-8")
    if "[manifest]" not in text:
        text = "[manifest]\npath = .\nfile = west.yml\n\n" + text
    lines = text.splitlines()
    out: list[str] = []
    in_build = False
    seen: set[str] = set()
    for line in lines:
        stripped = line.strip()
        if stripped.startswith("[") and stripped.endswith("]"):
            in_build = stripped == "[build]"
            out.append(line)
            continue
        if in_build and "=" in stripped:
            key = stripped.split("=", 1)[0].strip()
            if key in values:
                out.append(f"{key} = {values[key]}")
                seen.add(key)
                continue
            if key == "defconfig":
                continue
        out.append(line)
    if "[build]" not in text:
        out.extend(["", "[build]"])
    insert = out.index("[build]") + 1
    for key, value in values.items():
        if key not in seen:
            out.insert(insert, f"{key} = {value}")
            insert += 1
    STATE_PATH.write_text("\n".join(out).rstrip() + "\n", encoding="utf-8")


def main() -> int:
    if len(sys.argv) > 1:
        print("west config takes no options; the menu is the interface.",
              file=sys.stderr)
        return 2
    if not sys.stdin.isatty():
        print("west config needs an interactive terminal (use a pty).",
              file=sys.stderr)
        return 2

    os.environ.setdefault("KCONFIG_CONFIG", str(CONFIG_PATH))
    kconf = kconfiglib.Kconfig(str(SDK_DIR / "Kconfig"))
    if CONFIG_PATH.exists():
        kconf.load_config(str(CONFIG_PATH))
    menuconfig.menuconfig(kconf)
    kconf.write_config(str(CONFIG_PATH))

    def sym(name: str) -> str:
        s = kconf.syms.get(name)
        return s.str_value if s else ""

    values = {
        "config": str(CONFIG_PATH),
        "arch": sym("ARCH_ID"),
        "board": sym("BOARD"),
        "kernel": sym("KERNEL_ID"),
        "soc": sym("SOC"),
        "product": sym("PRODUCT"),
    }
    write_state(values)
    print("\nConfiguration saved to", CONFIG_PATH)
    print("  arch   :", values["arch"])
    print("  board  :", values["board"])
    print("  kernel :", values["kernel"])
    print("  soc    :", values["soc"])
    print("\nRun `west build` to build it.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

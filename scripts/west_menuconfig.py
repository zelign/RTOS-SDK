#!/usr/bin/env python3
"""`west menuconfig`: edit the SDK configuration with the kconfiglib UI.

The command behaves like `make menuconfig`:

* it opens the top-level ``Kconfig`` in the curses interface;
* an existing ``.west/menuconfig.config`` is loaded when present;
* otherwise the defconfig selected by `west config` is used as the seed;
* the resulting ``.config`` is saved and becomes the source for `west build`.

The saved file is a complete configuration, so `west build` no longer needs
the original defconfig after menuconfig has run.
"""

from __future__ import annotations

import os
import subprocess
import sys
from pathlib import Path

SDK_DIR = Path(__file__).resolve().parent.parent
STATE_PATH = SDK_DIR / ".west" / "config"
CONFIG_PATH = SDK_DIR / ".west" / "menuconfig.config"
KEYS = ("arch", "board", "kernel", "product", "soc")


def read_state() -> dict[str, str]:
    values: dict[str, str] = {}
    if not STATE_PATH.exists():
        return values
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
            values[key.strip()] = value.strip()
    return values


def read_config(path: Path) -> dict[str, str]:
    values: dict[str, str] = {}
    if not path.exists():
        return values
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if line.startswith("CONFIG_") and "=" in line:
            key, value = line.split("=", 1)
            values[key] = value.strip().strip('"')
    return values


def merge_fragments(paths: list[Path], out: Path) -> None:
    """Merge Kconfig fragments, later files overriding earlier ones."""
    values: dict[str, str] = {}
    order: list[str] = []
    for path in paths:
        if not path.exists():
            continue
        for line in path.read_text(encoding="utf-8").splitlines():
            line = line.strip()
            if line.startswith("CONFIG_") and "=" in line:
                key = line.split("=", 1)[0]
            elif line.startswith("# CONFIG_") and line.endswith("is not set"):
                key = line[2:].split(" ", 1)[0]
            else:
                continue
            if key not in values:
                order.append(key)
            values[key] = line
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text("\n".join(values[k] for k in order) + "\n",
                   encoding="utf-8")


def seed_config(state: dict[str, str]) -> None:
    """Create .west/menuconfig.config from the selected defconfig."""
    defconfig = state.get("defconfig")
    saved = state.get("config")
    if saved and Path(saved).exists() and Path(saved) == CONFIG_PATH:
        menuconfig_stamp = CONFIG_PATH.stat().st_mtime
        defconfig_path = SDK_DIR / "boards" / "configs" / defconfig \
            if defconfig else None
        if defconfig_path is None or not defconfig_path.exists() or \
                defconfig_path.stat().st_mtime <= menuconfig_stamp:
            return
    if not defconfig:
        if CONFIG_PATH.exists():
            return
        raise SystemExit(
            "no saved configuration; run `west config` or seed "
            ".west/menuconfig.config first")
    path = SDK_DIR / "boards" / "configs" / defconfig
    if not path.exists():
        raise SystemExit(f"saved defconfig not found: {defconfig}")
    info = defconfig.split("_")
    product = "8051" if info[0] == "8051" else "z100mini"
    fragments = [SDK_DIR / "products" / product / "prj.cfg", path]
    merge_fragments(fragments, CONFIG_PATH)


def write_state(config: Path) -> None:
    values = read_config(config)
    identity = {
        "arch": values.get("CONFIG_ARCH_ID", ""),
        "board": values.get("CONFIG_BOARD", ""),
        "kernel": values.get("CONFIG_KERNEL_ID", ""),
        "product": values.get("CONFIG_PRODUCT", ""),
        "soc": values.get("CONFIG_SOC", ""),
    }
    lines = [
        "[manifest]",
        "path = .",
        "file = west.yml",
        "",
        "[build]",
        f"config = {config}",
    ]
    for key in KEYS:
        lines.append(f"{key} = {identity.get(key, '')}")
    STATE_PATH.parent.mkdir(exist_ok=True)
    STATE_PATH.write_text("\n".join(lines) + "\n", encoding="utf-8")


def main() -> int:
    if len(sys.argv) > 1:
        print("west menuconfig takes no options; run `west config` to "
              "select a defconfig first.", file=sys.stderr)
        return 2
    if not sys.stdin.isatty():
        print("west menuconfig needs an interactive terminal.", file=sys.stderr)
        return 2

    state = read_state()
    seed_config(state)
    mtime = CONFIG_PATH.stat().st_mtime if CONFIG_PATH.exists() else None

    env = os.environ.copy()
    env["KCONFIG_CONFIG"] = str(CONFIG_PATH)
    env.setdefault("MENUCONFIG_COLOR", "mono")
    cmd = [sys.executable, str(SDK_DIR / "scripts" / "menuconfig.py"),
           str(SDK_DIR / "Kconfig")]
    ret = subprocess.call(cmd, cwd=SDK_DIR, env=env)
    if ret != 0:
        return ret
    if not CONFIG_PATH.exists():
        print("no configuration saved", file=sys.stderr)
        return 1

    saved = CONFIG_PATH.stat().st_mtime
    if mtime is not None and saved == mtime:
        print("configuration unchanged")
    write_state(CONFIG_PATH)
    values = read_config(CONFIG_PATH)
    symbols = {
        "arch": "CONFIG_ARCH_ID",
        "board": "CONFIG_BOARD",
        "kernel": "CONFIG_KERNEL_ID",
        "product": "CONFIG_PRODUCT",
        "soc": "CONFIG_SOC",
    }
    print(f"Saved {CONFIG_PATH}")
    for key in KEYS:
        print(f"  {key:8s}: {values.get(symbols[key], '-')}")
    print("\nRun `west build` to build this configuration.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

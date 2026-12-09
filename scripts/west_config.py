#!/usr/bin/env python3
"""Single-level configuration selector used by the SDK `west config` wrapper.

Only the defconfig files in boards/configs/ are offered.  Selecting an entry
runs the normal `make <name>_defconfig` pipeline (Kconfig -> autoconfig.h/
autoconfig.cmake -> CMake/Ninja) so the selection and the build can never
diverge.
"""

from __future__ import annotations

import argparse
import os
import subprocess
import sys
from pathlib import Path

SDK_DIR = Path(__file__).resolve().parent.parent
CONFIG_DIR = SDK_DIR / "boards" / "configs"
STATE_FILE = SDK_DIR / ".west" / "config"
SELECTION_KEY = "build.defconfig"


def defconfigs() -> list[str]:
    return [p.name for p in sorted(CONFIG_DIR.glob("*_defconfig"))]


def read_saved() -> str | None:
    if not STATE_FILE.exists():
        return None
    section = None
    for line in STATE_FILE.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#") or line.startswith(";"):
            continue
        if line.startswith("[") and line.endswith("]"):
            section = line[1:-1].strip()
            continue
        if section == "build" and "=" in line:
            key, value = line.split("=", 1)
            if key.strip() == "defconfig":
                return value.strip()
    return None


def save_selection(name: str) -> None:
    STATE_FILE.parent.mkdir(parents=True, exist_ok=True)
    lines: list[str] = []
    if STATE_FILE.exists():
        lines = STATE_FILE.read_text(encoding="utf-8").splitlines()
    out: list[str] = []
    found_section = False
    replaced = False
    for line in lines:
        stripped = line.strip()
        if stripped.startswith("[") and stripped.endswith("]"):
            found_section = stripped == "[build]"
            out.append(line)
            continue
        if found_section and stripped.startswith("defconfig"):
            out.append(f"defconfig = {name}")
            replaced = True
        else:
            out.append(line)
    if not found_section:
        out.extend(["", "[build]", f"defconfig = {name}"])
    elif not replaced:
        insert_at = out.index("[build]") + 1
        out.insert(insert_at, f"defconfig = {name}")
    STATE_FILE.write_text("\n".join(out).rstrip() + "\n", encoding="utf-8")


def run_build(name: str, no_build: bool) -> int:
    cmd = [sys.executable, str(SDK_DIR / "scripts" / "sdk_build.py"),
           "--defconfig", name]
    if no_build:
        cmd.append("--no-build")
    print(f"\n[west config] selected {name}")
    print("[west config] " + " ".join(cmd) + "\n")
    return subprocess.call(cmd)


def interactive_curses(items: list[str], saved: str | None) -> str | None:
    import curses

    def _menu(stdscr):
        curses.curs_set(0)
        curses.use_default_colors()
        stdscr.keypad(True)
        idx = 0
        if saved in items:
            idx = items.index(saved)
        while True:
            stdscr.erase()
            height, width = stdscr.getmaxyx()
            title = "RTOS-SDK configuration (single level)"
            stdscr.addnstr(0, 0, title, width - 1, curses.A_BOLD)
            hint = "Up/Down move   Enter select+build   Q/Esc quit"
            stdscr.addnstr(1, 0, hint, width - 1, curses.A_DIM)
            start = max(0, idx - (height - 5) + 1)
            for row, name in enumerate(items[start:start + height - 4]):
                y = row + 3
                attr = curses.A_REVERSE if start + row == idx else curses.A_NORMAL
                marker = "*" if name == saved else " "
                stdscr.addnstr(y, 0, f"{marker} {name}", width - 1, attr)
            key = stdscr.getch()
            if key in (curses.KEY_UP, ord("k")):
                idx = (idx - 1) % len(items)
            elif key in (curses.KEY_DOWN, ord("j")):
                idx = (idx + 1) % len(items)
            elif key in (10, 13, curses.KEY_ENTER):
                return items[idx]
            elif key in (27, ord("q"), ord("Q")):
                return None

    return curses.wrapper(_menu)


def interactive_plain(items: list[str], saved: str | None) -> str | None:
    print("RTOS-SDK configuration (single level)")
    for i, name in enumerate(items, 1):
        marker = "*" if name == saved else " "
        print(f"  {marker} {i:2d}) {name}")
    print("  q) quit")
    while True:
        try:
            choice = input("Select configuration: ").strip()
        except EOFError:
            return None
        if choice.lower() in ("q", "quit", "exit"):
            return None
        if choice.isdigit() and 1 <= int(choice) <= len(items):
            return items[int(choice) - 1]


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--list", "-l", action="store_true")
    parser.add_argument("--config", "-c", help="select a defconfig directly")
    parser.add_argument("--no-build", action="store_true")
    parser.add_argument("--plain", action="store_true",
                        help="force the numbered (non-curses) UI")
    args = parser.parse_args()

    items = defconfigs()
    if not items:
        print("no *_defconfig files found in boards/configs", file=sys.stderr)
        return 1

    saved = read_saved()
    if args.list:
        for name in items:
            marker = "*" if name == saved else " "
            print(f"{marker} {name}")
        if saved:
            print(f"\nsaved: {saved}")
        return 0

    if args.config:
        selected = args.config
        if not selected.endswith("_defconfig"):
            selected += "_defconfig"
        if selected not in items:
            print(f"unknown config: {selected}", file=sys.stderr)
            return 2
    elif sys.stdin.isatty() and not args.plain:
        selected = interactive_curses(items, saved)
    elif sys.stdin.isatty():
        selected = interactive_plain(items, saved)
    else:
        print("stdin is not a terminal; use --config <name> or --list",
              file=sys.stderr)
        return 2

    if not selected:
        print("no configuration selected")
        return 1

    save_selection(selected)
    return run_build(selected, args.no_build)


if __name__ == "__main__":
    raise SystemExit(main())

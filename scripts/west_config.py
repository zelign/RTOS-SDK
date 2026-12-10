#!/usr/bin/env python3
"""`west config`: single-level build-configuration selector.

Each option is a `*_defconfig` file name.  The option's arch, board, kernel,
product and soc parameters are shown in the detail pane and saved to
`.west/config`; `west build` consumes that record.  There are no submenus and
no command-line options.
"""

from __future__ import annotations

import curses
import sys
from pathlib import Path

from config_index import load_index
from sdk_build import CONFIG_DIR, SDK_DIR

STATE_PATH = SDK_DIR / ".west" / "config"
KEYS = ("arch", "board", "kernel", "product", "soc")


def read_saved() -> str | None:
    if not STATE_PATH.exists():
        return None
    section = None
    for line in STATE_PATH.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        if line.startswith("[") and line.endswith("]"):
            section = line[1:-1]
            continue
        if section == "build" and "=" in line:
            key, value = line.split("=", 1)
            if key.strip() == "defconfig":
                return value.strip()
    return None


def save_selection(entry: dict[str, str]) -> None:
    STATE_PATH.parent.mkdir(exist_ok=True)
    lines = [
        "[manifest]",
        "path = .",
        "file = west.yml",
        "",
        "[build]",
        f"defconfig = {entry['defconfig']}",
    ]
    for key in KEYS:
        lines.append(f"{key} = {entry.get(key, '')}")
    STATE_PATH.write_text("\n".join(lines) + "\n", encoding="utf-8")


def _menu(stdscr, items: list[str], index: dict[str, dict[str, str]],
          saved: str | None) -> str | None:
    curses.curs_set(0)
    curses.start_color()
    curses.use_default_colors()
    curses.init_pair(1, curses.COLOR_CYAN, -1)
    curses.init_pair(2, curses.COLOR_YELLOW, -1)
    curses.init_pair(3, curses.COLOR_BLACK, curses.COLOR_CYAN)
    stdscr.keypad(True)

    selected = items.index(saved) if saved in items else 0
    while True:
        stdscr.erase()
        height, width = stdscr.getmaxyx()
        stdscr.addnstr(0, 0, " RTOS-SDK configuration (single level) ",
                       width - 1, curses.A_BOLD | curses.color_pair(1))
        stdscr.addnstr(1, 0,
                       " Every entry is one *_defconfig / one build configuration ",
                       width - 1, curses.A_DIM)
        list_width = max(42, width * 3 // 5)
        visible = max(1, height - 6)
        start = max(0, selected - visible + 1)
        for row, name in enumerate(items[start:start + visible]):
            y = 3 + row
            marker = "*" if name == saved else " "
            attr = curses.color_pair(3) if start + row == selected else curses.A_NORMAL
            stdscr.addnstr(y, 0, f"{marker} {name}", list_width - 1, attr)
        if width > list_width + 4:
            entry = index.get(items[selected], {})
            stdscr.addnstr(3, list_width + 2,
                           items[selected], width - list_width - 3,
                           curses.A_BOLD | curses.color_pair(2))
            for i, key in enumerate(KEYS, 1):
                stdscr.addnstr(3 + i, list_width + 2,
                               f"{key:8s}: {entry.get(key, '-')}",
                               width - list_width - 3, curses.A_NORMAL)
        stdscr.addnstr(height - 2, 0,
                       " Up/Down select   Enter save   Q/Esc quit ",
                       width - 1, curses.A_REVERSE)
        key = stdscr.getch()
        if key in (curses.KEY_UP, ord("k")):
            selected = (selected - 1) % len(items)
        elif key in (curses.KEY_DOWN, ord("j")):
            selected = (selected + 1) % len(items)
        elif key in (10, 13, curses.KEY_ENTER):
            return items[selected]
        elif key in (27, ord("q"), ord("Q")):
            return None


def main() -> int:
    if len(sys.argv) > 1:
        print("west config takes no options; select an entry in the UI.",
              file=sys.stderr)
        return 2
    if not sys.stdin.isatty():
        print("west config needs an interactive terminal.", file=sys.stderr)
        return 2

    index = load_index()
    items = sorted(index.keys())
    if not items:
        print("no *_defconfig files found", file=sys.stderr)
        return 1

    saved = read_saved()
    selected = curses.wrapper(_menu, items, index, saved)
    if not selected:
        print("no configuration selected")
        return 1
    entry = index[selected]
    save_selection(entry)
    print(f"Selected {selected}")
    for key in KEYS:
        print(f"  {key:8s}: {entry.get(key, '-')}")
    print("\nRun `west build` to build this configuration.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

#!/usr/bin/env python3
"""`west config`: single-level build-configuration selector.

Each option is a `*_defconfig` file name.  The option's arch, board, kernel,
product and soc parameters are shown in the detail pane and saved to
`.west/config`; `west build` consumes that record.  There are no submenus and
no command-line options.

The curses presentation deliberately uses the same box-drawing frame style as
`make menuconfig` (outer frame, titled sub-windows and a key-help line).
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


def _put(win, y: int, x: int, text: str, attr: int = 0) -> None:
    height, width = win.getmaxyx()
    if y < 0 or y >= height or x < 0 or x >= width:
        return
    try:
        win.addnstr(y, x, text, max(0, width - x - 1), attr)
    except curses.error:
        pass


def _putc(win, y: int, x: int, ch, attr: int = 0) -> None:
    height, width = win.getmaxyx()
    if y < 0 or y >= height or x < 0 or x >= width:
        return
    try:
        win.addch(y, x, ch, attr)
    except curses.error:
        pass


def draw_frame(win, y0: int, x0: int, y1: int, x1: int, title: str = "",
               attr: int = 0) -> None:
    """Draw a menuconfig-style single-line frame with a title."""
    if x1 - x0 < 3 or y1 - y0 < 2:
        return
    for x in range(x0 + 1, x1):
        _putc(win, y0, x, curses.ACS_HLINE, attr)
        _putc(win, y1, x, curses.ACS_HLINE, attr)
    for y in range(y0 + 1, y1):
        _putc(win, y, x0, curses.ACS_VLINE, attr)
        _putc(win, y, x1, curses.ACS_VLINE, attr)
    _putc(win, y0, x0, curses.ACS_ULCORNER, attr)
    _putc(win, y0, x1, curses.ACS_URCORNER, attr)
    _putc(win, y1, x0, curses.ACS_LLCORNER, attr)
    _putc(win, y1, x1, curses.ACS_LRCORNER, attr)
    if title and x1 - x0 > 6:
        label = f" {title} "
        _put(win, y0, x0 + 3, label[: x1 - x0 - 4], attr)


def _menu(stdscr, items: list[str], index: dict[str, dict[str, str]],
          saved: str | None) -> str | None:
    curses.curs_set(0)
    try:
        curses.start_color()
        curses.use_default_colors()
        curses.init_pair(1, curses.COLOR_CYAN, -1)
        curses.init_pair(2, curses.COLOR_YELLOW, -1)
        curses.init_pair(3, curses.COLOR_BLACK, curses.COLOR_CYAN)
    except curses.error:
        pass
    stdscr.keypad(True)

    selected = items.index(saved) if saved in items else 0
    while True:
        stdscr.erase()
        height, width = stdscr.getmaxyx()
        outer = curses.A_NORMAL
        title_attr = curses.A_BOLD | curses.color_pair(1)
        detail_attr = curses.A_BOLD | curses.color_pair(2)
        selected_attr = curses.color_pair(3)

        draw_frame(stdscr, 0, 0, height - 1, width - 1,
                   "RTOS-SDK Configuration (single level)", title_attr)
        _put(stdscr, 1, 2,
             " Every entry is one *_defconfig / one build configuration ",
             curses.A_DIM)

        list_width = max(44, width * 3 // 5)
        if list_width > width - 26:
            list_width = max(36, width - 26)
        show_details = width > list_width + 24
        top = 2
        bottom = height - 3
        if bottom - top < 4:
            bottom = height - 2
        draw_frame(stdscr, top, 1, bottom, list_width, "Build configurations",
                   outer)
        if show_details:
            draw_frame(stdscr, top, list_width + 1, bottom, width - 2,
                       "Configuration parameters", outer)

        visible = max(1, bottom - top - 2)
        start = max(0, selected - visible + 1)
        for row, name in enumerate(items[start:start + visible]):
            y = top + 1 + row
            marker = "*" if name == saved else " "
            attr = selected_attr if start + row == selected else curses.A_NORMAL
            _put(stdscr, y, 3, f"{marker} {name}", attr)
            if start + row == selected:
                _put(stdscr, y, 3,
                     f"{marker} {name}".ljust(max(0, list_width - 4)), attr)

        if show_details:
            entry = index.get(items[selected], {})
            dx = list_width + 3
            dw = width - dx - 3
            _put(stdscr, top + 1, dx, items[selected], detail_attr)
            for i, key in enumerate(KEYS, 2):
                _put(stdscr, top + i, dx, f"{key:8s}: {entry.get(key, '-')}",
                     curses.A_NORMAL)
                _put(stdscr, top + i, dx,
                     f"{key:8s}: {entry.get(key, '-')}".ljust(dw),
                     curses.A_NORMAL)

        _put(stdscr, height - 2, 2,
             " Up/Down select   Enter save   Q/Esc quit ",
             curses.A_REVERSE)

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

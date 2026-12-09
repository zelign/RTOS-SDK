#!/usr/bin/env python3
"""Translate a Kconfig .config file into a CMake include file.

Kconfiglib already emits autoconfig.h; CMake needs the same values as CMake
variables so that add_subdirectory()/target_sources() can be gated by
CONFIG_* without duplicating the configuration logic.
"""

from __future__ import annotations

import argparse
import re
from pathlib import Path

_ASSIGN = re.compile(r"^CONFIG_([A-Za-z0-9_]+)=(.*)$")
_UNSET = re.compile(r"^# CONFIG_([A-Za-z0-9_]+) is not set$")


def cmake_value(raw: str) -> str:
    raw = raw.strip()
    if raw in ("y", "m"):
        return "ON"
    if raw == "n":
        return "OFF"
    if raw.startswith('"') and raw.endswith('"'):
        inner = raw[1:-1]
        inner = inner.replace("\\", "\\\\").replace('"', '\\"')
        return f'"{inner}"'
    return raw


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("config")
    parser.add_argument("output")
    args = parser.parse_args()

    config = Path(args.config)
    out = Path(args.output)
    lines = [
        "# Generated from .config by scripts/gen_autoconfig_cmake.py",
        "# Do not edit.",
        "",
    ]

    seen: set[str] = set()
    for line in config.read_text(encoding="utf-8").splitlines():
        m = _ASSIGN.match(line)
        if m:
            name, raw = m.group(1), m.group(2)
            seen.add(name)
            lines.append(f"set(CONFIG_{name} {cmake_value(raw)})")
            continue
        m = _UNSET.match(line)
        if m:
            seen.add(m.group(1))
            lines.append(f"set(CONFIG_{m.group(1)} OFF)")

    lines.append("")
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text("\n".join(lines), encoding="utf-8")
    print(f"Generated {out} ({len(seen)} symbols)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

#!/usr/bin/env python3
"""Index of buildable defconfigs and their identifying parameters.

Each entry is the single-level option offered by `west config`:
  {defconfig, arch, board, kernel, product, soc}
The index is generated from Kconfig and the defconfig/prj.cfg fragments.
"""

from __future__ import annotations

import contextlib
import io
import json
from pathlib import Path

import kconfiglib

from sdk_build import (CONFIG_DIR, SDK_DIR, build_identity, merge_configs,
                       parse_defconfig)

INDEX_PATH = CONFIG_DIR / "config_index.json"


def _sources() -> list[Path]:
    paths = list(SDK_DIR.rglob("Kconfig"))
    paths += list(CONFIG_DIR.glob("*_defconfig"))
    paths += list((SDK_DIR / "products").glob("*/prj.cfg"))
    return [p for p in paths if p.exists()]


def _is_stale() -> bool:
    if not INDEX_PATH.exists():
        return True
    stamp = INDEX_PATH.stat().st_mtime
    return any(p.stat().st_mtime > stamp for p in _sources())


def _compute() -> dict[str, dict[str, str]]:
    entries: dict[str, dict[str, str]] = {}
    merged = SDK_DIR / "output" / ".config-index.cfg"
    merged.parent.mkdir(parents=True, exist_ok=True)
    try:
        for defconfig in sorted(CONFIG_DIR.glob("*_defconfig")):
            info = parse_defconfig(defconfig.name)
            prj = SDK_DIR / "products" / info["product"] / "prj.cfg"
            merge_configs([prj, defconfig], merged)
            with contextlib.redirect_stderr(io.StringIO()):
                kconf = kconfiglib.Kconfig(str(SDK_DIR / "Kconfig"))
                kconf.load_config(str(merged))
            values: dict[str, str] = {}
            for name in ("ARCH_ID", "BOARD", "KERNEL_ID", "SOC", "PRODUCT",
                         "FREERTOS", "UCOSII", "UCOSIII", "RT_THREAD",
                         "KERNEL_NONE"):
                sym = kconf.syms.get(name)
                if sym:
                    values[f"CONFIG_{name}"] = sym.str_value
            ident = build_identity(values, info)
            entries[defconfig.name] = {
                "defconfig": defconfig.name,
                "arch": ident["arch"],
                "board": ident["board"],
                "kernel": ident["kernel"],
                "product": ident["product"],
                "soc": ident["soc"],
            }
    finally:
        merged.unlink(missing_ok=True)
    return entries


def load_index(force: bool = False) -> dict[str, dict[str, str]]:
    if not force and not _is_stale():
        return json.loads(INDEX_PATH.read_text(encoding="utf-8"))
    entries = _compute()
    INDEX_PATH.write_text(json.dumps(entries, indent=2) + "\n",
                          encoding="utf-8")
    return entries


if __name__ == "__main__":
    print(json.dumps(load_index(force=True), indent=2))

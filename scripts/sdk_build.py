#!/usr/bin/env python3
"""SDK build driver.

The public entry point is still ``make <name>_defconfig``.  Both that Makefile
target and the ``west config`` wrapper call this script.

A defconfig name has the historic layout:

    <arch>_<board>_<chip>_<product>_defconfig

for example:

    arm_stm32_f103z100mini_z100mini_defconfig

The script merges products/<product>/prj.cfg followed by the selected
boards/configs/<name>_defconfig, runs Kconfiglib, emits autoconfig.h plus
autoconfig.cmake, and then configures and builds with CMake/Ninja.
"""

from __future__ import annotations

import argparse
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

SDK_DIR = Path(__file__).resolve().parent.parent
CONFIG_DIR = SDK_DIR / "boards" / "configs"
OUTPUT_DIR = SDK_DIR / "output"


def parse_defconfig(name: str) -> dict[str, str]:
    if not name.endswith("_defconfig"):
        raise SystemExit(f"invalid defconfig name: {name}")
    stem = name[: -len("_defconfig")]
    parts = stem.split("_")
    if len(parts) < 4:
        raise SystemExit(
            f"defconfig must be <arch>_<board>_<chip>_<product>_defconfig: {name}"
        )
    arch, board, chip, product = parts[0], parts[1], parts[2], parts[-1]
    return {
        "name": name,
        "platform": stem,
        "arch": arch,
        "board": board,
        "chip": chip,
        "product": product,
    }


def run(cmd: list[str], env: dict[str, str] | None = None,
        cwd: Path | None = None) -> None:
    print("+", " ".join(cmd), flush=True)
    subprocess.run(cmd, env=env, cwd=cwd, check=True)


def merge_configs(paths: list[Path], out: Path) -> None:
    """Merge Kconfig fragments, keeping the last assignment for each symbol.

    This avoids kconfiglib's fatal "set more than once" warning when a product
    default and a defconfig both set the same prompt symbol.
    """
    values: dict[str, str] = {}
    order: list[str] = []
    for path in paths:
        if not path.exists():
            continue
        for line in path.read_text(encoding="utf-8").splitlines():
            line = line.strip()
            if not line:
                continue
            if line.startswith("CONFIG_") and "=" in line:
                key = line.split("=", 1)[0]
            elif line.startswith("# CONFIG_") and line.endswith("is not set"):
                key = line[len("# "):].split(" ")[0]
            else:
                continue
            if key not in values:
                order.append(key)
            values[key] = line
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text("\n".join(values[k] for k in order) + "\n",
                   encoding="utf-8")


def read_config(path: Path) -> dict[str, str]:
    values: dict[str, str] = {}
    if not path.exists():
        return values
    for line in path.read_text(encoding="utf-8").splitlines():
        m = re.match(r"^CONFIG_([A-Za-z0-9_]+)=(.*)$", line)
        if m:
            values[m.group(1)] = m.group(2).strip().strip('"')
    return values


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--defconfig", help="name of the *_defconfig file")
    parser.add_argument("--list", action="store_true",
                        help="list available defconfigs")
    parser.add_argument("--no-build", action="store_true",
                        help="configure only")
    parser.add_argument("--configure-only", action="store_true",
                        help="alias for --no-build")
    parser.add_argument("--build-only", action="store_true",
                        help="skip Kconfig/CMake configuration")
    parser.add_argument("--clean", action="store_true",
                        help="remove the build directory first")
    parser.add_argument("--verbose", action="store_true")
    args = parser.parse_args()

    if args.list:
        for path in sorted(CONFIG_DIR.glob("*_defconfig")):
            print(path.name)
        return 0

    if not args.defconfig:
        parser.error("--defconfig is required (or use --list)")

    info = parse_defconfig(args.defconfig)
    name = info["name"]
    defconfig = CONFIG_DIR / name
    if not defconfig.exists():
        raise SystemExit(f"defconfig not found: {defconfig}")

    product_dir = SDK_DIR / "products" / info["product"]
    if not product_dir.is_dir():
        raise SystemExit(f"product not found: {product_dir}")
    prj_cfg = product_dir / "prj.cfg"

    build_dir = OUTPUT_DIR / info["platform"]
    config_out = build_dir / "config"
    autoconfig_h = config_out / "autoconfig.h"
    autoconfig_cmake = config_out / "autoconfig.cmake"
    dot_config = config_out / ".config"
    source_txt = config_out / "source.txt"

    if args.clean and build_dir.exists():
        print(f"Removing {build_dir}")
        shutil.rmtree(build_dir)
    config_out.mkdir(parents=True, exist_ok=True)

    if not args.build_only:
        # Always regenerate from a clean merged configuration.
        dot_config.write_text("", encoding="utf-8")
        configs_in = [str(defconfig)]
        if prj_cfg.exists():
            configs_in.insert(0, str(prj_cfg))

        merged_cfg = config_out / "merged.cfg"
        merge_configs([Path(p) for p in configs_in], merged_cfg)
        run([
            sys.executable, str(SDK_DIR / "scripts" / "kconfig.py"),
            str(SDK_DIR / "Kconfig"),
            str(dot_config),
            str(autoconfig_h),
            str(source_txt),
            str(merged_cfg),
        ])
        run([
            sys.executable, str(SDK_DIR / "scripts" /
                                 "gen_autoconfig_cmake.py"),
            str(dot_config), str(autoconfig_cmake),
        ])

        values = read_config(dot_config)
        compiler = values.get("CONFIG_COMPILER", "arm-none-eabi")

        env = os.environ.copy()
        env.update({
            "SDK_DIR": str(SDK_DIR),
            "ARCH": info["arch"],
            "BOARD": info["board"],
            "CHIP": info["chip"],
            "PRODUCT": info["product"],
            "COMPILER": compiler,
            "AUTO_CONFIG": str(config_out),
        })

        cmake_cmd = [
            "cmake", "-G", "Ninja",
            f"-DPRODUCT={info['product']}",
            f"-DARCH={info['arch']}",
            f"-DBOARD={info['board']}",
            f"-DCHIP={info['chip']}",
            f"-DCOMPILER={compiler}",
            f"-DAUTO_CONFIG={config_out}",
            f"-DSDK_DIR={SDK_DIR}",
            "-S", str(product_dir),
            "-B", str(build_dir),
        ]
        if args.verbose:
            cmake_cmd.append("-DCMAKE_VERBOSE_MAKEFILE=ON")
        run(cmake_cmd, env=env)

    if not args.no_build:
        env = os.environ.copy()
        env.update({
            "SDK_DIR": str(SDK_DIR),
            "ARCH": info["arch"],
            "BOARD": info["board"],
            "CHIP": info["chip"],
            "PRODUCT": info["product"],
            "AUTO_CONFIG": str(config_out),
        })
        run(["cmake", "--build", str(build_dir)], env=env)

    print(f"Build directory: {build_dir}")
    for artifact in ("z100mini.hex", "z100mini.bin", "z100mini.elf"):
        p = build_dir / artifact
        if p.exists():
            print(f"Artifact: {p}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

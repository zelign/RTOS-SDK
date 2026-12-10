#!/usr/bin/env python3
"""SDK configuration/build driver.

Modes:
  --defconfig NAME   merge product defaults + boards/configs/NAME, run Kconfig
  --config PATH      build a .config produced by `west config` (menuconfig)

Build artifacts go to output/{arch}-{board}-{kernel}-{soc}/ by default.
Both `west build` and the validation matrix use this script.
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
    if len(parts) != 4:
        raise SystemExit(
            f"defconfig must be <arch>_<board>_<soc>_<kernel>_defconfig: {name}"
        )
    arch, board, soc, kernel = parts
    return {
        "name": name,
        "platform": stem,
        "arch": arch,
        "board": board,
        "soc": soc,
        "kernel": kernel,
        "product": "8051" if arch == "8051" else "z100mini",
    }


def run(cmd: list[str], env: dict[str, str] | None = None,
        cwd: Path | None = None) -> None:
    print("+", " ".join(cmd), flush=True)
    subprocess.run(cmd, env=env, cwd=cwd, check=True)


def merge_configs(paths: list[Path], out: Path) -> None:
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
            values["CONFIG_" + m.group(1)] = m.group(2).strip().strip('"')
    return values


def generate_config(temp: Path, defconfig: Path | None, config: Path | None,
                    prj_cfg: Path | None) -> None:
    temp.mkdir(parents=True, exist_ok=True)
    dot_config = temp / ".config"
    if defconfig is not None:
        merged = temp / "merged.cfg"
        configs = ([prj_cfg] if prj_cfg else []) + [defconfig]
        merge_configs([p for p in configs if p], merged)
        dot_config.write_text("", encoding="utf-8")
        run([
            sys.executable, str(SDK_DIR / "scripts" / "kconfig.py"),
            str(SDK_DIR / "Kconfig"),
            str(dot_config),
            str(temp / "autoconfig.h"),
            str(temp / "source.txt"),
            str(merged),
        ])
    else:
        if config is None:
            raise SystemExit("either defconfig or config is required")
        shutil.copyfile(config, dot_config)
    run([
        sys.executable, str(SDK_DIR / "scripts" / "gen_autoconfig.py"),
        str(dot_config), str(temp / "autoconfig.h"),
        str(temp / "autoconfig.cmake"),
    ])


def build_identity(values: dict[str, str], info: dict[str, str]) -> dict[str, str]:
    arch = values.get("CONFIG_ARCH_ID") or info.get("arch", "arm")
    board = values.get("CONFIG_BOARD") or info.get("board", "unknown")
    kernel = values.get("CONFIG_KERNEL_ID")
    if not kernel:
        if values.get("CONFIG_FREERTOS") == "y":
            kernel = "freertos"
        elif values.get("CONFIG_UCOSII") == "y":
            kernel = "ucos2"
        elif values.get("CONFIG_UCOSIII") == "y":
            kernel = "ucos3"
        elif values.get("CONFIG_RT_THREAD") == "y":
            kernel = "rtthread"
        else:
            kernel = info.get("kernel", "none")
    soc = values.get("CONFIG_SOC") or info.get("soc", "unknown")
    product = values.get("CONFIG_PRODUCT") or info.get("product", "z100mini")
    compiler = values.get("CONFIG_COMPILER") or "arm-none-eabi"
    return {
        "arch": arch,
        "board": board,
        "kernel": kernel,
        "soc": soc,
        "product": product,
        "compiler": compiler,
        "build_name": f"{arch}-{board}-{kernel}-{soc}",
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--defconfig", help="name of the *_defconfig file")
    parser.add_argument("--config", help="existing .config produced by west config")
    parser.add_argument("--build-dir", help="override the output build directory")
    parser.add_argument("--list", action="store_true", help="list defconfigs")
    parser.add_argument("--no-build", action="store_true", help="configure only")
    parser.add_argument("--configure-only", action="store_true",
                        help="alias for --no-build")
    parser.add_argument("--clean", action="store_true",
                        help="remove the build directory first")
    parser.add_argument("--verbose", action="store_true")
    args = parser.parse_args()

    if args.list:
        for path in sorted(CONFIG_DIR.glob("*_defconfig")):
            print(path.name)
        return 0

    if not args.defconfig and not args.config:
        parser.error("--defconfig or --config is required")

    info: dict[str, str] = {}
    defconfig = None
    prj_cfg = None
    if args.defconfig:
        info = parse_defconfig(args.defconfig)
        defconfig = CONFIG_DIR / args.defconfig
        if not defconfig.exists():
            raise SystemExit(f"defconfig not found: {defconfig}")
        prj_cfg = SDK_DIR / "products" / info["product"] / "prj.cfg"
    else:
        info = {"product": "z100mini", "arch": "arm",
                "board": "f103z100mini", "soc": "stm32f1", "kernel": "none"}

    work = OUTPUT_DIR / ".sdk-config-tmp"
    if work.exists():
        shutil.rmtree(work)
    try:
        generate_config(work, defconfig, Path(args.config) if args.config else None,
                        prj_cfg)
        values = read_config(work / ".config")
        ident = build_identity(values, info)
        build_dir = (Path(args.build_dir).resolve() if args.build_dir else
                     OUTPUT_DIR / ident["build_name"])
        if args.clean and build_dir.exists():
            shutil.rmtree(build_dir)
        config_out = build_dir / "config"
        config_out.parent.mkdir(parents=True, exist_ok=True)
        shutil.copytree(work, config_out, dirs_exist_ok=True)
    finally:
        if work.exists():
            shutil.rmtree(work)

    product_dir = SDK_DIR / "products" / ident["product"]
    if not product_dir.is_dir():
        raise SystemExit(f"product not found: {product_dir}")

    env = os.environ.copy()
    env.update({
        "SDK_DIR": str(SDK_DIR),
        "ARCH": ident["arch"],
        "BOARD": "stm32" if ident["arch"] == "arm" else "c51",
        "CHIP": ident["board"],
        "PRODUCT": ident["product"],
        "COMPILER": ident["compiler"],
        "AUTO_CONFIG": str(config_out),
    })

    if ident["arch"] == "8051":
        cmake_cmd = [
            "cmake", "-G", "Ninja",
            f"-DCHIP={ident['board']}",
            f"-DAUTO_CONFIG={config_out}",
            f"-DSDK_DIR={SDK_DIR}",
            "-S", str(product_dir),
            "-B", str(build_dir),
        ]
    else:
        cmake_cmd = [
            "cmake", "-G", "Ninja",
            f"-DPRODUCT={ident['product']}",
            f"-DARCH={ident['arch']}",
            f"-DBOARD=stm32",
            f"-DCHIP={ident['board']}",
            f"-DCOMPILER={ident['compiler']}",
            f"-DAUTO_CONFIG={config_out}",
            f"-DSDK_DIR={SDK_DIR}",
            "-S", str(product_dir),
            "-B", str(build_dir),
        ]
    if args.verbose:
        cmake_cmd.append("-DCMAKE_VERBOSE_MAKEFILE=ON")
    run(cmake_cmd, env=env)

    if not args.no_build and not args.configure_only:
        run(["cmake", "--build", str(build_dir)], env=env)

    print(f"Build directory: {build_dir}")
    print(f"Build identity: {ident['build_name']}")
    for name in (f"{ident['product']}.hex", "firmware.hex", "demo.hex",
                 f"{ident['product']}.elf", "firmware.ihx"):
        p = build_dir / name
        if p.exists():
            print(f"Artifact: {p}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

#!/usr/bin/env python3
"""Build the SDK validation matrix and record reproducible logs.

No board or supported QEMU model is attached to the development environment,
so validation is build/link validation.  The script records the selected
configuration, command, result, memory usage and the log path for every entry.
"""

from __future__ import annotations

import argparse
import datetime as dt
import os
import re
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path

SDK_DIR = Path(__file__).resolve().parent.parent
OUTPUT = SDK_DIR / "output" / "validation"


@dataclass(frozen=True)
class Case:
    group: str
    config: str


CASES = [
    Case("kernel", "arm_stm32_f103z100mini_z100mini_defconfig"),
    Case("kernel", "arm_stm32_f103z100mini_ucos2_z100mini_defconfig"),
    Case("kernel", "arm_stm32_f103z100mini_ucos3_z100mini_defconfig"),
    Case("kernel", "arm_stm32_f103z100mini_rtthread_z100mini_defconfig"),
    Case("driver", "arm_stm32_f103z100mini_gpio_z100mini_defconfig"),
    Case("driver", "arm_stm32_f103z100mini_uart_z100mini_defconfig"),
    Case("driver", "arm_stm32_f103z100mini_spi_z100mini_defconfig"),
    Case("driver", "arm_stm32_f103z100mini_i2c_z100mini_defconfig"),
    Case("driver", "arm_stm32_f103z100mini_sdio_z100mini_defconfig"),
    Case("driver", "arm_stm32_f103z100mini_nrf24_z100mini_defconfig"),
    Case("driver", "arm_stm32_f103z100mini_lcd_z100mini_defconfig"),
    Case("driver", "arm_stm32_f103z100mini_touch_z100mini_defconfig"),
    Case("driver", "arm_stm32_f103z100mini_rtc_z100mini_defconfig"),
    Case("driver", "arm_stm32_f103z100mini_usbdc_z100mini_defconfig"),
    Case("driver", "arm_stm32_f103z100mini_drivers_z100mini_defconfig"),
    Case("usb", "arm_stm32_f103z100mini_cherryusb_z100mini_defconfig"),
    Case("usb", "arm_stm32_f103z100mini_tinyusb_z100mini_defconfig"),
    Case("filesystem", "arm_stm32_f103z100mini_littlefs_z100mini_defconfig"),
    Case("filesystem", "arm_stm32_f103z100mini_fatfs_z100mini_defconfig"),
    Case("filesystem", "arm_stm32_f103z100mini_filex_z100mini_defconfig"),
    Case("settings", "arm_stm32_f103z100mini_settings_z100mini_defconfig"),
    Case("libc", "arm_stm32_f103z100mini_nanoprintf_z100mini_defconfig"),
    Case("legacy", "arm_stm32_f407zgt6_demo_defconfig"),
]


def tool_version(cmd: list[str]) -> str:
    try:
        return subprocess.check_output(cmd, stderr=subprocess.STDOUT,
                                       text=True).splitlines()[0]
    except Exception as exc:  # noqa: BLE001
        return f"unavailable ({exc})"


def parse_memory(log: str) -> tuple[str, str]:
    flash = "-"
    ram = "-"
    m = re.search(r"FLASH:\s*([0-9]+ B)\s+([0-9.]+ [KMG]B)", log)
    if m:
        flash = f"{m.group(1)} / {m.group(2)}"
    m = re.search(r"RAM:\s*([0-9]+ B|[0-9.]+ [KMG]B)\s+([0-9.]+ [KMG]B)", log)
    if m:
        ram = f"{m.group(1)} / {m.group(2)}"
    return flash, ram


def run_case(case: Case, clean: bool) -> dict[str, str]:
    name = case.config.removesuffix("_defconfig")
    log_path = OUTPUT / f"{name}.log"
    cmd = [sys.executable, str(SDK_DIR / "scripts" / "sdk_build.py"),
           "--defconfig", case.config]
    if clean:
        cmd.append("--clean")
    started = dt.datetime.now()
    proc = subprocess.run(cmd, cwd=SDK_DIR, text=True,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    elapsed = (dt.datetime.now() - started).total_seconds()
    log_path.write_text(proc.stdout, encoding="utf-8")
    flash, ram = parse_memory(proc.stdout)
    artifact = ""
    for suffix in (".elf", ".hex", ".bin"):
        p = OUTPUT.parent / name / f"z100mini{suffix}"
        if not p.exists():
            p = OUTPUT.parent / name / f"demo{suffix}"
        if p.exists():
            artifact = f"{p.name} ({p.stat().st_size} B)"
            break
    return {
        "group": case.group,
        "config": case.config,
        "result": "PASS" if proc.returncode == 0 else "FAIL",
        "seconds": f"{elapsed:.1f}",
        "flash": flash,
        "ram": ram,
        "artifact": artifact or "-",
        "log": str(log_path.relative_to(SDK_DIR)),
    }


def west_check() -> str:
    cmd = [sys.executable, str(SDK_DIR / "scripts" / "west_config.py"),
           "--list"]
    proc = subprocess.run(cmd, cwd=SDK_DIR, text=True,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    (OUTPUT / "west-config-list.log").write_text(proc.stdout,
                                                 encoding="utf-8")
    return "PASS" if proc.returncode == 0 else "FAIL"


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--only", nargs="*", default=None,
                        help="substring filters for config names")
    parser.add_argument("--no-clean", action="store_true")
    args = parser.parse_args()

    OUTPUT.mkdir(parents=True, exist_ok=True)
    cases = CASES
    if args.only:
        cases = [c for c in cases
                 if any(f in c.config or f == c.group for f in args.only)]

    rows = []
    for i, case in enumerate(cases, 1):
        print(f"[{i}/{len(cases)}] {case.config}", flush=True)
        row = run_case(case, not args.no_clean)
        rows.append(row)
        print(f"    {row['result']} flash={row['flash']} ram={row['ram']}",
              flush=True)

    west = west_check()
    lines = [
        "# RTOS-SDK validation summary",
        "",
        f"- Date: {dt.datetime.now().isoformat(timespec='seconds')}",
        f"- Host: `{os.uname().sysname} {os.uname().release}`",
        f"- Compiler: `{tool_version(['arm-none-eabi-gcc', '--version'])}`",
        f"- CMake: `{tool_version(['cmake', '--version'])}`",
        f"- Ninja: `{tool_version(['ninja', '--version'])}`",
        f"- west config listing: **{west}**",
        "",
        "Validation is build/link validation only. No Z100 Mini board and no",
        "compatible STM32F103 QEMU machine were available in this environment.",
        "",
        "| Group | Configuration | Result | Flash | RAM | Artifact | Log |",
        "| --- | --- | --- | --- | --- | --- | --- |",
    ]
    for r in rows:
        lines.append(
            f"| {r['group']} | `{r['config']}` | **{r['result']}** | "
            f"{r['flash']} | {r['ram']} | {r['artifact']} | `{r['log']}` |")
    lines += [
        "",
        "## Build commands",
        "",
        "```sh",
        "make fetch",
        "make <name>_defconfig",
        "west config --config <name>_defconfig",
        "make validate",
        "```",
    ]
    summary = OUTPUT / "summary.md"
    summary.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"\nSummary: {summary}")
    failed = [r for r in rows if r["result"] != "PASS"]
    if failed or west != "PASS":
        print(f"FAILURES: {len(failed)}", file=sys.stderr)
        return 1
    print(f"All {len(rows)} configurations passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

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

from sdk_build import CONFIG_DIR, parse_defconfig

SDK_DIR = Path(__file__).resolve().parent.parent
OUTPUT = SDK_DIR / "output" / "validation"


@dataclass(frozen=True)
class Case:
    config: str
    arch: str
    board: str
    soc: str
    kernel: str

    @property
    def group(self) -> str:
        return "board" if self.kernel == "none" else "kernel"


def discover_cases() -> list[Case]:
    """Build the matrix by parsing every <arch>_<board>_<soc>_<kernel>_defconfig."""
    cases: list[Case] = []
    for path in sorted(CONFIG_DIR.glob("*_defconfig")):
        info = parse_defconfig(path.name)
        cases.append(Case(config=info["name"], arch=info["arch"],
                          board=info["board"], soc=info["soc"],
                          kernel=info["kernel"]))
    if not cases:
        raise SystemExit(f"no *_defconfig files under {CONFIG_DIR}")
    return cases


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


def parse_artifacts(log: str, build_dir: Path) -> list[Path]:
    """Collect artifact paths reported by sdk_build.py (product-name agnostic)."""
    found: list[Path] = []
    for match in re.finditer(r"^Artifact:\s*(.+?)\s*$", log, re.M):
        path = Path(match.group(1))
        if not path.is_absolute():
            path = build_dir / path
        if path.exists() and path not in found:
            found.append(path)
    if not found and build_dir.is_dir():
        for pattern in ("*.hex", "*.ihx", "*.elf", "*.bin"):
            found = sorted(build_dir.glob(pattern))
            if found:
                break
    return found


def run_case(case: Case, clean: bool) -> dict[str, str]:
    name = case.config.removesuffix("_defconfig")
    log_path = OUTPUT / f"{name}.log"
    build_dir = OUTPUT / "builds" / name
    cmd = [sys.executable, str(SDK_DIR / "scripts" / "sdk_build.py"),
           "--defconfig", case.config, "--build-dir", str(build_dir)]
    if clean:
        cmd.append("--clean")
    started = dt.datetime.now()
    proc = subprocess.run(cmd, cwd=SDK_DIR, text=True,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    elapsed = (dt.datetime.now() - started).total_seconds()
    log_path.write_text(proc.stdout, encoding="utf-8")
    flash, ram = parse_memory(proc.stdout)
    artifacts = parse_artifacts(proc.stdout, build_dir)
    artifact = ", ".join(f"{p.name} ({p.stat().st_size} B)" for p in artifacts)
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
    """Verify the menuconfig UI dependencies and the west wrapper."""
    probe = (
        "import kconfiglib, menuconfig; "
        "k = kconfiglib.Kconfig('Kconfig'); "
        "assert k.syms['BOARD'] and k.syms['ARCH_ID']"
    )
    proc = subprocess.run([sys.executable, "-c", probe], cwd=SDK_DIR,
                          text=True, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT)
    wrapper = (SDK_DIR / "scripts" / "west").exists()
    menuconfig = (SDK_DIR / "scripts" / "west_menuconfig.py").exists()
    (OUTPUT / "west-check.log").write_text(proc.stdout, encoding="utf-8")
    return "PASS" if proc.returncode == 0 and wrapper and menuconfig else "FAIL"


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--only", nargs="*", default=None,
                        help="substring filters for config names")
    parser.add_argument("--no-clean", action="store_true")
    args = parser.parse_args()

    OUTPUT.mkdir(parents=True, exist_ok=True)
    cases = discover_cases()
    if args.only:
        def matches(case: Case, needle: str) -> bool:
            return (needle in case.config or needle == case.group
                    or needle in (case.arch, case.board, case.soc, case.kernel))

        cases = [c for c in cases
                 if any(matches(c, f) for f in args.only)]

    rows = []
    for i, case in enumerate(cases, 1):
        print(f"[{i}/{len(cases)}] {case.config}", flush=True)
        row = run_case(case, not args.no_clean)
        rows.append(row)
        print(f"    {row['result']} flash={row['flash']} ram={row['ram']}",
              flush=True)

    west = west_check()
    boards = ", ".join(sorted({c.board for c in cases}))
    lines = [
        "# RTOS-SDK validation summary",
        "",
        f"- Date: {dt.datetime.now().isoformat(timespec='seconds')}",
        f"- Host: `{os.uname().sysname} {os.uname().release}`",
        f"- ARM compiler: `{tool_version(['arm-none-eabi-gcc', '--version'])}`",
        f"- SDCC: `{tool_version(['sdcc', '--version'])}`",
        f"- CMake: `{tool_version(['cmake', '--version'])}`",
        f"- Ninja: `{tool_version(['ninja', '--version'])}`",
        f"- west/menuconfig probe: **{west}**",
        "",
        "This command checks build/link results only; physical runtime checks are documented separately.",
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
        "source /opt/rtos-sdk-venv/bin/activate",
        "west config        # menuconfig UI",
        "west build",
        "west validate",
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

#!/usr/bin/env python3
"""Fetch and pin the SDK third-party components.

The canonical pin list lives in ``west.yml`` so that a real west installation
can also reproduce the workspace with ``west update``.  This script exists so
the SDK remains usable without installing west, and so that build validation
can fetch exactly the same revisions.

Usage:
    python3 scripts/fetch_third_party.py            # fetch everything
    python3 scripts/fetch_third_party.py --check    # verify only
    python3 scripts/fetch_third_party.py --only cherryusb flashdb
"""

from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path

SDK_DIR = Path(__file__).resolve().parent.parent
THIRD_PARTY = SDK_DIR / "third_party"


@dataclass(frozen=True)
class Project:
    name: str
    path: str
    url: str
    revision: str
    sparse: tuple[str, ...] = ()


# Keep in sync with west.yml.
PROJECTS = (
    Project("cmsis_core", "third_party/cmsis_core",
            "https://github.com/STMicroelectronics/cmsis_core",
            "1f0cb46299afcb71934d25ce1763915d407c2a5b"),
    Project("cmsis_device_f1", "third_party/cmsis_device_f1",
            "https://github.com/STMicroelectronics/cmsis-device-f1",
            "c8e9a4a4f16b6d2cb2a2083cbe5161025280fb22"),
    Project("cherryusb", "third_party/cherryusb",
            "https://github.com/cherry-embedded/CherryUSB",
            "306090c5dfc33e5d8b5f691cd575dc3f62c9d08d"),
    Project("tinyusb", "third_party/tinyusb",
            "https://github.com/hathach/tinyusb",
            "e16349565d7106e16e1217da4360a587093762cb"),
    Project("flashdb", "third_party/flashdb",
            "https://github.com/armink/FlashDB",
            "6c722f169f27f99f96670ee00c27b2f59b1505e2"),
    Project("fatfs", "third_party/fatfs",
            "https://github.com/abbrev/fatfs",
            "ab992fcf2926b8a1ee3f0a8f9cefb6584174100d"),
    Project("ucos2", "third_party/ucos2",
            "https://github.com/weston-embedded/uC-OS2",
            "bfc6120f20cb27a927a9fc5dd667f9e455495777"),
    Project("ucos3", "third_party/ucos3",
            "https://github.com/weston-embedded/uC-OS3",
            "9a3fc5f45d75c0b4c3b6eaecf903720c74329747"),
    Project("uc_cpu", "third_party/uc_cpu",
            "https://github.com/weston-embedded/uC-CPU",
            "ae5796e2049b043f69ef4f29fc330f29217b6344"),
    Project("uc_lib", "third_party/uc_lib",
            "https://github.com/weston-embedded/uC-LIB",
            "71b5f65da27859028a89c4ceac1df53c880916dc"),
    Project("rtthread", "third_party/rtthread",
            "https://github.com/RT-Thread/rt-thread",
            "2900deb4fe7fff6bbb4b795cdbb71021a4c7835b",
            sparse=("src", "include", "libcpu/arm/cortex-m3")),
)


def run(cmd: list[str], cwd: Path | None = None) -> None:
    print("+", " ".join(cmd), flush=True)
    subprocess.run(cmd, cwd=cwd, check=True)


def head_revision(dest: Path) -> str | None:
    if not (dest / ".git").exists():
        return None
    try:
        out = subprocess.check_output(
            ["git", "-C", str(dest), "rev-parse", "HEAD"],
            stderr=subprocess.DEVNULL,
            text=True,
        )
        return out.strip()
    except subprocess.CalledProcessError:
        return None


def is_present(project: Project) -> bool:
    dest = SDK_DIR / project.path
    if project.name == "cmsis_core":
        return (dest / "CMSIS" / "Core" / "Include" / "core_cm3.h").exists()
    if project.name == "cmsis_device_f1":
        return (dest / "Include" / "stm32f103xe.h").exists()
    if project.name == "cherryusb":
        return (dest / "core" / "usbd_core.c").exists()
    if project.name == "tinyusb":
        return (dest / "src" / "tusb.c").exists()
    if project.name == "flashdb":
        return (dest / "src" / "fdb.c").exists()
    if project.name == "fatfs":
        return (dest / "source" / "ff.c").exists()
    if project.name in ("ucos2", "ucos3"):
        return (dest / "Source").is_dir()
    if project.name in ("uc_cpu", "uc_lib"):
        return (dest / "LICENSE").exists()
    if project.name == "rtthread":
        return (dest / "src" / "thread.c").exists()
    return dest.exists()


def clone(project: Project) -> None:
    dest = SDK_DIR / project.path
    dest.parent.mkdir(parents=True, exist_ok=True)
    if dest.exists():
        print(f"[fetch] removing partial {project.name}: {dest}")
        shutil.rmtree(dest)

    if project.sparse:
        run(["git", "clone", "--depth", "1", "--filter=blob:none",
             "--sparse", project.url, str(dest)])
        run(["git", "-C", str(dest), "sparse-checkout", "set",
             *project.sparse])
    else:
        run(["git", "clone", "--depth", "1", project.url, str(dest)])

    current = head_revision(dest)
    if current != project.revision:
        # The pinned revision may not be the branch tip.  Deepen/fetch it.
        run(["git", "-C", str(dest), "fetch", "--depth", "1", "origin",
             project.revision])
        run(["git", "-C", str(dest), "checkout", "--detach",
             project.revision])
    print(f"[fetch] {project.name} @ {project.revision}")


def check(project: Project) -> bool:
    dest = SDK_DIR / project.path
    ok = is_present(project)
    current = head_revision(dest)
    status = "ok" if ok else "missing"
    print(f"[check] {project.name:16s} {status:8s} "
          f"revision={current or '-'} expected={project.revision}")
    return ok


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--only", nargs="*", default=None)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()

    selected = [p for p in PROJECTS
                if args.only is None or p.name in args.only]
    unknown = set(args.only or ()) - {p.name for p in PROJECTS}
    if unknown:
        print(f"unknown project(s): {', '.join(sorted(unknown))}",
              file=sys.stderr)
        return 2

    if args.check:
        return 0 if all(check(p) for p in selected) else 1

    for project in selected:
        if is_present(project):
            print(f"[fetch] {project.name} already present")
            continue
        clone(project)

    missing = [p.name for p in selected if not is_present(p)]
    if missing:
        print(f"failed to fetch: {', '.join(missing)}", file=sys.stderr)
        return 1
    print("third-party components are ready")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

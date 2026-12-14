#!/usr/bin/env python3
"""Create an isolated Python venv for the RTOS-SDK tooling.

The venv lives under /opt by default.  Package installation happens only
inside that venv; the system Python, user site-packages and /usr/local are not
modified.  The tool list is read from cmake/tools.yml.
"""

from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path

try:
    import yaml
except ModuleNotFoundError:  # pragma: no cover
    yaml = None

SDK_DIR = Path(__file__).resolve().parent.parent
DEFAULT_VENV = Path("/opt/rtos-sdk-venv")
DEFAULT_TOOLS = SDK_DIR / "cmake" / "tools.yml"


def run(cmd: list[str], check: bool = True, env: dict[str, str] | None = None) -> int:
    print("+", " ".join(cmd), flush=True)
    return subprocess.run(cmd, check=check, env=env).returncode


def sudo_run(cmd: list[str], check: bool = True) -> int:
    return run(["sudo", *cmd], check=check)


def system_entries(tools: list[dict[str, object]]) -> list[dict[str, object]]:
    return [t for t in tools if t.get("packages")]


def missing_system_packages(entries: list[dict[str, object]]) -> list[str]:
    missing: set[str] = set()
    for entry in entries:
        for pkg in entry["packages"]:
            proc = subprocess.run(
                ["dpkg-query", "-W", "-f=${db:Status-Abbrev}", pkg],
                capture_output=True, text=True)
            if proc.returncode != 0 or not proc.stdout.strip().startswith("ii"):
                missing.add(pkg)
    return sorted(missing)


def install_system_packages(tools: list[dict[str, object]],
                            skip: bool = False) -> None:
    entries = system_entries(tools)
    if not entries:
        return
    if skip:
        print("[setup] skipping system packages (--skip-system-packages)")
        return
    if not (shutil.which("dpkg-query") and shutil.which("apt-get")):
        print("[setup] apt/dpkg not found; install system packages manually:")
        for entry in entries:
            print(f"  {entry['name']}: {' '.join(entry['packages'])}")
        return
    missing = missing_system_packages(entries)
    if not missing:
        return
    print(f"[setup] installing system packages: {' '.join(missing)}")
    sudo_run(["apt-get", "update", "-q"], check=False)
    if sudo_run(["apt-get", "install", "-y", "--no-install-recommends",
                 *missing], check=False) != 0:
        print("[setup] WARNING: some system packages failed to install;"
              " required ones must be installed manually")


def load_tools(path: Path) -> list[dict[str, object]]:
    if yaml is None:
        raise SystemExit("PyYAML is required to read cmake/tools.yml")
    data = yaml.safe_load(path.read_text(encoding="utf-8"))
    tools = data.get("tools", [])
    if not tools:
        raise SystemExit(f"no tools listed in {path}")
    return tools


def ensure_dir(path: Path) -> None:
    if path.exists():
        if os.access(path, os.W_OK):
            return
        sudo_run(["chown", "-R", f"{os.getuid()}:{os.getgid()}", str(path)])
        return
    parent = path.parent
    if os.access(parent, os.W_OK):
        path.mkdir(parents=True)
        return
    sudo_run(["install", "-d", "-m", "0755", "-o", os.environ.get("USER", "root"),
              "-g", str(os.getgid()), str(path)])


def add_activation_hook(venv: Path) -> None:
    """Install (or refresh) the PATH hook that puts scripts/west first.

    The hook is rewritten on every setup run so moving the checkout or
    reusing a venv from another SDK path cannot leave a stale path behind.
    """
    activate = venv / "bin" / "activate"
    marker = "# RTOS-SDK west wrapper"
    text = activate.read_text(encoding="utf-8")
    if marker in text:
        text = text[: text.index(marker)].rstrip() + "\n"
    text += f"""

{marker}
case ":${{PATH}}:" in
    *":{SDK_DIR}/scripts:"*) ;;
    *) export PATH="{SDK_DIR}/scripts:${{PATH}}" ;;
esac
"""
    activate.write_text(text, encoding="utf-8")


def ensure_workspace() -> None:
    west_dir = SDK_DIR / ".west"
    west_dir.mkdir(exist_ok=True)
    config = west_dir / "config"
    if not config.exists():
        config.write_text("[manifest]\npath = .\nfile = west.yml\n",
                          encoding="utf-8")
        return
    text = config.read_text(encoding="utf-8")
    if "[manifest]" not in text:
        config.write_text("[manifest]\npath = .\nfile = west.yml\n\n" + text,
                          encoding="utf-8")


def verify(venv: Path, tools: list[dict[str, object]]) -> None:
    print("[setup] verifying toolchain")
    run([str(venv / "bin" / "west"), "--version"])
    run([str(venv / "bin" / "cmake"), "--version"])
    run([str(venv / "bin" / "ninja"), "--version"])
    run([str(venv / "bin" / "python"), "-c",
         "import kconfiglib; print('kconfiglib', kconfiglib.VERSION)"])
    shell = (
        f'source "{venv}/bin/activate"; '
        'printf "west -> %s\\n" "$(command -v west)"; west --version'
    )
    run(["bash", "-c", shell])
    for entry in system_entries(tools):
        probe = entry.get("verify")
        if not probe:
            continue
        exe = str(probe[0])
        if shutil.which(exe) is None:
            note = "" if entry.get("required") else " (optional)"
            print(f"[setup] WARNING: {exe} not found on PATH{note}")
            continue
        run([exe, *probe[1:]], check=False)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--venv-dir", type=Path, default=DEFAULT_VENV)
    parser.add_argument("--tools-file", type=Path, default=DEFAULT_TOOLS)
    parser.add_argument("--recreate", action="store_true")
    parser.add_argument("--skip-system-packages", action="store_true",
                        help="do not apt-install the host toolchains")
    args = parser.parse_args()

    if os.geteuid() == 0 and os.environ.get("SUDO_USER"):
        raise SystemExit("run this script as the normal user, not with sudo")

    tools = load_tools(args.tools_file)
    install_system_packages(tools, skip=args.skip_system_packages)
    venv = args.venv_dir.expanduser().resolve()

    if args.recreate and venv.exists():
        print(f"[setup] removing {venv}")
        if os.access(venv, os.W_OK):
            shutil.rmtree(venv)
        else:
            sudo_run(["rm", "-rf", str(venv)])

    ensure_dir(venv)
    python = venv / "bin" / "python"
    if not python.exists():
        print(f"[setup] creating venv at {venv}")
        run([sys.executable, "-m", "venv", str(venv)])
    else:
        print(f"[setup] reusing venv at {venv}")

    run([str(python), "-m", "pip", "install", "--disable-pip-version-check",
         "--upgrade", "pip", "setuptools", "wheel"])
    specs = [str(t["spec"]) for t in tools if t.get("spec")]
    run([str(python), "-m", "pip", "install", "--disable-pip-version-check",
         "--no-cache-dir", *specs])

    add_activation_hook(venv)
    ensure_workspace()
    verify(venv, tools)

    print(f"""
Setup complete.  The isolated venv is:
  {venv}

Activate it before each use (every new shell):
  source {venv}/bin/activate

Then:
  west config      # single-level defconfig selector, saved to .west/config
  west menuconfig  # edit the configuration (same role as make menuconfig)
  west build       # build the saved configuration
  west validate    # build the validation matrix
  west setup       # re-run this installer
  west flash       # flash the saved build (st-flash)

Other west commands are forwarded to the venv's upstream west.
""")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

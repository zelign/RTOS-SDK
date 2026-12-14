#!/usr/bin/env python3
"""Linux UART capture and interactive console for the SDK's STM32 targets."""

import argparse
import configparser
import fcntl
import os
import select
import shutil
import struct
import subprocess
import sys
import termios
import time
import tty
from contextlib import contextmanager
from pathlib import Path

SDK_DIR = Path(__file__).resolve().parents[1]
DEFAULT_PORT = os.environ.get("RTOS_SERIAL_PORT", "/dev/ttyUSB0")


def st_flash():
    tool = SDK_DIR / "tools/stlink/build/bin/st-flash"
    return str(tool) if tool.is_file() else "st-flash"


def build_baud(build_dir=None):
    if build_dir is None:
        config = configparser.ConfigParser(interpolation=None)
        config.read(SDK_DIR / ".west/config")
        keys = ("arch", "board", "kernel", "soc")
        if not all(config.has_option("build", k) for k in keys):
            return 115200
        build_dir = SDK_DIR / "output" / "-".join(config["build"][k] for k in keys)
    cfg = build_dir / "config/.config"
    if cfg.is_file():
        for line in cfg.read_text().splitlines():
            if line.startswith("CONFIG_USART_BAUD_RATE="):
                return int(line.split("=", 1)[1])
    return 115200


def other_reader(port):
    # fuser cannot see another user's descriptors (e.g. sudo minicom).
    # Respect a live UUCP lock without removing stale files or needing sudo.
    device = Path(port).resolve()
    lock = Path("/run/lock") / ("LCK.." + device.name)
    try:
        with lock.open("rb") as stream:
            pid = int(stream.read(32).strip())
        if pid > 0:
            os.kill(pid, 0)
            return True
    except PermissionError:
        return True
    except (FileNotFoundError, ProcessLookupError, ValueError, OverflowError):
        pass
    # picocom and pyserial may use flock. Plain readers such as cat do not.
    if not shutil.which("fuser"):
        return False
    result = subprocess.run(["fuser", "-s", str(device)], stderr=subprocess.DEVNULL)
    return result.returncode == 0


def release_boot_lines(fd):
    # Opening even a second descriptor can assert both modem lines on Linux.
    # Clear them together before ST-Link connects and keep this fd until reset.
    mask = termios.TIOCM_RTS | termios.TIOCM_DTR
    fcntl.ioctl(fd, termios.TIOCMBIC, struct.pack("I", mask))
    time.sleep(0.05)


def configure(fd, baud):
    speed = getattr(termios, "B" + str(baud), None)
    if not speed or baud <= 0:
        raise ValueError(f"unsupported UART baud rate {baud}")
    attrs = termios.tcgetattr(fd)
    attrs[0] = attrs[1] = attrs[3] = 0
    attrs[2] = termios.CLOCAL | termios.CREAD | termios.CS8 | termios.HUPCL
    attrs[4] = attrs[5] = speed
    attrs[6][termios.VMIN] = 1
    attrs[6][termios.VTIME] = 0
    termios.tcsetattr(fd, termios.TCSANOW, attrs)


@contextmanager
def board_uart(port, baud, *, shared=False):
    """Yield a UART reader, or None if logs belong to another terminal."""
    busy = other_reader(port)
    if busy and not shared:
        raise RuntimeError(f"{port} already in use. Use the existing terminal.")
    try:
        fd = os.open(port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    except OSError as exc:
        if not shared:
            raise
        print(f"[serial] cannot control {port} ({exc}). "
              "Trying ST-Link alone. Keep RTS and DTR off in the terminal.",
              file=sys.stderr)
        yield None
        return
    try:
        if not busy:
            try:
                fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
            except BlockingIOError:
                busy = True
        if busy and not shared:
            raise RuntimeError(f"{port} is locked by another terminal")
        if not busy:
            configure(fd, baud)
        release_boot_lines(fd)
        if busy:
            print(f"[serial] {port} already open. Logs and CLI stay in that terminal.",
                  flush=True)
            yield None
        else:
            yield fd
    finally:
        os.close(fd)


def console(fd, seconds, output=None, interactive=False):
    """Forward bytes without a line discipline or local echo. Ctrl+] exits."""
    stdin = sys.stdin.fileno() if interactive else None
    original = None
    out = output.open("wb") if output else None
    deadline = time.monotonic() + seconds if seconds else None
    count = 0
    try:
        sources = [fd]
        if interactive:
            sources.append(stdin)
            print("[serial] Ctrl+] to exit", file=sys.stderr, flush=True)
            if os.isatty(stdin):
                original = termios.tcgetattr(stdin)
                tty.setraw(stdin, termios.TCSANOW)
        while True:
            wait = None if deadline is None else deadline - time.monotonic()
            if wait is not None and wait <= 0:
                break
            ready = select.select(sources, [], [], wait)[0]
            if fd in ready:
                try:
                    data = os.read(fd, 4096)
                except BlockingIOError:
                    continue
                if not data:
                    raise RuntimeError("UART disconnected")
                sys.stdout.buffer.write(data)
                sys.stdout.buffer.flush()
                count += len(data)
                if out:
                    out.write(data)
                    out.flush()
            if stdin in ready:
                data = os.read(stdin, 4096)
                if not data or b"\x1d" in data:
                    break
                while data:
                    select.select([], [fd], [])
                    try:
                        data = data[os.write(fd, data):]
                    except BlockingIOError:
                        continue
    finally:
        if original is not None:
            termios.tcsetattr(stdin, termios.TCSANOW, original)
        if out:
            out.close()
    return count


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", default=DEFAULT_PORT)
    parser.add_argument("--baud", type=int, default=build_baud())
    parser.add_argument("--seconds", type=float, help="capture duration, 0 for unlimited")
    parser.add_argument("--output", type=Path)
    parser.add_argument("--reset-only", action="store_true",
                        help="restart the board and leave UART input to an existing terminal")
    parser.add_argument("--interactive", action="store_true", help="enable CLI input")
    parser.add_argument("--reset", action=argparse.BooleanOptionalAction, default=None,
                        help="reset via ST-Link on attach (default for interactive mode)")
    args = parser.parse_args()
    if args.reset_only and (args.interactive or args.output or args.reset is False):
        parser.error("--reset-only cannot be combined with interactive/capture options")
    reset = args.interactive if args.reset is None else args.reset
    seconds = args.seconds if args.seconds is not None else (0 if args.interactive else 10)
    try:
        with board_uart(args.port, args.baud, shared=args.reset_only) as fd:
            if args.reset_only:
                subprocess.run([st_flash(), "reset"], check=True, timeout=10)
                return 0
            print(f"[serial] {args.port} @ {args.baud}", file=sys.stderr)
            if reset:
                termios.tcflush(fd, termios.TCIFLUSH)
                subprocess.run([st_flash(), "reset"], check=True, timeout=10)
            size = console(fd, seconds, args.output, args.interactive)
            if seconds and not size:
                print("[serial] no UART data received", file=sys.stderr)
                return 1
    except KeyboardInterrupt:
        return 0
    except (OSError, RuntimeError, ValueError, termios.error, subprocess.SubprocessError) as exc:
        print(f"[serial] {exc}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

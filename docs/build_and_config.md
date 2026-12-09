# Build and configuration

## 1. Fetch pinned third-party sources

```sh
make fetch
# or, with upstream west installed:
west update
```

Pins live in `west.yml` and `scripts/fetch_third_party.py`. Sources land in
`third_party/` and are intentionally not committed; the manifest is the source
of truth.

## 2. Isolated tools venv and toolchain

Create a venv under `/opt` (west, cmake, ninja, kconfiglib) without touching
the system Python or `~/.local`:

```sh
./scripts/setup_west_venv.sh
source /opt/rtos-sdk-venv/bin/activate
```

The venv defaults to `/opt/rtos-sdk-venv`; use `--venv-dir DIR` to override it.
Creating a directory directly under `/opt` normally prompts for sudo once; all
Python packages are installed by the invoking user inside the venv.

The activation hook prepends `scripts/` so `west config` uses the SDK
single-level selector, while other west commands are forwarded to the venv's
upstream west. The ARM cross compiler is a system package:

```sh
sudo apt install gcc-arm-none-eabi python3-venv
```

## 3. Defconfig-first build

The historic rule is preserved: **a defconfig must be run before compiling**.

```sh
make configs                                  # list defconfigs
make arm_stm32_f103z100mini_z100mini_defconfig
make arm_stm32_f103z100mini_drivers_z100mini_defconfig
```

A defconfig name is parsed as:

```
<arch>_<board>_<chip>_<product>_defconfig
```

The pipeline is:

1. merge `products/<product>/prj.cfg` and the selected defconfig (defconfig wins),
2. run Kconfiglib (`Kconfig` -> `.config` + `autoconfig.h`),
3. generate `autoconfig.cmake` (the same symbols as CMake variables),
4. configure CMake/Ninja and build.

Outputs are per configuration under `output/<platform>/`.

## 4. `west config` (single-level selector)

Upstream west owns the built-in `west config` command. A west extension cannot
override a built-in command, so the SDK ships a wrapper at `scripts/west`.

```sh
export PATH="$PWD/scripts:$PATH"
west config
```

The wrapper runs the single-level defconfig selector (curses when stdin is a
TTY, numbered prompt otherwise), saves the choice to `.west/config`, and runs
`make <name>_defconfig` immediately.

Compatibility rule:

* `west config` and `west config --config NAME` -> SDK selector/build.
* `west config --list|-l|-h|--help|--get|--set|--unset|--delete|--global|--local|--system`
  -> forwarded to the real upstream west if installed.

Non-interactive use:

```sh
west config --config arm_stm32_f103z100mini_gpio_z100mini_defconfig
west config --config arm_stm32_f103z100mini_gpio_z100mini_defconfig --no-build
west build -b arm_stm32_f103z100mini_rtc_z100mini_defconfig
```

`make menuconfig` still opens the full Kconfig menu. The SDK selector is
deliberately one level only, as requested.

## 5. Kconfig -> CMake

`autoconfig.h` is used by C code; `autoconfig.cmake` is used by
`add_subdirectory()` and `target_sources()`. Every new subsystem is gated by
`CONFIG_*`, so a disabled driver/library is not compiled or linked.

Key symbols are grouped in:

* `arch/Kconfig` — core, CPU, FPU, clock
* `boards/Kconfig` — STM32F103ZET6 Z100 Mini / STM32F407ZGT6
* `drivers/Kconfig` — clock, GPIO, LED, KEY, USART, SPI, I2C, flash, SDIO,
  nRF24L01, FSMC LCD, XPT2046, USB DC, RTC
* `kernel/Kconfig` — FreeRTOS, uC/OS-II, uC/OS-III, RT-Thread Nano
* `lib/Kconfig` — libc, nanoprintf, POSIX, USB, file systems, settings/FlashDB

## 6. Legacy code retained for compatibility

The original `lib/usb/Stm32_USB` drop-in and `drivers/usb/usb.c` are kept in the
tree for reference but are not selectable: they depend on the STM32 HAL PCD
port and are superseded by the pinned CherryUSB and TinyUSB integrations. The
new USB options are `CONFIG_USB_CHERRYUSB` and `CONFIG_USB_TINYUSB`.

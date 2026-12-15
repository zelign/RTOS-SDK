# 3. Build and Configuration Workflow

## 3.1 Prerequisites

* ARM GNU toolchain (`arm-none-eabi-gcc`) for STM32 targets.
* SDCC and `packihx` for 8051 targets.
* Python 3, `python3-venv`, and PyYAML on the host.
* `dosfstools` and `mtools` for `tools/mkimg`.
* `libusb-1.0-0-dev` and GTK 3 development files for `tools/stlink`.

The Python tools are installed in an isolated venv below `/opt`:

```sh
./scripts/setup_west_venv.py
source /opt/rtos-sdk-venv/bin/activate
```

The installer reads `cmake/tools.yml`:

```yaml
tools:
  - name: west
    spec: "west==1.5.0"
    required: true
  - name: cmake
    spec: "cmake==3.28.3"
    required: true
```

Add or remove entries in this file to extend the environment. The installer
does not modify the system Python or `~/.local`.

## 3.2 Command interface

The top-level Makefile has been removed. All workflows are west subcommands:

| Command | Action |
| --- | --- |
| `west setup` | Create or refresh `/opt/rtos-sdk-venv` |
| `west config` | Single-level defconfig selector; saves `.west/config` |
| `west menuconfig` | Kconfig menu editor (`make menuconfig` equivalent) |
| `west build` | Build the selected defconfig or saved `.config` |
| `west validate` | Build the complete validation matrix |
| `west flash` | Flash the saved ARM build with st-flash |
| `west flash --console` | Flash F407 T100 and keep the serial CLI open |
| `west console` | Reset and attach to the serial CLI. Ctrl+] exits |
| `west reset` | Restart via ST-Link for an existing serial terminal |
| `west stlink` | Build the stlink host tools |
| `west clean` | Remove `output/` and the saved configuration |
| `west <other>` | Forward to the upstream west installation |

`west config`, `west menuconfig` and `west build` intentionally accept **no
options**. The single-level list is the configuration interface; the selected
defconfig is the build interface.

`west menuconfig` opens the top-level `Kconfig` with the kconfiglib curses
editor.  It seeds the menu from the defconfig selected by `west config` (or
from an existing `.west/menuconfig.config`), saves a complete configuration in
`.west/menuconfig.config`, and records it in `.west/config` so the next
`west build` uses the edited values.  A missing seed produces an explicit
message instead of silently opening an empty configuration.

## 3.3 Configuration selector

`west config` presents a **single-level** list. Every entry is exactly one
`*_defconfig` file name from `boards/configs/`; there are no submenus. The
right-hand pane shows the option's build parameters:

* `arch`
* `board`
* `kernel`
* `product`
* `soc`

The metadata is generated from Kconfig into
`boards/configs/config_index.json`. Selecting an entry writes the following
record:

```ini
[manifest]
path = .
file = west.yml

[build]
defconfig = arm_f103z100mini_stm32f1_freertos_defconfig
arch = arm
board = f103z100mini
kernel = freertos
product = z100mini
soc = stm32f1
```

`west build` reads this record and builds the corresponding defconfig. The
output directory is derived from the same parameters:

```
output/{arch}-{board}-{kernel}-{soc}/
```

## 3.4 Defconfig files

Predefined configurations remain available for validation and automation in
`boards/configs/*_defconfig`. They are consumed by the internal builder:

```sh
python3 scripts/sdk_build.py --defconfig arm_f103z100mini_stm32f1_freertos_defconfig
```

The defconfig name layout is:

```
<arch>_<board>_<soc>_<kernel>_defconfig
```

Examples:

* `arm_f103z100mini_stm32f1_none_defconfig`
* `arm_f103z100mini_stm32f1_freertos_defconfig`
* `arm_f103z100mini_stm32f1_ucos2_defconfig`
* `arm_f103z100mini_stm32f1_ucos3_defconfig`
* `arm_f103z100mini_stm32f1_rtthread_defconfig`
* `arm_f407t100_stm32f4_freertos_defconfig`
* `8051_stc89c51_stc89c51_none_defconfig`
* `8051_stc89c52_stc89c52_none_defconfig`
* `8051_stc89c52_stc89c52_freertos_defconfig`
* `8051_stc89c52_stc89c52_ucos2_defconfig`
* `8051_stc89c52_stc89c52_ucos3_defconfig`
* `8051_stc89c52_stc89c52_rtthread_defconfig`

Every ARM defconfig enables all supported drivers and selects littlefs as the
default library component. The 8051 defconfigs are board-only/kernel builds
because the 8051 product does not compile the ARM driver set.

## 3.5 Build output

The output directory is derived from the selected configuration:

```
output/{arch}-{board}-{kernel}-{soc}/
```

Examples:

* `output/arm-f103z100mini-freertos-stm32f1/`
* `output/arm-f407t100-freertos-stm32f4/`
* `output/8051-stc89c51-none-stc89c51/`
* `output/8051-stc89c52-freertos-stc89c52/`

Each directory contains `config/.config`, `config/autoconfig.h`,
`config/autoconfig.cmake`, object files, a map file, and the firmware images.
ARM products emit `.elf`, `.hex`, and `.bin`; the 8051 product emits `.ihx` and
`.hex`.

## 3.6 Kconfig to C and CMake

`scripts/sdk_build.py` performs the following steps:

1. merge `products/<product>/prj.cfg` and the selected defconfig;
2. run `scripts/kconfig.py` to produce `.config`;
3. run `scripts/gen_autoconfig.py` to regenerate `autoconfig.h` and
   `autoconfig.cmake`;
4. read `CONFIG_ARCH_ID`, `CONFIG_BOARD`, `CONFIG_KERNEL_ID`, `CONFIG_SOC`, and
   `CONFIG_PRODUCT` to compute the output directory;
5. configure CMake/Ninja and build.

C code consumes `autoconfig.h`; CMake consumes `autoconfig.cmake` through
`add_subdirectory()` and `target_sources()` gating.

![West flow](figures/west_flow.png)

**Figure 4.** Configuration, build, validation and flashing flow.

## 3.7 Validation

```sh
west validate
cat output/validation/summary.md
```

The matrix uses a separate build directory per case so that configurations with
the same `{arch, board, kernel, soc}` tuple do not overwrite one another during
validation. Normal `west build` uses the exact requested output path.

# 8. Tools and Validation

## 8.1 stlink host tools

`tools/stlink` contains the upstream stlink utility. Build it with:

```sh
west stlink
```

The build produces `tools/stlink/build/bin/st-flash`, `st-info`, and `st-util`.
`west flash` derives the firmware path from the saved build identity and invokes
`st-flash --connect-under-reset --reset --format ihex write <image.hex>` for ARM targets. The board/soc
selection in `.west/config` therefore controls which output directory is
flashed:

```
output/arm-f103z100mini-freertos-stm32f1/z100mini.hex
output/arm-f407t100-freertos-stm32f4/z100mini.hex
```

8051 targets are reported with the firmware path and STC-ISP instructions.
Open the generated `firmware.hex` in STC-ISP, select the STC89C51/STC89C52
MCU and COM port, then power-cycle the board. A command-line programmer can be
selected with `STC_ISP_CMD` (for example `stcgal -P stc89`).

## 8.2 mkimg

`tools/mkimg/mkimg` creates FAT12/16/32 images from a directory using the
official `dosfstools` and `mtools`:

```sh
tools/mkimg/mkimg --size 32M --source ./rootfs --output build/rootfs.img
tools/mkimg/mkimg --size 8M --output build/empty.img
```

The tool falls back to FAT12 when the requested image is below the FAT16
minimum. It is useful for preparing SD-card or SPI-flash file-system images.

## 8.3 Validation matrix

`west validate` builds every supported configuration and writes logs to
`output/validation/`:

| Group | Configurations |
| --- | --- |
| Kernel | FreeRTOS, uC/OS-II, uC/OS-III, RT-Thread Nano (ARM and 8051) |
| Board | F103 Z100 Mini (bare metal + four kernels), F407 T100, F407ZGT6, STC89C51, STC89C52 |
| Components | every defconfig lists all drivers (including WWDG and ADC) and all components; same-type components select littlefs, CherryUSB and one kernel; 8051 builds compile board/kernel sources only |

The matrix has one `arch_board_soc_kernel` entry per board/kernel pair and
currently has 16 entries; all pass compilation/linking. The summary is
regenerated at `output/validation/summary.md`.

## 8.4 F407 T100 runtime checks

With the F407 T100 selected, run `west build` and `west flash --console`.
The SDK releases RTS and DTR before the ST-Link write and keeps the
same serial descriptor open during reset. Check for a board banner,
per-driver test results, component probes and `cli> `. The kernel builds
also print the POSIX worker and join results. Try `help` and `sf id`,
then press Ctrl+] to exit.

`west console` attaches after programming and resets the application.
If picocom or minicom already owns `/dev/ttyUSB0` (115200 8N1, no flow
control), run `west flash` in a second shell. For a terminal opened after
flashing use `west reset` in the second shell. For a timed recording use

```sh
python3 tools/serial_log.py --reset --seconds 5 --output output/f407-selftest.log
```

The Linux capture tool uses Python's standard library and `fuser` from
`psmisc`. The user needs permission to open the serial device and use ST-Link.
Inspect each probe result separately. Reaching the CLI demonstrates that
initialization continued, even when a peripheral probe returned an error.

8051 kernel images use relaxed code/XRAM limits for link validation and do not
fit the 4 KiB/8 KiB flash of a stock STC89C51/52. Hardware execution requires a
larger 8051 variant or a reduced kernel port.

## 8.5 Memory-usage note

The F103 linker fills the remaining SRAM with the SDK heap; `--print-memory-usage`
therefore reports RAM as 100% by design. Flash usage is the meaningful
per-configuration figure.

## 8.6 Warning-free validation

Every configuration keeps its own log under `output/validation/`.  Vendored
third-party components retain their upstream warning profile (for example third-party kernel optimizer and FatFs format warnings).  A few known
third-party SDCC optimizer/port warnings are disabled by specific warning
number in `products/8051/CMakeLists.txt`; no global warning suppression is
used.

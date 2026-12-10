# 8. Tools and Validation

## 8.1 stlink host tools

`tools/stlink` contains the upstream stlink utility. Build it with:

```sh
west stlink
```

The build produces `tools/stlink/build/bin/st-flash`, `st-info`, and `st-util`.
`west flash` derives the firmware path from the saved build identity and invokes
`st-flash --reset write <image> 0x08000000` for ARM targets. The board/soc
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
| Components | every build enables all drivers plus USB (CherryUSB CDC), FatFs, FlashDB KVDB/TSDB, settings, nanoprintf, POSIX and the POSIX CLI where the kernel allows |

The matrix has one `arch_board_soc_kernel` entry per board/kernel pair and
currently has 13 entries; all pass compilation/linking. The summary is
regenerated at `output/validation/summary.md`.

## 8.4 Validation limits

No physical Z100 Mini, F407 T100, or STC89C5x board and no compatible QEMU
machine model were available in the validation environment. Runtime behaviour
(LED/UART/SD/USB/FS actual I/O and 8051 kernel scheduling) therefore remains to
be exercised on hardware. The build matrix proves that every configuration is
syntactically and structurally complete and links into a firmware image.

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

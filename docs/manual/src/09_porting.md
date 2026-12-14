# 9. Porting Guide

## 9.1 Add a board

1. Create `boards/<arch>/<family>/<board>/`.
2. Add `board_cfg.h` with pin macros and peripheral instances.
3. Add `board_devices.c` with `DEVICE_DEFINE()` instances and driver config
   records.
4. Add `board.c` with a `BOOT_INIT_1` clock callback and `SystemCoreClock`.
5. Add `board_init.h` and, for ARM, a linker script.
6. Add the board directory to the family CMakeLists.
7. Add Kconfig choices and defaults for `BOARD`, `SOC`, and `PRODUCT`.
8. Add a defconfig under `boards/configs/`.
9. Run `west build` and `west validate`.

## 9.2 Add an SoC

1. Add CMSIS headers under `soc/<vendor>/<family>/`.
2. Implement the `soc.h` contract directly in the corresponding
   `drivers/<peripheral>/<driver>.c` file (or the equivalent driver file for a
   new SoC family).
3. Add the SoC to `soc/CMakeLists.txt` and the include paths.
4. Add `CONFIG_SOC_*` defaults in `boards/Kconfig`.
5. Add compile definitions for the CMSIS device family.
6. Verify `clock_stm32_init()` and `gpio_stm32_pin_configure()` first; then add UART,
   SPI, SDIO, FSMC, RTC, and USB.

## 9.3 Add a portable driver

1. Add an API table in `drivers/core/driver_api.h`.
2. Add a board configuration record in `drivers/core/driver_config.h`.
3. Implement the driver in `drivers/<name>/<name>.c` using only `soc.h`.
4. Expose `extern const struct xxx_api xxx_api` and an init function.
5. Add the instance to each board's `board_devices.c`.
6. Add a Kconfig symbol and CMake gating.
7. Add a validation defconfig that enables the driver.

Do not add `_f1`, `_f4`, or board suffixes to driver filenames. Use board
records and SoC conditionals instead.

## 9.4 Add a kernel

1. Add the kernel sources under `kernel/<name>/`.
2. Implement `lib/posix/port/<name>.c`:

   * lazy kernel initialization on the first `pthread_create()`
   * scheduler start from `pthread_exit()` in the initial context
   * thread, mutex, semaphore, message queue, clock and delay functions
3. Add a Kconfig choice and CMake target.
4. Provide a board-specific configuration header if required.
5. Add the kernel to the validation matrix for every supported board.

## 9.5 Add a middleware library

1. Place upstream code under `lib/<name>/` or `lib/<category>/<name>/upstream`.
2. Keep project adapters outside the upstream directory.
3. Add a Kconfig symbol and CMake target.
4. Add a board-independent test/config in `boards/configs/`.
5. Record the upstream branch in `west.yml`.

## 9.6 Porting checklist

* [ ] Board clock and GPIO work.
* [ ] Console UART works (weak console replaced by strong driver).
* [ ] Device initcalls run in the intended order.
* [ ] Kernel SysTick is initialized before the first delay.
* [ ] Linker retains `.init_call` and `.device`.
* [ ] `west build` produces the expected output path.
* [ ] `west validate` includes the new configuration.

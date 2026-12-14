# Validation

`west validate` compiles and links the matrix. For F407 T100 runtime checks,
use `west flash --console` as described in [Serial console](build_and_config.md#f407-t100-serial-console).
Check the boot results, then type `help` and `sf id` and verify the prompt returns.

```sh
source /opt/rtos-sdk-venv/bin/activate
west validate
cat output/validation/summary.md
```

The matrix contains 16 `arch_board_soc_kernel_defconfig` configurations:

* 5 F103 Z100 Mini configurations: FreeRTOS, uC/OS-II, uC/OS-III, RT-Thread
  and bare metal. Every configuration enables all supported drivers and
  littlefs as the default library component.
* 5 F407 T100 configurations with the same kernel set, all drivers and
  littlefs.
* 6 8051 configurations: STC89C51 bare metal, and STC89C52 bare metal plus
  FreeRTOS, uC/OS-II, uC/OS-III and RT-Thread.

Every entry passes compilation and linking with zero warnings. The detailed
table, memory usage, artifact sizes and per-configuration logs are regenerated
under `output/validation/`. The 8051 kernel images use relaxed code/XRAM limits and do not fit
the stock 4 KiB/8 KiB STC89C5x flash; see
`docs/manual/src/08_tools_validation.md`.

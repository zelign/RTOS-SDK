# Validation

Validation is build/link validation; no board or compatible QEMU target is
available in this environment.

```sh
source /opt/rtos-sdk-venv/bin/activate
west validate
cat output/validation/summary.md
```

The matrix contains 29 configurations:

* 4 kernels (FreeRTOS, uC/OS-II, uC/OS-III, RT-Thread)
* 11 F103 driver configurations + 1 F407 T100 all-driver configuration
* 2 USB stacks (CherryUSB, TinyUSB)
* 3 filesystems (littlefs, FatFs, FileX)
* settings + FlashDB and nanoprintf
* STC89C51 bare metal, STC89C52 bare metal, and STC89C52 with FreeRTOS,
  uC/OS-II, uC/OS-III and RT-Thread (build/link only)

Every entry passes compilation and linking.  The detailed table, memory usage,
artifact sizes and per-configuration logs are regenerated under
`output/validation/`.  Runtime peripheral behaviour still requires hardware.
The 8051 kernel images use relaxed code/XRAM limits and do not fit the stock
4 KiB/8 KiB STC89C5x flash; see `docs/manual/src/08_tools_validation.md`.

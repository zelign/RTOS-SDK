# Validation

Validation is build/link validation; no board or compatible QEMU target is
available in this environment.

```sh
source /opt/rtos-sdk-venv/bin/activate
west validate
cat output/validation/summary.md
```

The matrix contains 24 configurations:

* 4 kernels (FreeRTOS, uC/OS-II, uC/OS-III, RT-Thread)
* 11 F103 driver configurations + 1 F407 T100 all-driver configuration
* 2 USB stacks (CherryUSB, TinyUSB)
* 3 filesystems (littlefs, FatFs, FileX)
* settings + FlashDB, nanoprintf, and the STC89C52 8051 firmware

Every entry passes compilation and linking.  The detailed table, memory usage,
artifact sizes and per-configuration logs are regenerated under
`output/validation/`.  Runtime peripheral behaviour still requires hardware.

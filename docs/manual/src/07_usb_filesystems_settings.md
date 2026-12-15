# 7. USB, File Systems, Settings and FlashDB

## 7.1 USB stacks

Two open-source device stacks are integrated under `lib/usb/`:

* **CherryUSB** — `lib/usb/cherryusb/upstream` with the project adapter in
  `lib/usb/cherryusb/`.
* **TinyUSB** — `lib/usb/tinyusb/upstream` with the project adapter in
  `lib/usb/tinyusb/`.

The adapters provide CDC-ACM device descriptors and bind the stack to the
portable `usb-dc` device:

```c
int usb_device_init(void);
```

Kconfig:

```
CONFIG_USB_DC=y
CONFIG_USB=y
CONFIG_USB_CHERRYUSB=y    # or CONFIG_USB_TINYUSB=y
CONFIG_USB_CDC_ACM=y
```

Usage:

```c
if (usb_device_init() == 0)
    printf("USB CDC initialized\n");
```

The interrupt vectors are defined by the selected stack adapter
(`USB_LP_CAN1_RX0_IRQHandler` / `USB_HP_CAN1_TX_IRQHandler`). The F103 FS
device controller port is fully integrated. The F407 OTG FS controller has a
low-level clock/pin driver (`usb_dc_stm32_init`) but the DWC2 device-stack port
is not yet wired into the F407 build; this is recorded as a limitation.

## 7.2 File systems

Three file systems share the logical 512-byte block layer in
`lib/file_system/fs_block.c`:

| File system | Upstream location | Adapter |
| --- | --- | --- |
| littlefs | `lib/file_system/littlefs` | `fs_littlefs.c` |
| FatFs | `lib/file_system/fatfs/upstream` | `fs_fatfs.c` |
| Eclipse FileX | `lib/file_system/FileX` | `fs_filex.c` |

Public facade (`lib/file_system/include/fs.h`):

```c
int fs_mount_default(void);
int fs_selftest(void);
int fs_block_read(uint32_t block, void *buf, uint32_t count);
int fs_block_write(uint32_t block, const void *buf, uint32_t count);
uint32_t fs_block_count(void);
```

Kconfig:

```
CONFIG_FS=y
CONFIG_FS_LITTLEFS=y      # or FS_FATFS / FS_FILEX
CONFIG_FS_MEDIA_RAM=y     # or FS_MEDIA_SPI_FLASH / FS_MEDIA_SD
CONFIG_FS_RAM_DISK_SIZE=32768
```

The RAM media backend is used by the validation matrix. SPI-flash and SD media
use the block device instances exported by the board (`flash0`, `sd0`). Each
adapter mounts (and formats when necessary), then runs a write/read self-test.

## 7.3 Settings and FlashDB

FlashDB is vendored in `lib/flashdb`; the FAL RAM flash port and settings
backend are in `lib/settings`.

```c
int settings_init(void);
int settings_set(const char *key, const void *value, size_t len);
int settings_get(const char *key, void *value, size_t max_len);
int settings_delete(const char *key);
```

Kconfig:

```
CONFIG_FLASHDB=y
CONFIG_FLASHDB_KVDB=y
CONFIG_SETTINGS=y
CONFIG_SETTINGS_BACKEND_FLASHDB=y
CONFIG_FLASHDB_PARTITION="settings"
```

The FAL port exposes a 32 KiB RAM flash with 4 KiB erase blocks and a
`settings` partition. The settings API stores NUL-terminated strings in KVDB.
The default value size is 128 bytes and the key size is 32 bytes.

When `CONFIG_CLI_LIB` is also enabled, the CLI registers the Zephyr-compatible
`settings` command set (`lib/cli/settings_cmd.c`, controlled by
`CONFIG_SETTINGS_SHELL`, default `y`):

```
settings list [subtree]
settings read [string|hex] <name>
settings write [string|hex] <name> <value>
settings delete <name>
```

The default value type for `read` and `write` is `hex`, matching Zephyr.

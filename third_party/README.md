# Third-party components

All third-party sources are fetched from GitHub at the revisions pinned in
`../west.yml` and listed in `../scripts/fetch_third_party.py`.

Run:

```sh
make fetch
```

Expected layout:

| Path | Upstream |
| --- | --- |
| `third_party/cmsis_core` | STMicroelectronics/cmsis_core |
| `third_party/cmsis_device_f1` | STMicroelectronics/cmsis-device-f1 |
| `third_party/cherryusb` | cherry-embedded/CherryUSB |
| `third_party/tinyusb` | hathach/tinyusb |
| `third_party/flashdb` | armink/FlashDB |
| `third_party/fatfs` | abbrev/fatfs |
| `third_party/ucos2` | weston-embedded/uC-OS2 |
| `third_party/ucos3` | weston-embedded/uC-OS3 |
| `third_party/uc_cpu` | weston-embedded/uC-CPU |
| `third_party/uc_lib` | weston-embedded/uC-LIB |
| `third_party/rtthread` | RT-Thread/rt-thread (kernel subset) |

No third-party file is modified. Project-side adapters live in `drivers/`,
`kernel/*/port`, `lib/usb/*/port` and `lib/settings/`.

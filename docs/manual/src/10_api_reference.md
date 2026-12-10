# 10. API Reference

This chapter lists the public interfaces used by applications, drivers, boards,
and build automation. All functions return `0` or a non-negative value on
success unless stated otherwise; `-1` indicates an error.

## 10.1 Command-line interface

| Command | Description |
| --- | --- |
| `west setup` | Create/refresh `/opt/rtos-sdk-venv` from `cmake/tools.yml` |
| `west config` | Single-level defconfig selector; saves `.west/config` |
| `west build` | Build the saved configuration |
| `west validate [--only ...]` | Build the validation matrix |
| `west flash` | Flash the saved ARM image with `st-flash` |
| `west stlink` | Build `tools/stlink` |
| `west clean` | Remove `output/` and the saved selection |
| `python3 scripts/sdk_build.py --defconfig NAME` | Build a predefined defconfig |
| `python3 scripts/sdk_build.py --config PATH` | Build a saved `.config` |
| `tools/mkimg/mkimg --help` | Create FAT images |

## 10.2 `soc.h`

```c
int soc_clock_init(void);
uint32_t soc_clock_hz(void);
void soc_delay_us(uint32_t us);

int soc_gpio_clock_enable(const void *port);
int soc_gpio_config(const void *port, uint8_t pin,
                    enum soc_gpio_mode mode,
                    enum soc_gpio_pull pull, uint8_t af);
void soc_gpio_set(const void *port, uint8_t pin, int value);
int soc_gpio_get(const void *port, uint8_t pin);

int soc_uart_init(const void *base, uint32_t pclk_hz, uint32_t baud);
void soc_uart_putc(const void *base, char c);
int soc_uart_getc(const void *base);

int soc_spi_init(const void *base, uint32_t prescaler);
uint8_t soc_spi_transfer(const void *base, uint8_t tx);

int soc_sdio_init(const void *base);
int soc_sdio_read_blocks(const void *base, uint32_t block,
                         void *buf, uint32_t count);
int soc_sdio_write_blocks(const void *base, uint32_t block,
                          const void *buf, uint32_t count);

int soc_fsmc_init(const void *base, uint32_t bcr, uint32_t btr);
int soc_rtc_init(const void *base);
uint32_t soc_rtc_get(const void *base);
void soc_rtc_set(const void *base, uint32_t value);
int soc_usb_dc_init(const void *base);
void soc_usb_dc_deinit(const void *base);
```

`enum soc_gpio_mode`: `SOC_GPIO_INPUT`, `SOC_GPIO_OUTPUT_PP`,
`SOC_GPIO_OUTPUT_OD`, `SOC_GPIO_AF_PP`, `SOC_GPIO_AF_OD`,
`SOC_GPIO_AF_INPUT`, `SOC_GPIO_ANALOG`.

`enum soc_gpio_pull`: `SOC_GPIO_NOPULL`, `SOC_GPIO_PULLUP`,
`SOC_GPIO_PULLDOWN`.

## 10.3 `device.h`

```c
enum device_init_level {
    DEVICE_INIT_EARLY = 0,
    DEVICE_INIT_PRE_KERNEL = 1,
    DEVICE_INIT_POST_KERNEL = 2,
    DEVICE_INIT_APPLICATION = 3,
};

int device_init(const struct device *dev);
void device_init_all(void);
const struct device *device_get_binding(const char *name);
int device_is_ready(const struct device *dev);
```

`DEVICE_DEFINE(dev_name, drv_name, init_fn, cfg_ptr, data_ptr, api_ptr,
init_level)` creates the device instance, a `.device` pointer, and an initcall.

## 10.4 Driver API tables

| Type | Callbacks |
| --- | --- |
| `gpio_api` | `configure(dev, port, pin, mode, pull, af)`, `set(dev, port, pin, value)`, `get(dev, port, pin)` |
| `uart_api` | `init(dev, baud)`, `putc(dev, c)`, `getc(dev)` |
| `spi_api` | `init(dev, prescaler)`, `transfer(dev, tx)` |
| `i2c_api` | `write(dev, addr, buf, len)`, `read(dev, addr, buf, len)` |
| `flash_api` | `init(dev)`, `jedec_id(dev)`, `read(dev, addr, buf, len)`, `write(dev, addr, buf, len)`, `erase_sector(dev, addr)` |
| `block_api` | `read(dev, block, buf, count)`, `write(dev, block, buf, count)`, `erase(dev, block, count)` |
| `led_api` | `set(dev, on)`, `get(dev)` |
| `key_api` | `pressed(dev)` |
| `nrf24_api` | `init`, `write_reg`, `read_reg`, `send`, `recv` |
| `display_api` | `init`, `fill`, `draw_pixel` |
| `touch_api` | `init`, `read` |
| `rtc_api` | `init`, `get`, `set` |
| `usb_dc_api` | `init`, `deinit` |

## 10.5 Board configuration records

| Record | Fields |
| --- | --- |
| `led_config` | `port`, `pin`, `active_low` |
| `key_config` | `port`, `pin`, `active_low`, `pull_up` |
| `uart_config` | `base`, TX/RX port/pin/AF, `pclk_hz`, `baud` |
| `spi_config` | `base`, SCK/MISO/MOSI port/pin/AF, `prescaler` |
| `flash_config` | `spi_name`, `cs_port`, `cs_pin`, `jedec_id`, `size`, `sector_size` |
| `i2c_config` | SCL/SDA port/pin, `delay_loops` |
| `eeprom_config` | `i2c_name`, `addr`, `size` |
| `sdio_config` | `base`, D0–D3/CK/CMD port/pin, `af` |
| `nrf24_config` | `spi_name`, CS/CE/IRQ port/pin |
| `lcd_config` | command/data addresses, backlight, `bcr`, `btr`, `pins_init` |
| `touch_config` | SCK/MISO/MOSI/CS/PEN port/pin |
| `rtc_config` | `base` |
| `usb_dc_config` | `base` |

## 10.6 `posix.h`

Threads:

```c
int rtos_thread_create(rtos_thread_t *thread, const void *attr,
                       void *(*start_routine)(void *), void *arg);
int rtos_thread_join(rtos_thread_t thread, void **retval);
int rtos_thread_detach(rtos_thread_t thread);
void rtos_thread_exit(void *retval);
```

Mutexes:

```c
int rtos_mutex_init(rtos_mutex_t *mutex, const void *attr);
int rtos_mutex_destroy(rtos_mutex_t *mutex);
int rtos_mutex_lock(rtos_mutex_t *mutex);
int rtos_mutex_unlock(rtos_mutex_t *mutex);
```

Semaphores:

```c
int rtos_sem_init(rtos_sem_t *sem, int pshared, unsigned int value);
int rtos_sem_destroy(rtos_sem_t *sem);
int rtos_sem_wait(rtos_sem_t *sem);
int rtos_sem_trywait(rtos_sem_t *sem);
int rtos_sem_post(rtos_sem_t *sem);
```

Message queues:

```c
rtos_mqd_t rtos_mq_open(const char *name, int oflag, ...);
int rtos_mq_close(rtos_mqd_t mqdes);
int rtos_mq_unlink(const char *name);
int rtos_mq_send(rtos_mqd_t mqdes, const char *msg_ptr, size_t msg_len,
                 unsigned int msg_prio);
long rtos_mq_receive(rtos_mqd_t mqdes, char *msg_ptr, size_t msg_len,
                     unsigned int *msg_prio);
```

Clock and delay:

```c
int rtos_clock_gettime(int clock_id, struct rtos_timespec *tp);
int rtos_nanosleep(const struct rtos_timespec *req,
                   struct rtos_timespec *rem);
int rtos_usleep(unsigned int usec);
```

Kernel lifecycle:

```c
void rtos_kernel_init(void);
void rtos_kernel_run(int (*entry)(void));
```

## 10.7 `fs.h`

```c
int fs_mount_default(void);
int fs_selftest(void);
int fs_block_read(uint32_t block, void *buf, uint32_t count);
int fs_block_write(uint32_t block, const void *buf, uint32_t count);
uint32_t fs_block_count(void);
```

`FS_BLOCK_SIZE` is 512 bytes.

## 10.8 `settings.h`

```c
int settings_init(void);
int settings_set(const char *key, const void *value, size_t len);
int settings_get(const char *key, void *value, size_t max_len);
int settings_delete(const char *key);
```

## 10.9 `usb_device.h`

```c
int usb_device_init(void);
```

## 10.10 Kconfig index

| Group | Symbols |
| --- | --- |
| Architecture | `ARM32`, `MCS_51`, `ARCH_ID`, `CPU`, `SYS_CLOCK_HZ`, `COMPILER` |
| Board | `F103_Z100MINI`, `F407_T100`, `STC_89C52`, `BOARD`, `SOC`, `PRODUCT` |
| Kernel | `FREERTOS`, `UCOSII`, `UCOSIII`, `RT_THREAD`, `KERNEL_NONE`, `KERNEL_ID`, `RTOS_TICK_HZ` |
| Drivers | `CLOCK`, `GPIO`, `LED`, `KEY`, `USART`, `SPI`, `I2C`, `FLASH`, `SDIO`, `NRF24L01`, `LCD_FSMC`, `TOUCH_XPT2046`, `USB_DC`, `RTC` |
| Middleware | `POSIX`, `USB`, `USB_CHERRYUSB`, `USB_TINYUSB`, `FS`, `FS_LITTLEFS`, `FS_FATFS`, `FS_FILEX`, `FLASHDB`, `SETTINGS` |

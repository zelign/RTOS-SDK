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
| `west flash --console` | Flash F407 T100 and keep the serial CLI open |
| `west console` | Reset and attach to the serial CLI. Ctrl+] exits |
| `west reset` | Restart via ST-Link for an existing serial terminal |
| `west stlink` | Build `tools/stlink` |
| `west clean` | Remove `output/` and the saved selection |
| `python3 scripts/sdk_build.py --defconfig NAME` | Build a predefined defconfig |
| `python3 scripts/sdk_build.py --config PATH` | Build a saved `.config` |
| `tools/mkimg/mkimg --help` | Create FAT images |

## 10.2 Driver backend interfaces

`soc.h` contains the CMSIS register contract only.  The public STM32 driver
backend helpers are declared in the corresponding driver headers.

`drivers/clock/clock.h`:

```c
int clock_stm32_init(void);
uint32_t clock_stm32_get_hz(void);
void k_busy_wait(uint32_t usec);
```

`drivers/gpio/gpio.h`:

```c
enum gpio_stm32_mode {
    GPIO_STM32_INPUT, GPIO_STM32_OUTPUT_PP, GPIO_STM32_OUTPUT_OD,
    GPIO_STM32_AF_PP, GPIO_STM32_AF_OD, GPIO_STM32_AF_INPUT,
    GPIO_STM32_ANALOG,
};
enum gpio_stm32_pull {
    GPIO_STM32_NOPULL, GPIO_STM32_PULLUP, GPIO_STM32_PULLDOWN,
};

int gpio_stm32_clock_enable(const void *port);
int gpio_stm32_pin_configure(const void *port, uint8_t pin,
                             enum gpio_stm32_mode mode,
                             enum gpio_stm32_pull pull, uint8_t af);
void gpio_stm32_pin_set(const void *port, uint8_t pin, int value);
int gpio_stm32_pin_get(const void *port, uint8_t pin);
```

The UART, SPI, SDIO, FSMC, RTC and USB register backends are `static` helpers
inside their driver source files (`usart.c`, `spi.c`, `sdio.c`,
`lcd.c`, `rtc.c`, `usb_dc.c`) and are not part of the public API.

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
| `spi_api` | `init(dev, prescaler)`, `transfer(dev, tx, rx)`, `configure(dev, prescaler, flags)` |
| `i2c_api` | `write(dev, addr, buf, len)`, `read(dev, addr, buf, len)`, `write_read(dev, addr, tx, tx_len, rx, rx_len)` |
| `flash_api` | `init(dev)`, `jedec_id(dev)`, `read(dev, addr, buf, len)`, `write(dev, addr, buf, len)`, `erase_sector(dev, addr)`, `exchange(dev, data, len)` |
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
| `spi_config` | `base`, SCK/MISO/MOSI port/pin/AF, `prescaler`, `clock_hz` |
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

The public API uses the POSIX names and signatures for the supported subset.
`pthread_t`, `pthread_mutex_t`, `sem_t` and `mqd_t` are opaque handles; the
representation is implementation-defined.

Threads and attributes:

```c
int pthread_create(pthread_t *thread, const pthread_attr_t *attr,
                   void *(*start_routine)(void *), void *arg);
int pthread_join(pthread_t thread, void **retval);
int pthread_detach(pthread_t thread);
void pthread_exit(void *retval);
pthread_t pthread_self(void);
int pthread_equal(pthread_t t1, pthread_t t2);

int pthread_attr_init(pthread_attr_t *attr);
int pthread_attr_destroy(pthread_attr_t *attr);
int pthread_attr_setdetachstate(pthread_attr_t *attr, int detachstate);
int pthread_attr_setstacksize(pthread_attr_t *attr, size_t stacksize);
int pthread_attr_setschedparam(pthread_attr_t *attr,
                               const struct sched_param *param);
```

Mutexes:

```c
int pthread_mutex_init(pthread_mutex_t *mutex,
                       const pthread_mutexattr_t *attr);
int pthread_mutex_destroy(pthread_mutex_t *mutex);
int pthread_mutex_lock(pthread_mutex_t *mutex);
int pthread_mutex_trylock(pthread_mutex_t *mutex);
int pthread_mutex_unlock(pthread_mutex_t *mutex);

int pthread_mutexattr_init(pthread_mutexattr_t *attr);
int pthread_mutexattr_settype(pthread_mutexattr_t *attr, int type);
```

Semaphores:

```c
int sem_init(sem_t *sem, int pshared, unsigned int value);
int sem_destroy(sem_t *sem);
int sem_wait(sem_t *sem);
int sem_trywait(sem_t *sem);
int sem_post(sem_t *sem);
int sem_getvalue(sem_t *sem, int *sval);
```

Message queues:

```c
mqd_t mq_open(const char *name, int oflag, ...);
int mq_close(mqd_t mqdes);
int mq_unlink(const char *name);
int mq_send(mqd_t mqdes, const char *msg_ptr, size_t msg_len,
            unsigned int msg_prio);
ssize_t mq_receive(mqd_t mqdes, char *msg_ptr, size_t msg_len,
                   unsigned int *msg_prio);
int mq_getattr(mqd_t mqdes, struct mq_attr *attr);
int mq_setattr(mqd_t mqdes, const struct mq_attr *newattr,
               struct mq_attr *oldattr);
```

Clock and delay:

```c
int clock_gettime(clockid_t clock_id, struct timespec *tp);
int clock_getres(clockid_t clock_id, struct timespec *res);
int nanosleep(const struct timespec *req, struct timespec *rem);
int usleep(useconds_t usec);
unsigned int sleep(unsigned int seconds);
int sched_yield(void);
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

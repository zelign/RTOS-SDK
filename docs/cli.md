# STM32 Serial Command Reference

F407 T100 uses `/dev/ttyUSB0` by default: 115200, 8N1, no flow control.
Enter the project directory and run `source /opt/rtos-sdk-venv/bin/activate`.
When the serial port is idle, run `west console`; to flash and stay connected,
use `west flash --console`. If minicom is already open, run `west reset` or
`west flash` in another terminal, then return to minicom to enter board
commands.

At the `cli> ` prompt, enter `help` to list commands, or `spi -h`,
`i2c --help`, or `help sf` for usage. Commands are case-sensitive; each line
holds up to 127 characters and 16 arguments including the command name.
Ctrl+C cancels the current line, and Ctrl+] exits the west console.

## Tab completion

Press Tab to complete the current word. A unique match appends a space.
Multiple matches extend the common prefix, list the candidates, and redisplay
the input line. When nothing matches, the input is left unchanged. A command
runs only when Enter is pressed.

| Keys | Result |
| --- | --- |
| Tab on an empty line | List registered top-level commands |
| ker〈Tab〉v〈Tab〉 | kernel version |
| s〈Tab〉 | List spi and sf, keeping s |
| i〈Tab〉s〈Tab〉〈Tab〉 | i2c scan i2c1 |
| i2c r〈Tab〉 | Complete to read and list read and read_byte |
| Space then Tab after device list | List device names registered on this board |
| sf p〈Tab〉 | sf probe |

## F407 quick checks

```text
kernel version
kernel heap
kernel uptime
device list
spi conf spi1 1000000
spi cs spi1 gpiob 14 0x01
spi transceive spi1 9f ff ff ff
i2c scan i2c1
i2c read_byte i2c1 50 00
i2c read i2c1 50 00 04
sf probe
sf read 0x10 4
led get_info led0 0
gpio get gpioe 4
adc adc read 17
rtc get rtc
```

SPI and I²C data bytes are parsed as hexadecimal and may include `0x`.
I²C addresses, registers, and read lengths are also hexadecimal; `10` means
16 bytes. SPI frequencies and GPIO pin numbers are decimal. Use decimal or
`0x`-prefixed hexadecimal values for `sf` arguments.

## Kernel and devices

| Command | Function |
| --- | --- |
| `kernel version` | Kernel name and version, board, product, SoC, and CPU clock. Bare-metal builds report platform information only |
| `kernel heap` | Free bytes in the SDK heap, excluding kernel-private memory pools |
| `kernel uptime` | Monotonic POSIX clock uptime in milliseconds; accepts `-p` or `--pretty`. RTOS configurations only |
| `kernel reboot` | Software reset, supporting `cold` and `warm`; STM32 ports execute an NVIC system reset |
| `device list [prefix]` | Show registered devices, ready state, and init return code, for example `device list spi` |

## Buses and storage

| Command | Function |
| --- | --- |
| `spi conf <bus> <Hz> [ohl]` | Set the frequency and mode for subsequent shell transactions. `o` is CPOL, `h` is CPHA, and `l` is LSB-first. Without a mode, mode 0 and MSB-first are used. The frequency rounds down to a divider setting, and the driver default is restored after the transaction |
| `spi cs <bus> <GPIO port> <pin> [flags]` | Bind the board NOR active-low chip select; flags is 1. Use `spi1 gpiob 14` on F407 and `spi2 gpiob 12` on F103. Reset clears the shell chip-select binding |
| `spi transceive <bus> <byte...>` | Full-duplex transfer of 1 to 13 bytes without chip-select control by default. With NOR bound, `9f ff ff ff` returns the JEDEC ID in the last three bytes |
| `i2c scan i2c1` | Scan 7-bit addresses 08 to 77 |
| `i2c read i2c1 <addr> <reg> [len]` | Write an 8-bit register address and read 1 to 40 (hex) bytes with a repeated START; defaults to 64 bytes |
| `i2c read_byte i2c1 <addr> <reg>` | Read one register byte |
| `i2c direct_read i2c1 <addr> [len]` | Read directly without sending a register address |
| `i2c write i2c1 <addr> <reg> [data...]` | Send a register address and up to 11 data bytes |
| `i2c write_byte i2c1 <addr> <reg> <value>` | Write one byte |
| `sf probe`, `sf info`, `sf id`, `sf test` | Query board configuration and the actual JEDEC ID; test only reads the ID |
| `sf read <offset> <len>`, `sf hexdump <offset> <len>` | Read 1 to 4096 bytes from a byte offset and display them in hexadecimal |
| `sf write <offset> <byte...>` | Write up to 13 bytes without automatic erase |
| `sf erase <offset>` | Erase one sector; the offset must be aligned to the sector size reported by `sf info` |

**Write warning** Erasing or writing NOR, writing I²C data, or sending raw SPI
transactions may change existing contents. Check addresses before operating and
avoid the file-system and settings partitions.

## Settings storage

When `CONFIG_SETTINGS`, `CONFIG_CLI_LIB`, and `CONFIG_SETTINGS_SHELL` are
enabled, the Zephyr `settings` command is registered with the same argument
order as Zephyr:

| Command | Function |
| --- | --- |
| `settings list [subtree]` | List keys in all settings or under the given subtree |
| `settings read [string\|hex] <name>` | Read a setting; hex output by default, or string output with `string` |
| `settings write [string\|hex] <name> <value>` | Write a setting; hex parsing by default, or string with `string` |
| `settings delete <name>` | Delete a setting |

For example, `settings write string boot.count 1` and
`settings read string boot.count`.

## Other peripherals

| Command | Function |
| --- | --- |
| `led on led0 0`, `led off led0 0`, `led get_info led0 0` | Each LED is registered as led0 or led1; the device index is 0 |
| `gpio get gpioe 4` | Read the raw GPIO level. KEY0, KEY1, and KEY_UP map to gpioe 4, gpioe 3, and gpioa 0; the first two are active-low and the last is active-high |
| `adc adc read 17` | The first `adc` is the command, the second is the device name, and 17 is the internal reference voltage channel |
| `rtc get rtc` | F407 prints hours, minutes, and seconds; F103 prints the counter value. Host time is not synchronized automatically |

Supported commands follow Zephyr Shell command grouping and argument order.
`sf` is an SDK extension retained for project requirements. Available features
depend on the selected drivers. See [Zephyr kernel commands](https://github.com/zephyrproject-rtos/zephyr/tree/main/subsys/shell/modules/kernel_service),
[device commands](https://github.com/zephyrproject-rtos/zephyr/blob/main/subsys/shell/modules/device_service.c),
[SPI](https://github.com/zephyrproject-rtos/zephyr/blob/main/drivers/spi/spi_shell.c),
and [I²C](https://github.com/zephyrproject-rtos/zephyr/blob/main/drivers/i2c/i2c_shell.c).

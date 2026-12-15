# STM32 串口命令速查

F407 T100 默认使用 `/dev/ttyUSB0`，115200、8N1、无流控。先进入工程目录并执行 `source /opt/rtos-sdk-venv/bin/activate`。串口空闲时运行 `west console`，烧录并保持连接用 `west flash --console`。如果 minicom 已打开，可在另一窗口执行 `west reset` 或 `west flash`，回到 minicom 输入板端命令。

在 `cli> ` 输入 `help` 查看命令，`spi -h`、`i2c --help` 或 `help sf` 查看用法。命令区分大小写，一行最多 127 个字符、16 个参数（含命令名）。Ctrl+C 取消当前行，Ctrl+] 退出 west 控制台。

## Tab 自动补全

按 Tab 补全当前单词。唯一匹配时自动追加空格。多个匹配时先补上共同前缀，再列出候选并重新显示输入行。没有匹配时原文保持不变。只有按回车才会执行命令。

| 按键顺序 | 结果 |
| --- | --- |
| 空行按 Tab | 显示已注册的顶级命令 |
| ker〈Tab〉v〈Tab〉 | kernel version |
| s〈Tab〉 | 列出 spi 和 sf，保留 s |
| i〈Tab〉s〈Tab〉〈Tab〉 | i2c scan i2c1 |
| i2c r〈Tab〉 | 补至 read，列出 read 和 read_byte |
| device list 后输入空格再按 Tab | 列出本板已注册设备名 |
| sf p〈Tab〉 | sf probe |

## F407 快速检查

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

SPI 和 I²C 的数据字节按十六进制解析，可带 `0x`。I²C 的地址、寄存器和读取长度也按十六进制解析，`10` 代表 16 字节。SPI 频率和 GPIO 引脚号按十进制解析。`sf` 的参数建议用十进制或带 `0x` 的十六进制。

## 内核与设备

| 命令 | 功能 |
| --- | --- |
| `kernel version` | 内核名称及版本、板型、产品、SoC、CPU 主频。裸机仅报告平台信息 |
| `kernel heap` | SDK 堆的空闲字节数，不含各内核单独维护的内存池 |
| `kernel uptime` | POSIX 单调时钟运行毫秒数，可加 `-p` 或 `--pretty`。仅 RTOS 配置提供 |
| `kernel reboot` | 软件复位，支持 `cold`、`warm`，当前 STM32 端口均执行 NVIC 系统复位 |
| `device list [前缀]` | 显示注册设备、就绪状态和初始化返回码，例如 `device list spi` |

## 总线和存储

| 命令 | 功能 |
| --- | --- |
| `spi conf <总线> <Hz> [ohl]` | 设置后续 Shell 事务频率和模式。o 为 CPOL，h 为 CPHA，l 为低位先发。省略模式时使用模式 0、高位先发。实际频率向下匹配分频档，事务结束后恢复驱动默认配置 |
| `spi cs <总线> <GPIO端口> <引脚> [标志]` | 绑定板载 NOR 的低有效片选，标志为 1。F407 用 `spi1 gpiob 14`，F103 用 `spi2 gpiob 12`。复位清除 Shell 片选绑定 |
| `spi transceive <总线> <字节...>` | 全双工传输 1 至 13 字节。默认不控制片选。绑定 NOR 后，`9f ff ff ff` 返回的后三字节为 JEDEC ID |
| `i2c scan i2c1` | 扫描七位地址 08 至 77 |
| `i2c read i2c1 <地址> <寄存器> [长度]` | 写入 8 位寄存器地址并用重复 START 读取 1 至 40（十六进制）字节，默认 64 字节 |
| `i2c read_byte i2c1 <地址> <寄存器>` | 读取单个寄存器字节 |
| `i2c direct_read i2c1 <地址> [长度]` | 直接读取，不发送寄存器地址 |
| `i2c write i2c1 <地址> <寄存器> [数据...]` | 发送寄存器地址和最多 11 个数据字节 |
| `i2c write_byte i2c1 <地址> <寄存器> <值>` | 写入一个字节 |
| `sf probe`、`sf info`、`sf id`、`sf test` | 查询板级配置和实际 JEDEC ID，test 仅读 ID |
| `sf read <偏移> <长度>`、`sf hexdump <偏移> <长度>` | 按字节偏移读 1 至 4096 字节，十六进制显示 |
| `sf write <偏移> <字节...>` | 写入最多 13 字节，不自动擦除 |
| `sf erase <偏移>` | 擦除一个扇区，偏移须按 `sf info` 中的 sector 大小对齐 |

**写入提示**　擦写 NOR、写入 I²C 数据或发送原始 SPI 事务可能改变已有内容。操作前核对地址，避开文件系统和设置分区。

## 设置存储

启用 `CONFIG_SETTINGS`、`CONFIG_CLI_LIB` 和 `CONFIG_SETTINGS_SHELL` 时注册
Zephyr `settings` 命令，参数顺序与 Zephyr 一致：

| 命令 | 功能 |
| --- | --- |
| `settings list [subtree]` | 列出全部或指定子树下的键名 |
| `settings read [string\|hex] <name>` | 读取设置，默认按十六进制输出；`string` 按字符串输出 |
| `settings write [string\|hex] <name> <value>` | 写入设置，默认按十六进制解析；`string` 写入字符串 |
| `settings delete <name>` | 删除设置 |

例如 `settings write string boot.count 1`、`settings read string boot.count`。

## 其他外设

| 命令 | 功能 |
| --- | --- |
| `led on led0 0`、`led off led0 0`、`led get_info led0 0` | 每个 LED 独立注册为 led0 或 led1，设备内索引为 0 |
| `gpio get gpioe 4` | 读取 GPIO 原始电平。KEY0、KEY1、KEY_UP 分别对应 gpioe 4、gpioe 3、gpioa 0，前两者低有效，后者高有效 |
| `adc adc read 17` | 首个 adc 是命令，第二个 adc 是设备名，17 为内部参考电压通道 |
| `rtc get rtc` | F407 输出时分秒，F103 输出计数值，不自动同步主机时间 |

支持的命令采用 Zephyr Shell 的命令分组及参数顺序。`sf` 是本 SDK 按项目要求保留的扩展。可用功能取决于所选驱动。参考 [Zephyr 内核命令](https://github.com/zephyrproject-rtos/zephyr/tree/main/subsys/shell/modules/kernel_service)、[设备命令](https://github.com/zephyrproject-rtos/zephyr/blob/main/subsys/shell/modules/device_service.c)、[SPI](https://github.com/zephyrproject-rtos/zephyr/blob/main/drivers/spi/spi_shell.c) 和 [I²C](https://github.com/zephyrproject-rtos/zephyr/blob/main/drivers/i2c/i2c_shell.c)。

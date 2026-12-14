/* SPDX-License-Identifier: MIT */
#include "autoconfig.h"
#include "cli.h"
#include "device.h"
#include "driver_api.h"
#include "driver_config.h"
#include <stdlib.h>
#include "initcall.h"
#include "sdk_malloc.h"
#include "soc.h"
#include <stdio.h>
#include <string.h>
#ifdef CONFIG_POSIX
#include "posix.h"
#include <sys/utsname.h>
#endif

#define EQ(a, b) (strcmp((a), (b)) == 0)

static const struct device *ready(const char *name)
{
	const struct device *dev = device_get_binding(name);
	if (device_is_ready(dev) && dev->api)
		return dev;
	printf("%s unavailable (init=%d)\n", name, device_get_init_result(dev));
	return NULL;
}

static int usage(const char *name)
{
	char *args[] = {"help", (char *)name};
	cli_run_command(2, args);
	return -1;
}

static int device_cmd(int argc, char **argv)
{
	if (argc < 2 || argc > 3 || !EQ(argv[1], "list"))
		return usage(argv[0]);
	const struct device *dev;
	for (size_t i = 0; (dev = device_at(i)); ++i) {
		if (argc == 3 && strncmp(dev->name, argv[2], strlen(argv[2])))
			continue;
		printf("%s %s init=%d\n", dev->name,
		       device_is_ready(dev) ? "ready" : "unavailable",
		       device_get_init_result(dev));
	}
	return 0;
}

static int kernel_cmd(int argc, char **argv)
{
	if (argc < 2 || argc > 3)
		return usage(argv[0]);
	const char *op = argv[1];
	if (EQ(op, "version") && argc == 2) {
#ifdef CONFIG_POSIX
		struct utsname name;
		if (!uname(&name))
			printf("Kernel: %s %s\n", name.sysname, name.release);
#endif
		printf("RTOS-SDK product=%s board=%s soc=%s kernel=%s cpu=%lu Hz\n",
		       CONFIG_PRODUCT, CONFIG_BOARD, CONFIG_SOC, CONFIG_KERNEL,
		       (unsigned long)SystemCoreClock);
	} else if (EQ(op, "heap") && argc == 2) {
		printf("SDK heap free: %lu bytes\n", (unsigned long)sdk_heap_free());
#ifdef CONFIG_POSIX
	} else if (EQ(op, "uptime")) {
		if (argc == 3 && !EQ(argv[2], "-p") && !EQ(argv[2], "--pretty"))
			return usage(argv[0]);
		struct timespec ts;
		if (clock_gettime(CLOCK_MONOTONIC, &ts)) {
			printf("clock unavailable\n");
			return -1;
		}
		unsigned long sec = ts.tv_sec;
		unsigned long ms = ts.tv_nsec / 1000000UL;
		if (argc == 3)
			printf("uptime: %lu days, %lu hours, %lu minutes, %lu seconds, %lu milliseconds\n",
			       sec / 86400, sec / 3600 % 24, sec / 60 % 60, sec % 60, ms);
		else if (sec)
			printf("Uptime: %lu%03lu ms\n", sec, ms);
		else
			printf("Uptime: %lu ms\n", ms);
#endif
	} else if (EQ(op, "reboot") && (argc == 2 || EQ(argv[2], "cold") || EQ(argv[2], "warm"))) {
		const struct device *uart = ready("uart1");
		if (!uart)
			return -1;
		const struct uart_api *api = uart->api;
		printf("rebooting\n");
		if (api->drain)
			api->drain(uart);
		/* ST-Link can leave reset vector catch armed after programming. */
		CoreDebug->DEMCR &= ~CoreDebug_DEMCR_VC_CORERESET_Msk;
		NVIC_SystemReset();
	} else {
		return usage(argv[0]);
	}
	return 0;
}

#if defined(CONFIG_I2C) || defined(CONFIG_SPI) || defined(CONFIG_GPIO)
/* Zephyr uses hexadecimal for wire data, decimal for GPIO pins and SPI Hz. */
static int number(const char *arg, int base, uint32_t limit, uint32_t *v)
{
	char *end;
	unsigned long result = strtoul(arg, &end, base);
	if (arg[0] == '-' || end == arg || *end || result > limit) {
		printf("invalid number: %s\n", arg);
		return -1;
	}
	*v = result;
	return 0;
}

#endif

#if defined(CONFIG_GPIO) || (defined(CONFIG_SPI) && defined(CONFIG_FLASH_CMD))
static const char *const gpio_names[] = {
	"gpioa", "gpiob", "gpioc", "gpiod", "gpioe", "gpiof", "gpiog"
};

static const void *gpio_port(const char *name)
{
	static const void *const ports[] = {GPIOA, GPIOB, GPIOC, GPIOD, GPIOE, GPIOF, GPIOG};
	if (strlen(name) != 5 || strncmp(name, "gpio", 4) || name[4] < 'a' || name[4] > 'g')
		return NULL;
	return ports[name[4] - 'a'];
}
#endif

#ifdef CONFIG_GPIO
static int gpio_cmd(int argc, char **argv)
{
	uint32_t pin;
	if (argc != 4 || !EQ(argv[1], "get") || number(argv[3], 10, 15, &pin))
		return usage(argv[0]);
	const void *port = gpio_port(argv[2]);
	if (!port)
		return usage(argv[0]);
	const struct device *dev = ready("gpio");
	if (!dev)
		return -1;
	const struct gpio_api *api = dev->api;
	printf("%s %u = %d\n", argv[2], (unsigned)pin, api->get(dev, port, pin));
	return 0;
}
#endif

#if defined(CONFIG_I2C) || defined(CONFIG_SPI)
static int bytes(int n, char **args, uint8_t *data)
{
	for (int i = 0; i < n; ++i) {
		uint32_t v;
		if (number(args[i], 16, 255, &v))
			return -1;
		data[i] = (uint8_t)v;
	}
	return 0;
}

static void dump(const uint8_t *data, unsigned int n)
{
	printf("RX:");
	for (unsigned int i = 0; i < n; ++i)
		printf(" %02X", (unsigned int)data[i]);
	printf("\n");
}
#endif

#ifdef CONFIG_SPI
static int spi_cmd(int argc, char **argv)
{
	static unsigned int flags, divider;
	static int configured;
#ifdef CONFIG_FLASH_CMD
	static const struct device *selected;
#endif
	if (argc < 4 || !(EQ(argv[2], "spi1") || EQ(argv[2], "spi2")))
		return usage(argv[0]);
	const struct device *dev = ready(argv[2]);
	if (!dev)
		return -1;
	const struct spi_api *api = dev->api;
	const struct spi_config *cfg = dev->config;
	if (EQ(argv[1], "conf") && argc <= 5) {
		uint32_t hz;
		if (number(argv[3], 10, cfg->clock_hz, &hz) || !hz)
			return usage(argv[0]);
		unsigned int div = 0, mode = 0;
		while (div < 8 && (cfg->clock_hz >> (div + 1)) > hz)
			++div;
		if (div == 8) {
			printf("frequency below bus minimum\n");
			return -1;
		}
		for (const char *p = argc == 5 ? argv[4] : ""; *p; ++p) {
			switch (*p) {
			case 'o': mode |= SPI_FLAG_CPOL; break;
			case 'h': mode |= SPI_FLAG_CPHA; break;
			case 'l': mode |= SPI_FLAG_LSB; break;
			default: return usage(argv[0]);
			}
		}
		flags = mode;
		divider = div;
		configured = 1;
		printf("%s %lu Hz\n", dev->name, (unsigned long)(cfg->clock_hz >> (div + 1)));
		return 0;
	}
#ifdef CONFIG_FLASH_CMD
	if (EQ(argv[1], "cs") && (argc == 5 || argc == 6)) {
		const struct device *sf = cli_flash_device();
		const struct flash_config *cs = sf ? sf->config : NULL;
		uint32_t pin, polarity = 1;
		if (!cs || !EQ(cs->spi_name, dev->name) ||
		    number(argv[4], 10, 15, &pin) ||
		    (argc == 6 && number(argv[5], 16, 1, &polarity)) ||
		    !polarity || gpio_port(argv[3]) != cs->cs_port || pin != cs->cs_pin) {
			printf("unsupported CS: use the board NOR active-low pin\n");
			return -1;
		}
		selected = sf;
		printf("%s CS %s %u active-low\n", dev->name, argv[3], (unsigned)pin);
		return 0;
	}
#endif
	if (!EQ(argv[1], "transceive"))
		return usage(argv[0]);
	int n = argc - 3;
	uint8_t data[CLI_MAX_ARGS];
	if (bytes(n, argv + 3, data))
		return -1;
	/* Apply the shell settings for this transaction only. */
	if (configured && (!api->configure || api->configure(dev, divider, flags))) {
		printf("SPI configuration failed\n");
		return -1;
	}
	int rc = 0;
#ifdef CONFIG_FLASH_CMD
	if (selected) {
		const struct flash_api *sf = selected->api;
		rc = sf && sf->exchange ? sf->exchange(selected, data, n) : -1;
	} else
#endif
	{
		for (int i = 0; i < n && !rc; ++i)
			rc = api->transfer(dev, data[i], &data[i]);
	}
	if (configured && api->init(dev, 0))
		rc = -1;
	if (rc)
		printf("%s transfer failed (%d)\n", dev->name, rc);
	else
		dump(data, n);
	return rc;
}
#endif

#ifdef CONFIG_I2C
static int i2c_cmd(int argc, char **argv)
{
	if (argc < 3 || !EQ(argv[2], "i2c1"))
		return usage(argv[0]);
	const struct device *dev = ready(argv[2]);
	if (!dev)
		return -1;
	const struct i2c_api *api = dev->api;
	const char *op = argv[1];
	if (argc == 3 && EQ(op, "scan")) {
		int count = 0;
		for (unsigned int addr = 8; addr <= 0x77; ++addr) {
			if (!api->write(dev, addr, NULL, 0)) {
				printf("i2c1 ACK 0x%02X\n", addr);
				count++;
			}
		}
		printf("found %d device(s)\n", count);
		return 0;
	}
	uint32_t addr, len = 0;
	uint8_t data[64];
	if (argc < 4 || number(argv[3], 16, 0x77, &addr) || addr < 8)
		return usage(argv[0]);
	int rc;
	if ((EQ(op, "write_byte") && argc == 6) || (EQ(op, "write") && argc >= 5)) {
		if (bytes(argc - 4, argv + 4, data))
			return -1;
		rc = api->write(dev, addr, data, argc - 4);
	} else {
		int direct = EQ(op, "direct_read");
		int single = EQ(op, "read_byte");
		int minimum = direct ? 4 : 5;
		if ((!single && !direct && !EQ(op, "read")) ||
		    argc < minimum || argc > minimum + !single)
			return usage(argv[0]);
		len = single ? 1 : sizeof(data);
		if (argc > minimum && (number(argv[minimum], 16, sizeof(data), &len) || !len))
			return usage(argv[0]);
		if (direct) {
			rc = api->read(dev, addr, data, len);
		} else {
			uint8_t reg;
			if (bytes(1, argv + 4, &reg))
				return -1;
			rc = api->write_read(dev, addr, &reg, 1, data, len);
		}
	}
	printf("i2c1 %s 0x%02X\n", rc ? "NACK" : "ACK", (unsigned int)addr);
	if (!rc && len)
		dump(data, len);
	return rc;
}
#endif

#ifdef CONFIG_LED
static int led_cmd(int argc, char **argv)
{
	if (argc != 4 || (!EQ(argv[2], "led0") && !EQ(argv[2], "led1")) ||
	    !EQ(argv[3], "0"))
		return usage(argv[0]);
	const struct device *dev = ready(argv[2]);
	if (!dev)
		return -1;
	const struct led_api *api = dev->api;
	if (EQ(argv[1], "on") || EQ(argv[1], "off")) {
		if (api->set(dev, EQ(argv[1], "on"))) {
			printf("LED set failed\n");
			return -1;
		}
	} else if (!EQ(argv[1], "get_info")) {
		return usage(argv[0]);
	}
	printf("%s index=0 %s\n", dev->name, api->get(dev) ? "on" : "off");
	return 0;
}
#endif

#ifdef CONFIG_ADC
static int adc_cmd(int argc, char **argv)
{
	uint32_t channel;
	uint16_t value;
	if (argc != 4 || !EQ(argv[1], "adc") || !EQ(argv[2], "read") ||
	    cli_number(argv[3], 18, &channel))
		return usage(argv[0]);
	const struct device *dev = ready("adc");
	if (!dev)
		return -1;
	if (((const struct adc_api *)dev->api)->read(dev, channel, &value)) {
		printf("ADC conversion failed\n");
		return -1;
	}
	printf("adc channel=%u raw=%u\n", (unsigned)channel, (unsigned)value);
	return 0;
}
#endif

#ifdef CONFIG_RTC
static int rtc_cmd(int argc, char **argv)
{
	if (argc != 3 || !EQ(argv[1], "get") || !EQ(argv[2], "rtc"))
		return usage(argv[0]);
	const struct device *dev = ready("rtc");
	if (!dev)
		return -1;
	uint32_t value = ((const struct rtc_api *)dev->api)->get(dev);
#ifdef STM32F407xx
	/* The STM32F4 calendar stores hours, minutes and seconds in BCD. */
	printf("rtc time=%02X:%02X:%02X\n", (unsigned)(value >> 16) & 0x3fU,
	       (unsigned)(value >> 8) & 0x7fU, (unsigned)value & 0x7fU);
#else
	printf("rtc counter=%lu\n", (unsigned long)value);
#endif
	return 0;
}
#endif

/* Static syntax comes from the enabled command groups. Device arguments
 * are taken from the live registry, including failed devices for list. */
static const char *peripheral_complete(int argc, char **argv, unsigned int index)
{
	const char *cmd = argv[0];
	const char *op = argc > 1 ? argv[1] : "";
#define OPTIONS(...) do { \
	static const char *const items[] = {__VA_ARGS__}; \
	return index < sizeof(items) / sizeof(items[0]) ? items[index] : NULL; \
} while (0)
	if (EQ(cmd, "kernel")) {
		if (argc == 1) {
#ifdef CONFIG_POSIX
			OPTIONS("version", "heap", "uptime", "reboot");
#else
			OPTIONS("version", "heap", "reboot");
#endif
		}
		if (argc == 2 && EQ(op, "reboot"))
			OPTIONS("cold", "warm");
#ifdef CONFIG_POSIX
		if (argc == 2 && EQ(op, "uptime"))
			OPTIONS("-p", "--pretty");
#endif
		return NULL;
	}
	if (argc == 1) {
		if (EQ(cmd, "device"))
			OPTIONS("list");
#ifdef CONFIG_SPI
		if (EQ(cmd, "spi")) {
#ifdef CONFIG_FLASH_CMD
			OPTIONS("conf", "cs", "transceive");
#else
			OPTIONS("conf", "transceive");
#endif
		}
#endif
#ifdef CONFIG_I2C
		if (EQ(cmd, "i2c"))
			OPTIONS("scan", "read", "read_byte", "direct_read", "write", "write_byte");
#endif
		if (EQ(cmd, "gpio") || EQ(cmd, "rtc"))
			OPTIONS("get");
		if (EQ(cmd, "led"))
			OPTIONS("on", "off", "get_info");
		if (EQ(cmd, "adc") && device_get_binding("adc"))
			OPTIONS("adc");
		return NULL;
	}
	if (argc == 2 && EQ(cmd, "adc") && EQ(op, "adc"))
		OPTIONS("read");
#ifdef CONFIG_GPIO
	if (argc == 2 && EQ(cmd, "gpio") && EQ(op, "get"))
		return index < sizeof(gpio_names) / sizeof(gpio_names[0]) ? gpio_names[index] : NULL;
#endif
#if defined(CONFIG_SPI) && defined(CONFIG_FLASH_CMD)
	if (EQ(cmd, "spi") && EQ(op, "cs") && argc >= 3) {
		const struct device *flash = cli_flash_device();
		const struct flash_config *cfg = flash ? flash->config : NULL;
		static const char *const pins[] = {
			"0", "1", "2", "3", "4", "5", "6", "7",
			"8", "9", "10", "11", "12", "13", "14", "15"
		};
		if (index || !cfg || !EQ(cfg->spi_name, argv[2]) || cfg->cs_pin >= 16)
			return NULL;
		if (argc == 3) {
			for (size_t i = 0; i < sizeof(gpio_names) / sizeof(gpio_names[0]); ++i)
				if (gpio_port(gpio_names[i]) == cfg->cs_port)
					return gpio_names[i];
			return NULL;
		}
		if (gpio_port(argv[3]) != cfg->cs_port)
			return NULL;
		if (argc == 4)
			return pins[cfg->cs_pin];
		return argc == 5 && EQ(argv[4], pins[cfg->cs_pin]) ? "0x01" : NULL;
	}
#endif
	if (argc == 3 && EQ(cmd, "led") && (EQ(argv[2], "led0") || EQ(argv[2], "led1")))
		OPTIONS("0");
#undef OPTIONS
	if (argc != 2)
		return NULL;
	/* Only suggest device names after a recognized operation. */
	unsigned int i = 0;
	const char *item;
	while ((item = peripheral_complete(1, argv, i++)) && !EQ(item, op))
		;
	if (!item)
		return NULL;
	const struct device *dev;
	for (i = 0; (dev = device_at(i)); ++i) {
		const char *name = dev->name;
		if (EQ(cmd, "device") ||
		    (EQ(cmd, "spi") && (EQ(name, "spi1") || EQ(name, "spi2"))) ||
		    (EQ(cmd, "i2c") && EQ(name, "i2c1")) ||
		    (EQ(cmd, "led") && (EQ(name, "led0") || EQ(name, "led1"))) ||
		    (EQ(cmd, "rtc") && EQ(name, "rtc"))) {
			if (index == 0)
				return name;
			--index;
		}
	}
	return NULL;
}

static const struct cli_command commands[] = {
	{"kernel", kernel_cmd, "kernel version|heap"
#ifdef CONFIG_POSIX
	 "|uptime [-p|--pretty]"
#endif
	 "|reboot [cold|warm]", peripheral_complete},
	{"device", device_cmd, "device list [filter]", peripheral_complete},
#ifdef CONFIG_SPI
	{"spi", spi_cmd, "spi conf <bus> <Hz> [ohl]\n"
#ifdef CONFIG_FLASH_CMD
	 "spi cs <bus> <gpio> <pin> [flags]\n"
#endif
	 "spi transceive <bus> <hex-byte> ...", peripheral_complete},
#endif
#ifdef CONFIG_I2C
	{"i2c", i2c_cmd, "i2c scan <bus>\n"
	 "i2c read <bus> <addr> <reg> [len]\n"
	 "i2c read_byte <bus> <addr> <reg>\n"
	 "i2c direct_read <bus> <addr> [len]\n"
	 "i2c write <bus> <addr> <reg> [data...]\n"
	 "i2c write_byte <bus> <addr> <reg> <value> (hex)", peripheral_complete},
#endif
#ifdef CONFIG_LED
	{"led", led_cmd, "led on|off|get_info <led0|led1> 0", peripheral_complete},
#endif
#ifdef CONFIG_GPIO
	{"gpio", gpio_cmd, "gpio get <gpioa..gpiog> <pin>", peripheral_complete},
#endif
#ifdef CONFIG_ADC
	{"adc", adc_cmd, "adc adc read <channel>", peripheral_complete},
#endif
#ifdef CONFIG_RTC
	{"rtc", rtc_cmd, "rtc get rtc", peripheral_complete},
#endif
};

static void register_commands(void)
{
	for (size_t i = 0; i < sizeof(commands) / sizeof(commands[0]); ++i)
		cli_register_command(&commands[i]);
}

APP_INIT_1(register_commands);

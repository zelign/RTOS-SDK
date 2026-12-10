/*
 * Flash shell command.  This lives in the CLI layer, not in the NOR flash
 * driver, so the driver remains a pure device implementation.
 * SPDX-License-Identifier: MIT
 */
#include "cli.h"
#include <stdio.h>
#include "device.h"
#include "driver_api.h"
#include "initcall.h"
#include <stdlib.h>
#include <string.h>

#define FLASH_LINE 64

static const struct device *flash_device(void)
{
	const struct device *dev = device_get_binding("w25q64");
	if (!dev)
		dev = device_get_binding("w25q16");
	if (!dev)
		dev = device_get_binding("flash0");
	return dev;
}

static const struct flash_api *flash_api_of(const struct device *dev)
{
	return dev && dev->api ? (const struct flash_api *)dev->api : NULL;
}

static int flash_help(int argc, char **argv)
{
	(void)argc;
	(void)argv;
	printf("flash help\n");
	printf("flash id\n");
	printf("flash read <offset> <len>\n");
	printf("flash hexdump <offset> <len>\n");
	printf("flash erase <offset>\n");
	printf("flash write <offset> <byte> [byte ...]\n");
	printf("flash test\n");
	return 0;
}

static int flash_id(int argc, char **argv)
{
	(void)argc;
	(void)argv;
	const struct device *dev = flash_device();
	const struct flash_api *api = flash_api_of(dev);
	if (!api || !api->jedec_id) {
		printf("flash device not available\n");
		return -1;
	}
	printf("JEDEC ID: 0x%06X\n", (unsigned)api->jedec_id(dev));
	return 0;
}

static int flash_read(int argc, char **argv)
{
	if (argc < 3) {
		printf("usage: flash read <offset> <len>\n");
		return -1;
	}
	const struct device *dev = flash_device();
	const struct flash_api *api = flash_api_of(dev);
	if (!api || !api->read) {
		printf("flash device not available\n");
		return -1;
	}
	uint32_t offset = (uint32_t)strtoul(argv[1], NULL, 0);
	uint32_t len = (uint32_t)strtoul(argv[2], NULL, 0);
	uint8_t buf[FLASH_LINE];
	while (len) {
		uint32_t n = len < sizeof(buf) ? len : sizeof(buf);
		if (api->read(dev, offset, buf, n) != 0) {
			printf("flash read failed\n");
			return -1;
		}
		printf("%08X:", (unsigned)offset);
		for (uint32_t i = 0; i < n; i++)
			printf(" %02X", buf[i]);
		printf("\n");
		offset += n;
		len -= n;
	}
	return 0;
}

static int flash_erase(int argc, char **argv)
{
	if (argc < 2) {
		printf("usage: flash erase <offset>\n");
		return -1;
	}
	const struct device *dev = flash_device();
	const struct flash_api *api = flash_api_of(dev);
	if (!api || !api->erase_sector) {
		printf("flash device not available\n");
		return -1;
	}
	uint32_t offset = (uint32_t)strtoul(argv[1], NULL, 0);
	if (api->erase_sector(dev, offset) != 0) {
		printf("flash erase failed\n");
		return -1;
	}
	printf("erased sector at 0x%08X\n", (unsigned)offset);
	return 0;
}

static int flash_write(int argc, char **argv)
{
	if (argc < 3) {
		printf("usage: flash write <offset> <byte> [byte ...]\n");
		return -1;
	}
	const struct device *dev = flash_device();
	const struct flash_api *api = flash_api_of(dev);
	if (!api || !api->write) {
		printf("flash device not available\n");
		return -1;
	}
	uint32_t offset = (uint32_t)strtoul(argv[1], NULL, 0);
	uint8_t buf[FLASH_LINE];
	int n = argc - 2;
	if (n > (int)sizeof(buf))
		n = sizeof(buf);
	for (int i = 0; i < n; i++)
		buf[i] = (uint8_t)strtoul(argv[2 + i], NULL, 0);
	if (api->write(dev, offset, buf, (size_t)n) != 0) {
		printf("flash write failed\n");
		return -1;
	}
	printf("wrote %d bytes at 0x%08X\n", n, (unsigned)offset);
	return 0;
}

static int flash_test(int argc, char **argv)
{
	(void)argc;
	(void)argv;
	const struct device *dev = flash_device();
	const struct flash_api *api = flash_api_of(dev);
	if (!api || !api->jedec_id) {
		printf("flash device not available\n");
		return -1;
	}
	uint32_t id = api->jedec_id(dev);
	printf("flash test: JEDEC=0x%06X %s\n", (unsigned)id,
	       id ? "OK" : "FAIL");
	return id ? 0 : -1;
}

static int flash_command(int argc, char **argv)
{
	if (argc < 2)
		return flash_help(argc, argv);
	if (!strcmp(argv[1], "help"))
		return flash_help(argc, argv);
	if (!strcmp(argv[1], "id"))
		return flash_id(argc, argv);
	if (!strcmp(argv[1], "read") || !strcmp(argv[1], "hexdump"))
		return flash_read(argc, argv);
	if (!strcmp(argv[1], "erase"))
		return flash_erase(argc, argv);
	if (!strcmp(argv[1], "write"))
		return flash_write(argc, argv);
	if (!strcmp(argv[1], "test"))
		return flash_test(argc, argv);
	return flash_help(argc, argv);
}

static const struct cli_command flash_cli = {
	.name = "flash",
	.handler = flash_command,
	.help = "flash id|read|hexdump|erase|write|test|help",
};

static void flash_cmd_register(void)
{
	cli_register_command(&flash_cli);
}

APP_INIT_1(flash_cmd_register);

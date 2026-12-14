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
#include "driver_config.h"
#include <string.h>

#define FLASH_LINE 64

const struct device *cli_flash_device(void)
{
	const struct device *dev = device_get_binding("w25q64");
	if (!dev)
		dev = device_get_binding("w25q16");
	return device_is_ready(dev) ? dev : NULL;
}

static const struct flash_api *flash_api_of(const struct device *dev)
{
	return dev && dev->api ? (const struct flash_api *)dev->api : NULL;
}

static int flash_help(int argc, char **argv)
{
	(void)argc;
	(void)argv;
	printf("sf probe|info\n");
	printf("sf id\n");
	printf("sf read <offset> <len>\n");
	printf("sf hexdump <offset> <len>\n");
	printf("sf erase <offset>\n");
	printf("sf write <offset> <byte> [byte ...]\n");
	printf("sf test\n");
	return 0;
}

static int flash_id(int argc, char **argv)
{
	(void)argc;
	(void)argv;
	const struct device *dev = cli_flash_device();
	const struct flash_api *api = flash_api_of(dev);
	if (!api || !api->jedec_id) {
		printf("sf device not available\n");
		return -1;
	}
	uint32_t id = api->jedec_id(dev);
	if (!id || id == 0xffffffU) {
		printf("JEDEC read failed\n");
		return -1;
	}
	printf("JEDEC ID: 0x%06X\n", (unsigned)id);
	return 0;
}

static int flash_read(int argc, char **argv)
{
	if (argc != 3) {
		printf("usage: sf read <offset> <len>\n");
		return -1;
	}
	const struct device *dev = cli_flash_device();
	const struct flash_api *api = flash_api_of(dev);
	if (!api || !api->read) {
		printf("sf device not available\n");
		return -1;
	}
	uint32_t offset;
	if (cli_number(argv[1], 0xffffffU, &offset))
		return -1;
	uint32_t len;
	if (cli_number(argv[2], 4096U, &len))
		return -1;
	const struct flash_config *cfg = dev->config;
	if (!len || offset >= cfg->size || len > cfg->size - offset) {
		printf("invalid read range\n");
		return -1;
	}
	uint8_t buf[FLASH_LINE];
	while (len) {
		uint32_t n = len < sizeof(buf) ? len : sizeof(buf);
		if (api->read(dev, offset, buf, n) != 0) {
			printf("sf read failed\n");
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
	if (argc != 2) {
		printf("usage: sf erase <offset>\n");
		return -1;
	}
	const struct device *dev = cli_flash_device();
	const struct flash_api *api = flash_api_of(dev);
	if (!api || !api->erase_sector) {
		printf("sf device not available\n");
		return -1;
	}
	uint32_t offset;
	if (cli_number(argv[1], 0xffffffU, &offset))
		return -1;
	if (api->erase_sector(dev, offset) != 0) {
		printf("sf erase failed\n");
		return -1;
	}
	printf("erased sector at 0x%08X\n", (unsigned)offset);
	return 0;
}

static int flash_write(int argc, char **argv)
{
	if (argc < 3) {
		printf("usage: sf write <offset> <byte> [byte ...]\n");
		return -1;
	}
	const struct device *dev = cli_flash_device();
	const struct flash_api *api = flash_api_of(dev);
	if (!api || !api->write) {
		printf("sf device not available\n");
		return -1;
	}
	uint32_t offset;
	if (cli_number(argv[1], 0xffffffU, &offset))
		return -1;
	uint8_t buf[FLASH_LINE];
	int n = argc - 2;
	if (n > (int)sizeof(buf) || (uint32_t)n > 0x1000000U - offset) {
		printf("invalid write length\n");
		return -1;
	}
	for (int i = 0; i < n; i++) {
		uint32_t byte;
		if (cli_number(argv[2 + i], 255, &byte))
			return -1;
		buf[i] = (uint8_t)byte;
	}
	if (api->write(dev, offset, buf, (size_t)n) != 0) {
		printf("sf write failed\n");
		return -1;
	}
	printf("wrote %d bytes at 0x%08X\n", n, (unsigned)offset);
	return 0;
}

static int flash_test(int argc, char **argv)
{
	(void)argc;
	(void)argv;
	const struct device *dev = cli_flash_device();
	const struct flash_api *api = flash_api_of(dev);
	if (!api || !api->jedec_id) {
		printf("sf device not available\n");
		return -1;
	}
	uint32_t id = api->jedec_id(dev);
	printf("sf test: JEDEC=0x%06X %s\n", (unsigned)id,
	       id ? "OK" : "FAIL");
	return id ? 0 : -1;
}

static int flash_command(int argc, char **argv)
{
	if (argc < 2)
		return flash_help(argc, argv);
	if (!strcmp(argv[1], "help"))
		return flash_help(argc, argv);
	if (argc == 2 && (!strcmp(argv[1], "probe") || !strcmp(argv[1], "info"))) {
		const struct device *dev = cli_flash_device();
		if (!dev) {
			printf("sf device not available\n");
			return -1;
		}
		const struct flash_config *cfg = dev->config;
		printf("%s bus=%s configured=%lu sector=%lu\n", dev->name, cfg->spi_name,
		       (unsigned long)cfg->size, (unsigned long)cfg->sector_size);
		return flash_id(argc, argv);
	}
	if (!strcmp(argv[1], "id"))
		return flash_id(argc, argv);
	if (!strcmp(argv[1], "read") || !strcmp(argv[1], "hexdump"))
		return flash_read(argc - 1, argv + 1);
	if (!strcmp(argv[1], "erase"))
		return flash_erase(argc - 1, argv + 1);
	if (!strcmp(argv[1], "write"))
		return flash_write(argc - 1, argv + 1);
	if (!strcmp(argv[1], "test"))
		return flash_test(argc, argv);
	return flash_help(argc, argv);
}

static const char *sf_complete(int argc, char **argv, unsigned int index)
{
	static const char *const ops[] = {
		"probe", "info", "id", "test", "read", "hexdump", "write", "erase", "help"
	};
	(void)argv;
	return argc == 1 && index < sizeof(ops) / sizeof(ops[0]) ? ops[index] : NULL;
}

static const struct cli_command sf_cli = {
	.complete = sf_complete,
	.name = "sf",
	.handler = flash_command,
	.help = "sf probe|info|id|test|read|hexdump|write|erase (sf help for arguments)",
};

static void flash_cmd_register(void)
{
	cli_register_command(&sf_cli);
}

APP_INIT_1(flash_cmd_register);

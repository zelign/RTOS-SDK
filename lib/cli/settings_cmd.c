/*
 * Settings shell command, following the Zephyr settings shell command set:
 *   settings list [subtree]
 *   settings read [string|hex] <name>
 *   settings write [string|hex] <name> <value>
 *   settings delete <name>
 * SPDX-License-Identifier: MIT
 */
#include "autoconfig.h"
#include "cli.h"
#include "initcall.h"
#include "settings.h"
#include <stdio.h>
#include <string.h>

#define EQ(a, b) (strcmp((a), (b)) == 0)

enum settings_value_types {
	SETTINGS_VALUE_HEX,
	SETTINGS_VALUE_STRING,
};

static int settings_usage(const char *name)
{
	char *args[] = {"help", (char *)name};
	cli_run_command(2, args);
	return -1;
}

static int settings_ready(void)
{
	if (settings_init() == 0)
		return 0;
	printf("settings unavailable\n");
	return -1;
}

static int settings_parse_type(const char *type, enum settings_value_types *value_type)
{
	if (EQ(type, "string")) {
		*value_type = SETTINGS_VALUE_STRING;
		return 0;
	}
	if (EQ(type, "hex")) {
		*value_type = SETTINGS_VALUE_HEX;
		return 0;
	}
	printf("Invalid type: %s\n", type);
	return -1;
}

static int hex_digit(char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	return -1;
}

static size_t hex2bin(const char *hex, uint8_t *buf, size_t max_len)
{
	size_t len = strlen(hex);
	if (!len || (len & 1U))
		return 0;
	len /= 2;
	if (len > max_len)
		return 0;
	for (size_t i = 0; i < len; ++i) {
		int hi = hex_digit(hex[2 * i]);
		int lo = hex_digit(hex[2 * i + 1]);
		if (hi < 0 || lo < 0)
			return 0;
		buf[i] = (uint8_t)((hi << 4) | lo);
	}
	return len;
}

static void hexdump(const uint8_t *data, size_t len)
{
	for (size_t i = 0; i < len; ++i) {
		if ((i & 15U) == 0)
			printf("%08X:", (unsigned)i);
		printf(" %02X", (unsigned)data[i]);
		if ((i & 15U) == 15U || i + 1 == len)
			printf("\n");
	}
}

struct settings_list_params {
	const char *subtree;
};

static int settings_list_callback(const char *key, const void *value,
				  size_t len, void *arg)
{
	(void)value;
	(void)len;
	struct settings_list_params *params = arg;
	size_t subtree_len = params->subtree ? strlen(params->subtree) : 0;

	if (params->subtree &&
	    (strncmp(key, params->subtree, subtree_len) != 0 ||
	     (key[subtree_len] != '\0' && key[subtree_len] != '/' &&
	      key[subtree_len] != '.')))
		return 0;
	printf("%s\n", key);
	return 0;
}

static int cmd_list(int argc, char **argv)
{
	if (settings_ready())
		return -1;
	struct settings_list_params params = {
		.subtree = argc == 2 ? argv[1] : NULL,
	};
	if (settings_foreach(settings_list_callback, &params) != 0) {
		printf("Failed to load settings\n");
		return -1;
	}
	return 0;
}

static int cmd_read(int argc, char **argv)
{
	if (settings_ready())
		return -1;
	enum settings_value_types type = SETTINGS_VALUE_HEX;
	if (argc > 2 && settings_parse_type(argv[1], &type))
		return -1;
	const char *name = argv[argc - 1];
	uint8_t buffer[CONFIG_SETTINGS_MAX_VALUE_SIZE];
	int len = settings_get(name, buffer, sizeof(buffer));
	if (len < 0) {
		printf("Setting not found\n");
		return -1;
	}
	if (len == 0) {
		printf("Value is empty\n");
		return 0;
	}
	if (type == SETTINGS_VALUE_HEX) {
		hexdump(buffer, (size_t)len);
		return 0;
	}
	for (int i = 0; i < len; ++i) {
		if (buffer[i] < 0x20 || buffer[i] > 0x7e) {
			printf("Value is not a string\n");
			return -1;
		}
	}
	char text[CONFIG_SETTINGS_MAX_VALUE_SIZE + 1];
	memcpy(text, buffer, (size_t)len);
	text[len] = '\0';
	printf("%s\n", text);
	return 0;
}

static int cmd_write(int argc, char **argv)
{
	if (settings_ready())
		return -1;
	enum settings_value_types type = SETTINGS_VALUE_HEX;
	if (argc > 3 && settings_parse_type(argv[1], &type))
		return -1;
	const char *name = argv[argc - 2];
	const char *value = argv[argc - 1];
	uint8_t buffer[CONFIG_SETTINGS_MAX_VALUE_SIZE];
	size_t value_len;
	if (type == SETTINGS_VALUE_HEX) {
		value_len = hex2bin(value, buffer, sizeof(buffer) - 1);
	} else {
		value_len = strlen(value);
		memcpy(buffer, value, value_len < sizeof(buffer) ? value_len : sizeof(buffer));
	}
	if (!value_len || value_len >= CONFIG_SETTINGS_MAX_VALUE_SIZE) {
		printf("Failed to parse value\n");
		return -1;
	}
	if (strlen(name) >= CONFIG_SETTINGS_KEY_SIZE) {
		printf("Key is too long\n");
		return -1;
	}
	if (settings_set(name, buffer, value_len) != 0) {
		printf("Failed to write setting\n");
		return -1;
	}
	return 0;
}

static int cmd_delete(int argc, char **argv)
{
	(void)argc;
	if (settings_ready())
		return -1;
	if (settings_delete(argv[1]) != 0) {
		printf("Failed to delete setting\n");
		return -1;
	}
	return 0;
}

static int settings_command(int argc, char **argv)
{
	if (argc < 2)
		return settings_usage(argv[0]);
	const char *op = argv[1];
	if (EQ(op, "list") && (argc == 2 || argc == 3))
		return cmd_list(argc - 1, argv + 1);
	if (EQ(op, "read") && (argc == 3 || argc == 4))
		return cmd_read(argc - 1, argv + 1);
	if (EQ(op, "write") && (argc == 4 || argc == 5))
		return cmd_write(argc - 1, argv + 1);
	if (EQ(op, "delete") && argc == 3)
		return cmd_delete(argc - 1, argv + 1);
	return settings_usage(argv[0]);
}

static const char *settings_complete(int argc, char **argv, unsigned int index)
{
	(void)argv;
	if (argc == 1) {
		static const char *const ops[] = {
			"list", "read", "write", "delete"
		};
		return index < sizeof(ops) / sizeof(ops[0]) ? ops[index] : NULL;
	}
	return NULL;
}

static const struct cli_command settings_cli = {
	.name = "settings",
	.handler = settings_command,
	.help = "Settings commands\n"
		"settings list [subtree]\n"
		"settings read [string|hex] <name>\n"
		"settings write [string|hex] <name> <value>\n"
		"settings delete <name>",
	.complete = settings_complete,
};

static void settings_cmd_register(void)
{
	cli_register_command(&settings_cli);
}

APP_INIT_1(settings_cmd_register);

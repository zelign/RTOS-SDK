/*
 * Minimal POSIX-thread command shell.  The shell performs console I/O and
 * command dispatch only; it never calls a kernel interface directly.
 * SPDX-License-Identifier: MIT
 */
#include "cli.h"
#include <stdio.h>
#include "posix.h"
#include "system.h"
#include "initcall.h"
#include <string.h>

#define CLI_MAX_COMMANDS 16
#define CLI_LINE_SIZE 128
#define CLI_MAX_ARGS 8

static const struct cli_command *commands[CLI_MAX_COMMANDS];
static int command_count;
static int cli_started;

int cli_register_command(const struct cli_command *command)
{
	if (!command || !command->name || !command->handler ||
	    command_count >= CLI_MAX_COMMANDS)
		return -1;
	commands[command_count++] = command;
	return 0;
}

int cli_run_command(int argc, char **argv)
{
	if (argc < 1)
		return 0;
	for (int i = 0; i < command_count; i++) {
		if (strcmp(commands[i]->name, argv[0]) == 0)
			return commands[i]->handler(argc, argv);
	}
	printf("unknown command: %s\n", argv[0]);
	return -1;
}

static void cli_task(void *arg)
{
	(void)arg;
	char line[CLI_LINE_SIZE];
	char *argv[CLI_MAX_ARGS + 1];
	int argc = 0;
	int len = 0;

	printf("cli> ");
	for (;;) {
		bool valid = TRUE;
		char c = getc_usart1_loop(&valid);
		if (!valid)
			continue;
		if (c == '\r' || c == '\n') {
			putc_usart1('\r');
			putc_usart1('\n');
			line[len] = '\0';
			char *p = line;
			argc = 0;
			while (*p && argc < CLI_MAX_ARGS) {
				while (*p == ' ')
					p++;
				if (!*p)
					break;
				argv[argc++] = p;
				while (*p && *p != ' ')
					p++;
				if (*p)
					*p++ = '\0';
			}
			argv[argc] = NULL;
			if (argc)
				cli_run_command(argc, argv);
			len = 0;
			printf("cli> ");
		} else if ((c == 8 || c == 127) && len > 0) {
			len--;
			putc_usart1('\b');
			putc_usart1(' ');
			putc_usart1('\b');
		} else if (c >= 32 && len < CLI_LINE_SIZE - 1) {
			line[len++] = c;
			putc_usart1(c);
		}
	}
}

static void cli_boot_start(void)
{
	if (cli_started)
		return;
	cli_started = 1;
	pthread_t thread;
	if (pthread_create(&thread, NULL, (void *(*)(void *))cli_task, NULL) == 0)
		pthread_detach(thread);
}

BOOT_INIT_3(cli_boot_start);

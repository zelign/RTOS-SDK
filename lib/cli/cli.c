/*
 * POSIX-thread or bare-metal polling command shell.
 * SPDX-License-Identifier: MIT
 */
#include "cli.h"
#include <stdio.h>
#include "autoconfig.h"
#include "system.h"
#include "device.h"
#include "driver_api.h"
#include <string.h>
#include <stdlib.h>

#define CLI_MAX_COMMANDS 24
#define CLI_LINE_SIZE 128


static const struct cli_command *commands[CLI_MAX_COMMANDS];
static int command_count;
static const struct device *console;
static int discard_line;
static int last_cr;
static char cli_line[CLI_LINE_SIZE];
static int cli_line_len;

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
        if (!strcmp(argv[0], "help")) {
                if (argc == 2) {
                        for (int i = 0; i < command_count; ++i) {
                                if (!strcmp(argv[1], commands[i]->name)) {
                                        printf("%s\n", commands[i]->help ? commands[i]->help : commands[i]->name);
                                        return 0;
                                }
                        }
                        printf("unknown command: %s\n", argv[1]);
                        return -1;
                }
                printf("help  list commands (help <command> for usage)\n");
                for (int i = 0; i < command_count; i++)
                        printf("%s\n", commands[i]->help ? commands[i]->help : commands[i]->name);
                return 0;
        }
        for (int i = 0; i < command_count; i++) {
                if (strcmp(commands[i]->name, argv[0]) == 0) {
                        if (argc == 2 && (!strcmp(argv[1], "-h") || !strcmp(argv[1], "--help"))) {
                                printf("%s\n", commands[i]->help ? commands[i]->help : commands[i]->name);
                                return 0;
                        }
                        return commands[i]->handler(argc, argv);
                }
        }
        printf("unknown command: %s\n", argv[0]);
        return -1;
}

static const char *candidate(int argc, char **argv, unsigned int index)
{
        if (!argc || (argc == 1 && !strcmp(argv[0], "help"))) {
                if (index == 0)
                        return "help";
                return index <= (unsigned int)command_count ?
                       commands[index - 1]->name : NULL;
        }
        for (int i = 0; i < command_count; ++i) {
                const struct cli_command *cmd = commands[i];
                if (cmd->complete && !strcmp(cmd->name, argv[0]))
                        return cmd->complete(argc, argv, index);
        }
        return NULL;
}

/* The console has one reader. Keep the parse copy off small RTOS stacks.
 * Do not tokenize the live input or run a handler while completing. */
static void cli_complete(void)
{
        static char copy[CLI_LINE_SIZE];
        static char *words[CLI_MAX_ARGS];
        int argc = 0;
        cli_line[cli_line_len] = '\0';
        memcpy(copy, cli_line, cli_line_len + 1);
        char *p = copy;
        for (;;) {
                while (*p == ' ')
                        ++p;
                if (argc == CLI_MAX_ARGS)
                        return;
                char *start = p;
                while (*p && *p != ' ')
                        ++p;
                if (!*p) {
                        p = start;
                        break;
                }
                *p++ = '\0';
                words[argc++] = start;
        }
        words[argc] = NULL;
        size_t prefix = strlen(p), common = 0;
        const char *first = NULL, *word;
        unsigned int count = 0;
        for (unsigned int i = 0; (word = candidate(argc, words, i)); ++i) {
                if (strncmp(word, p, prefix))
                        continue;
                if (!count++) {
                        first = word;
                        common = strlen(word);
                } else {
                        size_t n = prefix;
                        while (n < common && first[n] == word[n])
                                ++n;
                        common = n;
                }
        }
        if (!count || common - prefix + (count == 1) >
                      (size_t)(CLI_LINE_SIZE - 1 - cli_line_len)) {
                putc_usart1('\a');
                return;
        }
        for (size_t i = prefix; i < common; ++i) {
                cli_line[cli_line_len++] = first[i];
                putc_usart1(first[i]);
        }
        if (count == 1) {
                cli_line[cli_line_len++] = ' ';
                putc_usart1(' ');
        }
        cli_line[cli_line_len] = '\0';
        if (count > 1) {
                printf("\n");
                for (unsigned int i = 0; (word = candidate(argc, words, i)); ++i)
                        if (!strncmp(word, p, prefix))
                                printf("%s  ", word);
                printf("\ncli> %s", cli_line);
        }
}

static void cli_process_char(int c)
{
        char *argv[CLI_MAX_ARGS + 1];
        int argc = 0;

        if (last_cr && c == '\n') {
                last_cr = 0;
                return;
        }
        last_cr = c == '\r';
        if (c == UART_RX_ERROR) {
                discard_line = 1;
                cli_line_len = 0;
                printf("\nRX overflow or error, press Enter to retry\n");
                return;
        }
        if (c == 3) {
                cli_line_len = discard_line = 0;
                printf("^C\ncli> ");
                return;
        }
        if (c == '\r' || c == '\n') {
                putc_usart1('\r');
                putc_usart1('\n');
                if (discard_line) {
                        cli_line_len = discard_line = 0;
                        printf("line discarded\ncli> ");
                        return;
                }
                cli_line[cli_line_len] = '\0';
                char *p = cli_line;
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
                while (*p == ' ')
                        p++;
                if (*p)
                        printf("too many arguments\n");
                else if (argc)
                        cli_run_command(argc, argv);
                cli_line_len = 0;
                printf("cli> ");
        } else if (discard_line) {
                return;
        } else if ((c == 8 || c == 127) && cli_line_len > 0) {
                cli_line_len--;
                putc_usart1('\b');
                putc_usart1(' ');
                putc_usart1('\b');
        } else if (c == '\t') {
                cli_complete();
        } else if (c >= 32 && c < 127) {
                if (cli_line_len == CLI_LINE_SIZE - 1) {
                        discard_line = 1;
                        return;
                }
                cli_line[cli_line_len++] = c;
                putc_usart1(c);
        }
}

void cli_poll(void)
{
        if (!console)
                return;
        const struct uart_api *uart = console->api;
        for (unsigned int i = 0; i < 128; ++i) {
                int c = uart->getc(console);
                if (c == -1)
                        break;
                cli_process_char(c);
        }
}

void cli_start(void)
{
        if (console)
                return;
        const struct device *dev = device_get_binding("uart1");
        if (!device_is_ready(dev) || !dev->api ||
            !((const struct uart_api *)dev->api)->getc)
                return;
        console = dev;
        printf("cli> ");
}

int cli_number(const char *arg, uint32_t limit, uint32_t *out)
{
	char *end;
	unsigned long value = strtoul(arg, &end, 0);
	if (*arg == '-' || end == arg || *end || value > limit) {
		printf("invalid number: %s\n", arg);
		return -1;
	}
	*out = (uint32_t)value;
	return 0;
}


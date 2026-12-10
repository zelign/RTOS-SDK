/*
 * Minimal POSIX-thread command shell.
 * SPDX-License-Identifier: MIT
 */
#ifndef __CLI_H__
#define __CLI_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*cli_handler_t)(int argc, char **argv);

struct cli_command {
	const char *name;
	cli_handler_t handler;
	const char *help;
};

int cli_register_command(const struct cli_command *command);
int cli_run_command(int argc, char **argv);
void cli_start(void);

#ifdef __cplusplus
}
#endif

#endif

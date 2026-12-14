/*
 * Command shell with POSIX thread or bare-metal polling.
 * SPDX-License-Identifier: MIT
 */
#ifndef __CLI_H__
#define __CLI_H__

#include <stdint.h>
#define CLI_MAX_ARGS 16

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*cli_handler_t)(int argc, char **argv);

/* Return candidate index for the next word, or NULL at the end.
 * argc/argv contain complete words only. Candidates must be stable
 * through both the matching and display passes. */
typedef const char *(*cli_complete_t)(int argc, char **argv, unsigned int index);

struct cli_command {
	const char *name;
	cli_handler_t handler;
	const char *help;
        cli_complete_t complete;
};

int cli_register_command(const struct cli_command *command);
int cli_run_command(int argc, char **argv);
/* Bind the UART once, then poll from the application thread or main loop. */
void cli_start(void);
void cli_poll(void);

int cli_number(const char *arg, uint32_t limit, uint32_t *out);
const struct device *cli_flash_device(void);

#ifdef __cplusplus
}
#endif

#endif

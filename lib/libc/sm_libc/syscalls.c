#include <stdlib.h>
#include <unistd.h>
#include "system.h"
#include <sys/stat.h>
#include "stdarg.h"
#include "sdk_malloc.h"

void *malloc(size_t size)
{
	return sdk_malloc(size);
}

void free(void *ptr)
{
	sdk_free(ptr);
}

void *calloc(size_t nmemb, size_t size)
{
	return sdk_calloc(nmemb, size);
}

void *realloc(void *ptr, size_t size)
{
	return sdk_realloc(ptr, size);
}

int _close(int file)
{
	(void)file;
	return -1;
}

int _fstat(int file, struct stat *st)
{
	(void)file;
	(void)st;
	return -1;
}

int _isatty(int file)
{
	(void)file;
	return 1;
}

int _lseek(int file, int ptr, int dir)
{
	(void)file;
	(void)ptr;
	(void)dir;
	return 0;
}

int _read(int file, char *ptr, int len)
{
	(void)file;
	(void)ptr;
	(void)len;
	return 0;
}

void _exit(int status)
{
	(void)status;
	while (1) {
		;
	}
}

int _kill(int pid, int sig)
{
	(void)pid;
	(void)sig;
	return -1;
}

int _getpid(void)
{
	return 1;
}

int _write(int file, const void *ptr, size_t len)
{
	signed char *px_next = NULL;
	size_t len_r = 0;
	if ((file < 0) || (file == STDIN_FILENO))
		return -1;
	if ((file == STDERR_FILENO) || (file == STDOUT_FILENO)) {
		px_next = (signed char *)ptr;
		while (len-- && *px_next) {
			if (*px_next == '\n')
				putc_usart1('\r');
			putc_usart1(*px_next);
			px_next++;
			len_r++;
		}
	}
	return (int)len_r;
}

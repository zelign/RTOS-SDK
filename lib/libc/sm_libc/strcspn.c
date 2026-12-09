#include <stddef.h>
size_t strcspn(const char *s, const char *reject)
{
	const char *p = s;
	while (*p) {
		const char *r = reject;
		while (*r) {
			if (*r++ == *p)
				return (size_t)(p - s);
		}
		p++;
	}
	return (size_t)(p - s);
}

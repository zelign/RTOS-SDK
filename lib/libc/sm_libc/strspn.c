#include <stddef.h>
size_t strspn(const char *s, const char *accept)
{
	const char *p = s;
	while (*p) {
		const char *a = accept;
		int found = 0;
		while (*a) {
			if (*a++ == *p) {
				found = 1;
				break;
			}
		}
		if (!found)
			break;
		p++;
	}
	return (size_t)(p - s);
}

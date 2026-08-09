#include <stdlib.h>
#include <string.h>

void* srealloc(void* ptr, size_t siz) {
	void* nptr = realloc(ptr, siz);
	if (nptr == NULL) {
		free(ptr);
		return NULL;
	}
	return nptr;
}

#include <string.h>
#include <stdlib.h>

char** canon(char** path) {
	if (path == NULL) return NULL;
	size_t i = 0;
	size_t q = 0;
	char** arr = (char**)calloc(1, sizeof(char*));
	if (!arr) return NULL;
	arr[i] = NULL;
	while (path[q] != NULL) {
		char* p = strdup(path[q]);
		if (strcmp(p, ".") == 0) {
			q++;
			continue;
		} else if (strcmp(p, "..") == 0) {
			q++;
			if (i > 0) {
				i--;
				arr[i] = NULL;
			}
		} else {
			arr = (char**)realloc((void*)arr, (i + 2) * sizeof(char*));
			if (!arr) return NULL;
			arr[i] = strdup(p);
			arr[i+1] = NULL;
			q++;
			i++;
			free(p);
		}
	}
	return arr;
}

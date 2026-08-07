#include <string.h>
#include <stdlib.h>
#include "include/salloc.h"

char** spent(char* dn) {
	if (dn == NULL) return NULL;
	char** arr = (char**)calloc(1, sizeof(char*));
	if (!arr) return NULL;
	char* dnm = strdup(dn);
	char* tk = strtok(dnm, "/");
	size_t q = 0;
	while (tk != NULL) {
		arr = (char**)salloc((void*)arr, (q + 2) * sizeof(char*));
		if (!arr) {
			free(dnm);
			return NULL;
		}
		if (strlen(tk) != 0) {
			arr[q] = strdup(tk);
			arr[q+1] = NULL;
			q++;
		}
		tk = strtok(NULL, "/");
	}
	free(dnm);
	return arr;
}

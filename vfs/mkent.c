#include <string.h>
#include <stdlib.h>

static size_t __entsiz(char** ent) {
	if (ent == NULL) return 0;
	size_t s = 0;
	size_t i = 0;
	while (ent[i] != NULL) {
		s += strlen(ent[i]) + 1;
		i++;
	}
	return s;
}

// note: mkent always assumes root (/).
char* mkent(char** ent) {
	if (ent == NULL) return NULL;
	size_t siz = __entsiz(ent);
	char* ment = (char*)calloc(siz, sizeof(char));
	if (!ment) return NULL;
	size_t i = 0;
	char* ptr = ment;
	while (ent[i] != NULL) {
		*ptr = '/';
		ptr++;
		strcpy(ptr, ent[i]);
		ptr += strlen(ent[i]);
		i++;
	}
	return ment;
}

#include "include/canon.h"
#include "include/spent.h"
#include "include/mkent.h"
#include "include/salloc.h"
#include <stdlib.h>
#include <stddef.h>
#include <string.h>

char** relpathp(char* ent, char* path) {
	if (!ent || !path) return NULL;
	char** ents = spent(ent);
	char** paths = spent(path);
	if (!ents || !paths) return NULL;
	// since we run canon() on the path, execution on the root is advised
	// if relpath* are not running on the root dir of the vfs, a patch might be needed.
	// tip: run relpath once on the root to get the first part and run again to get others.
	char** entp = /* ents; */ canon(ents);
	char** pathp = /* paths; */ canon(paths);
	free(ents);
	free(paths);
	if (!entp || !pathp) return NULL;
	size_t i = 0;
	size_t q = 0;
	size_t ddc = 0;
	char** buf = (char**)calloc(1, sizeof(char*));
	if (!buf) return NULL;
	buf[q] = NULL;
	// pro tip: q is arrlen-1
	int entpend = 0;
	while (pathp[i] != NULL) {
		if (entp[i] == NULL) entpend = 1;
		if (entpend) {
			buf = (char**)salloc((void*)buf, (q + 2) * sizeof(char*));
			if (!buf) return NULL;
			buf[q] = strdup(pathp[i]);
			buf[q+1] = NULL;
			q++;
		} else if ((strcmp(entp[i], pathp[i]) != 0) || (q > 0)) {
			// we don't know about the vfs, the abstraction layer has the job to convert this path.
			buf = (char**)salloc((void*)buf, (q + 2) * sizeof(char*));
			if (!buf) return NULL;
			buf[q] = strdup(pathp[i]);
			buf[q+1] = NULL;
			q++;
			ddc++;
		}
		i++;
	}
	if (ddc) {
		buf = (char**)salloc((void*)buf, (q + 1 + ddc) * sizeof(char*));
		if (!buf) return NULL;
		memmove((char**)&buf[ddc], (char**)&buf[0], (q) * sizeof(char*));
		for (size_t j = 0; j < ddc; j++) {
			buf[j] = strdup("..");
		}
	}
	// the canon() function is made to get the path as slim as possible for the ROOT path.
	// because of this we shouldn't use it here.
	return buf;
}

char** relpathpd(char** entp, char** pathp) {
	if (!entp || !pathp) return NULL;
	char* ent = mkent(entp);
	char* path = mkent(pathp);
	if (!ent || !path) return NULL;
	char** rlp = relpathp(ent, path);
	if (!rlp) return NULL;
	free(ent);
	free(path);
	return rlp;
}

char* relpath(char* ent, char* path) {
	char** pthp = relpathp(ent, path);
	if (!pthp) return NULL;
	char* mkn = mkent(pthp);
	if (!mkn) return NULL;
	free(pthp);
	return mkn;
}

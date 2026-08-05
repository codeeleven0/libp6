#ifndef _VFS_FS_TMPFS_H_
#include "types.h"
vfs_initfn_t tmpfs_init;
vfs_swpfn_t tmpfs_vfswp;

struct fsent {
	int type;
	char** parent; // null if we are / (root)
	char* name;
	void* content;
	/*
	 * cast *content to (unsigned char*) if type is T_FILE, (char**) if type is T_DIR
	 * call the kernel if type is T_PIPE or T_SOCK
	 */

	size_t size;
	int cmode;
	int gid;
	int uid;
};

struct fdent {
	struct fsent* file;
	size_t seekptr;
	int fd;
	int omode;
};

// important: this file is a DRAFT. it has not been finished and may be moved into types.h
#define _VFS_FS_TMPFS_H_
#endif

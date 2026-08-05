#include <stddef.h>
#include "../include/types.h"

static vfsmod_t* glctx = NULL;

/*
 * p6 tmpfs
 * --------
 * void* cptr will be used as the "partition".
 * Mount via: mount -t tmpfs none /tmp
 */

char** tmpfs_readdir(int fd, size_t siz, size_t count);

int tmpfs_open(char* name, int flags);

int tmpfs_close(int fd);

int tmpfs_fchmod(int fd, int mode);

int tmpfs_fchown(int fd, int uid, int gid);

ssize_t tmpfs_read(int fd, void* buf, size_t siz);

ssize_t tmpfs_write(int fd, void* buf, size_t siz);

ssize_t tmpfs_lseek(int fd, ssize_t offset, int whence);

int tmpfs_mkdir(char* dirpath, int flags);

int tmpfs_rmdir(char* dirpath);

int tmpfs_creat(char* name, int flags);

int tmpfs_link(char* old, char* new);

int tmpfs_unlink(char* path);

int tmpfs_symlink(char* old, char* new);

ssize_t tmpfs_readlink(int fd, void* buf, size_t siz);

/*
 * Must-use functions:
 * 	- int vfs_getFd(void);
 *
 * 	- int vfs_partopW(size_t offset, size_t siz, void* buffer);
 *
 * 	- int vfs_partopR(size_t offset, size_t siz, void* buffer);
 *
 * 	- int vfs_partSync(void);
 *
 * These functions will be provided by vfsops_t.
 */

int tmpfs_fisdir(int fd);

int tmpfs_isdir(char* name);

int _tmpfs_initcache(void) {
	// todo: implement
}

int tmpfs_init(vfsmod_t* ctx, vfsops_t* disk) {
	if (ctx == NULL || disk == NULL) return -1;

	if (disk->getFd == NULL) return -1;
	ctx->self = (void*)ctx;
	ctx->vfsdisk = (void*)disk;
	glctx = (vfsmod_t*)(ctx->self);

	ctx->isdir = tmpfs_isdir;
	ctx->fisdir = tmpfs_fisdir;
	ctx->readdir = tmpfs_readdir;
	ctx->open = tmpfs_open;
	ctx->close = tmpfs_close;
	ctx->fchmod = tmpfs_fchmod;
	ctx->fchown = tmpfs_fchown;
	ctx->read = tmpfs_read;
	ctx->write = tmpfs_write;
	ctx->lseek = tmpfs_lseek;
	ctx->mkdir = tmpfs_mkdir;
	ctx->rmdir = tmpfs_rmdir;
	ctx->creat = tmpfs_creat;
	ctx->link = tmpfs_link;
	ctx->unlink = tmpfs_unlink;
	ctx->symlink = tmpfs_symlink;
	ctx->readlink = tmpfs_readlink;
	return _tmpfs_initcache();
}

int tmpfs_vfswp(vfsops_t* disk) {
	// Since cptr is used to keep track of the temporary state, just do minimal check and replace.
	// warning: if cache doesnt match the old format, the behavior is undefined.

	// Keep in mind that the vfsmod_t is a global handle used by all _type_ filesystems on the kernel.
	// Because of that, only the vfsops_t is local.

	if (disk == NULL) return -1;
	if (disk->getFd == NULL) return -1;
	if (disk->cptr == NULL) {
		return _tmpfs_initcache();
	}
	return 0;
}

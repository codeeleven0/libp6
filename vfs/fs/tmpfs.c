#include <stddef.h>
#include <sys/types.h>
#include <stdlib.h>
#include "../include/types.h"

struct fsent {
        int type;
        char** parent; // null if we are / (root)

        char* name;

	char* link; // null if no link
	int linktype; // in ../include../types.h

        void* content;
        /*
         * cast *content to (unsigned char*) if type is T_FILE, (struct fsent**) if type is T_DIR
         * call the kernel if type is T_PIPE, T_SOCK or T_DEV
         */

        size_t size;

        int cmode; // about perms
        int gid;
        int uid;
};

struct fdent {
        struct fsent* file;
        size_t seekptr;
        int fd;
        int omode; // open mode
};

struct tfscache {
        struct fdent** fdents;
        struct fsent** fsents;
};

static vfsmod_t* glctx = NULL;

ssize_t _tmpfs_asiz(void** arr) {
	if (arr == NULL) return -1;
	ssize_t len = 0;
	while (arr[len] != NULL) len++;
	return len;
}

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

ssize_t tmpfs_tell(int fd);

vfsfil_t* tmpfs_gfd(int fd);

int _tmpfs_initcache(void) {
	/*
	 * Cache initialization takes place in creating the / (root).
	 *
	 * The permissions will be equivalent to a+rw(x). The OS may modify this
	 * by utilizing chmod.
	 *
	 * note: the file permissions are handled by the VFS abstraction layer,
	 * or the kernel. We are setting it for the kernel and to fill the structs
	 * because we are running an in-ram filesystem.
	 *
	 */
	if (glctx == NULL) return -1;
	struct tfscache* tfsc = (struct tfscache*)calloc(1, sizeof(struct tfscache));
	struct fsent** fsea = (struct fsent**)calloc(2, sizeof(struct fsent*));
	struct fdent** fdea = (struct fdent**)calloc(1, sizeof(struct fdent*));
	struct fsent* rent = (struct fsent*)calloc(1, sizeof(struct fsent));
	struct fsent** ctnt = (struct fsent**)calloc(1, sizeof(struct fsent*));
	if (tfsc == NULL || fsea == NULL || fdea == NULL || rent == NULL || ctnt == NULL) return -1;
	fsea[0] = rent;
	fsea[1] = NULL;
	fdea[0] = NULL;
	ctnt[0] = NULL;
	tfsc->fsents = fsea;
	tfsc->fdents = fdea;

	rent->type = F_DIR;
	rent->parent = NULL;
	rent->name = strdup("/");
	rent->link = NULL;
	rent->linktype = L_NONE;
	rent->content = ctnt;
	rent->size = 0;
	rent->gid = 0;
	rent->uid = 0;
	rent->cmode = S_IRWXO | S_IRWXU | S_IRWXG;

	glctx->cptr = tfsc;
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
	ctx->gfd = (vfs_gfdfn_t)tmpfs_gfd;
	ctx->tell = tmpfs_tell;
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

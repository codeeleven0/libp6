#include <stddef.h>
#include <sys/types.h>
#include <stdlib.h>
#include <string.h>
#include "../include/types.h"
#include "../include/spent.h"
#include "../include/mkent.h"
#include "../include/canon.h"
#include "../include/relpath.h"
#include "../include/salloc.h"

#warning "this file is not complete"

struct fsent {
        int type;
        void* parent; // null if we are / (root), cast to (struct fsent*)

        char* name; // null if dir
	char** dname; // null if other

	char* link; // null if no link
	int linktype; // in ../include../types.h

        void* content;
        /*
         * cast *content to (unsigned char*) if type is vT_FILE, keep walking if type is vT_DIR
         * call the kernel if type is vT_PIPE, vT_SOCK or vT_DEV
         */

        size_t size; // vT_FILE size in bytes. on files only.

        int cmode; // about perms
        int gid;
        int uid;
	int avail;
};

struct fdent {
        struct fsent* file;
        size_t seekptr; // reset to 0 on close
        int fd; // set to -1 if closed
        int omode; // open mode, set to -1 if closed.
};

struct tfscache {
        struct fdent** fdents;
        struct fsent** fsents;
};

static vfsops_t* glctx = NULL;

ssize_t _tmpfs_sasiz(struct fsent** arr) {
	if (arr == NULL) return -1;
	ssize_t len = 0;
	while (arr[len] != NULL) len++;
	return len;
}

ssize_t _tmpfs_casiz(char** arr) {
        if (arr == NULL) return -1;
        ssize_t len = 0;
        while (arr[len] != NULL) len++;
        return len;
}

struct tfscache* _tmpfs_ctx() {
	if (glctx == NULL) return NULL;
	if (glctx->cptr == NULL) return NULL;
	if (*(glctx->cptr) == NULL) return NULL;
	return (struct tfscache*)(*(glctx->cptr));
}

/*
 * p6 tmpfs
 * --------
 * void* cptr will be used as the "partition".
 * Mount via: mount -t tmpfs none /tmp
 *
 * info: the kernel can only call to change the persistent properties of
 * vT_SOCK, vT_DEV, vT_PIPE. Thus, their write/read etc. calls should fail to protect the fs.
 */

struct fdent* _tmpfs_filebyfd(int fd) {
	// only works on open and available files.
	struct tfscache* ctx = _tmpfs_ctx();
	if (ctx == NULL || ctx->fdents == NULL) return NULL;
	size_t len = 0;
	while (ctx->fdents[len] != NULL) {
		if (ctx->fdents[len]->fd == fd && ctx->fdents[len]->omode != -1 && (
			ctx->fdents[len]->file->avail)) return (struct fdent*)ctx->fdents[len];
	}
	return NULL;
}

int _tmpfs_ifkcall(int ft) {
	switch (ft) {
		case vT_FILE:
		case vT_DIR:
			return 0;
		case vT_PIPE:
		case vT_SOCK:
		case vT_DEV:
			return 1;
		default:
			return 0;
	}
};

char* _tmpfs_gldnm(char** fc) {
	if (fc == NULL) return NULL;
	ssize_t siz = _tmpfs_casiz(fc);
	if (siz == -1) return NULL;
	if (siz == 0) return NULL;
	return strdup(fc[siz-1]);
}

char** tmpfs_readdir(int fd) {
	// kernel appends ., ..
	#warning "tmpfs_readdir is not compatible with the new ABI"
	struct fdent* fil = _tmpfs_filebyfd(fd);
        if (fil == NULL) return NULL;
	if (fil->file->type != vT_DIR) return NULL;
	ssize_t siz = _tmpfs_sasiz((struct fsent**)fil->file->content);
	if (siz == -1) return NULL;
	char** arr = (char**)calloc(1, sizeof(char*));
	if (arr == NULL) return NULL;
	arr[0] = NULL;
	size_t alen = 0;
	struct fsent** ents = (struct fsent**)fil->file->content;
	for (ssize_t i = 0; i < siz; i++) {
		if (ents[i]->avail) {
			arr = salloc((void*)arr, sizeof(char*) * (alen + 2));
			if (arr == NULL) return NULL;
			arr[alen] = _tmpfs_gldnm(ents[i]->dname);
			arr[alen+1] = NULL;
			alen++;
		}
	}
	return (char**)arr;
}

int _tmpfs_arcmp(char** a, char** b){
        // returns 0 on success
        if (a == NULL || b == NULL) return -1;
        if (_tmpfs_casiz(a) != _tmpfs_casiz(b)) return -1;
        size_t s = _tmpfs_casiz(a);
        size_t i = 0;
        while (strcmp(a[i], b[i]) == 0 && i < s) i++;
        if (i == s-1) return 0;
        return -1;
}

struct fsent* _tmpfs_resolv(char* name, int isdir) {
	char** ents = canon(spent(name));
	if (ents == NULL || _tmpfs_casiz(ents) <= 0) return NULL;
	struct tfscache* ctx = _tmpfs_ctx();
	if (ctx == NULL || ctx->fsents == NULL || _tmpfs_sasiz(ctx->fsents) <= 0) return NULL;
	size_t i = 0;
	if (isdir) {
		while (ctx->fsents[i] != NULL) {
			struct fsent* x = ctx->fsents[i];
			if (x->type == vT_DIR && x->dname != NULL && x->avail) {
				if (_tmpfs_arcmp(x->dname, ents) == 0) {
                                        return x;
                                }
			}
			i++;
		}
		return NULL;
	}
	size_t q = _tmpfs_casiz(ents);
	char* fn = strdup(ents[q-1]);
	ents[q-1] = NULL;
	q--;
	while (ctx->fsents[i] != NULL) {
                struct fsent* x = ctx->fsents[i];
                if (x->type != vT_DIR && x->avail) {
                        if (strcmp(x->name, fn) == 0) {
				if (q <= 0 && x->parent == NULL) {
					return x;
				}
				struct fsent* y = ((struct fsent*)x->parent);
				if (y != NULL) {
					if (_tmpfs_arcmp(y->dname, ents) == 0 && y->avail) {
						return x;
					}
				}
                        }
                }
                i++;
        }
        return NULL;
}

int tmpfs_open(char* name, int flags);

int tmpfs_close(int fd) {
	struct fdent* fil = _tmpfs_filebyfd(fd);
	if (fil == NULL) return -1;
	fil->omode = -1;
	fil->seekptr = 0;
	fil->fd = -1;
	return 0;
}

int tmpfs_fchmod(int fd, int mode) {
	struct fdent* fil = _tmpfs_filebyfd(fd);
        if (fil == NULL) return -1;
	fil->file->cmode = mode;
	return 0;
}

int tmpfs_fchown(int fd, int uid, int gid) {
	struct fdent* fil = _tmpfs_filebyfd(fd);
        if (fil == NULL) return -1;
	fil->file->uid = uid;
	fil->file->gid = gid;
	return 0;
}

size_t _tmpfs_nlen(size_t maxsiz, size_t siz) {
	if (siz > maxsiz) return maxsiz;
	return siz;
}

ssize_t tmpfs_read(int fd, void* buf, size_t siz) {
	if (buf == NULL) return -1;
	struct fdent* fil = _tmpfs_filebyfd(fd);
        if (fil == NULL) return -1;
        if (_tmpfs_ifkcall(fil->file->type) || fil->file->type == vT_DIR) return -1;
	if (siz == 0) return 0;
	if (siz < 0) return -1;

	size_t csiz = _tmpfs_nlen(fil->file->size - fil->seekptr - 1, siz);

	memcpy((unsigned char*)buf, (unsigned char*)&fil->file->content[fil->seekptr], csiz);

	fil->seekptr = _tmpfs_nlen(fil->file->size - 1, csiz + fil->seekptr);
	return csiz;
}

ssize_t tmpfs_write(int fd, void* buf, size_t siz) {
	if (buf == NULL) return -1;
	struct fdent* fil = _tmpfs_filebyfd(fd);
        if (fil == NULL) return -1;
        if (_tmpfs_ifkcall(fil->file->type) || fil->file->type == vT_DIR) return -1;
	if (siz == 0) return 0;
	if (siz < 0) return -1;

	void* q = salloc(fil->file->content, ((fil->seekptr + siz + 1) - fil->file->size) * sizeof(char));
	if (q == NULL) return -1;
	fil->file->content = q;

	memcpy((unsigned char*)&fil->file->content[fil->seekptr], (unsigned char*)buf, siz);
	fil->seekptr += siz;
	return siz;
}

ssize_t tmpfs_lseek(int fd, ssize_t offset, int whence) {
	struct fdent* fil = _tmpfs_filebyfd(fd);
        if (fil == NULL) return -1;
	if (_tmpfs_ifkcall(fil->file->type)) return -1;
	size_t cur = fil->seekptr;
	switch(whence) {
		case vSEEK_SET:
			if (offset < fil->file->size && offset >= 0) {
				fil->seekptr = offset;
				return fil->seekptr;
			} else return -1;
		case vSEEK_END:
			fil->seekptr = fil->file->size - 1;
			return fil->seekptr;
		case vSEEK_CUR:
			if ((cur + offset) < fil->file->size && (cur + offset) >= 0) {
				fil->seekptr = cur + offset;
				return fil->seekptr;
			} else return -1;
		default:
			return -1;
	}
	return -1;
}

int tmpfs_mkdir(char* dirpath, int flags);

int tmpfs_rmdir(char* dirpath);

int tmpfs_creat(char* name, int flags);

int tmpfs_link(char* old, char* new);

int tmpfs_unlink(char* path);

int tmpfs_symlink(char* old, char* new);

ssize_t tmpfs_readlink(int fd, void* buf, size_t siz) {
	if (buf == NULL) return -1;
	struct fdent* fil = _tmpfs_filebyfd(fd);
        if (fil == NULL) return -1;
	char* lbuf = (char*)buf;
	if (fil->file->linktype != vL_NONE) {
		ssize_t ll = strnlen(fil->file->link, siz);
		strncpy(lbuf, fil->file->link, ll);
		return ll;
	} else return -1;
}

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

int tmpfs_fisdir(int fd) {
	struct fdent* fil = _tmpfs_filebyfd(fd);
        if (fil == NULL) return -1;
	return fil->file->type == vT_DIR;
}

int tmpfs_isdir(char* name);

size_t tmpfs_tell(int fd) {
	struct fdent* fil = _tmpfs_filebyfd(fd);
        if (fil == NULL) return -1;
	return fil->seekptr;
}

vfsfil_t* tmpfs_gfd(int fd) {
	struct fdent* fil = _tmpfs_filebyfd(fd);
        if (fil == NULL) return NULL;
	vfsfil_t* fst = (vfsfil_t*)calloc(1, sizeof(vfsfil_t));
	if (fst == NULL) return NULL;
	fst->mod = fil->file->cmode;
	fst->uid = fil->file->uid;
	fst->gid = fil->file->gid;
	fst->ltype = fil->file->linktype;
	fst->type = fil->file->type;
	return fst;
}

int _tmpfs_initcache(void) {
	/*
	 * Cache initialization takes place in creating the / (root).
	 *
	 * The permissions will be equivalent to a+rw(x). The OS may modify this
	 * by utilizing chmod.
	 *
	 * note: the file permissions are handled by the VFS abstraction layer,
	 * or the kernel. We are setting it for the kernel and to fill the structs
	 * and also because we are running an in-ram filesystem.
	 *
	 * info: the signatures include the mode flags etc. for filesystems
	 * that require this or filesystems that are persistent.
	 *
	 * warning: persistent filesystems must save the modes.
	 *
	 */
	if (glctx == NULL) return -1;
	if (glctx->cptr == NULL) return -1;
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

	rent->type = vT_DIR;
	rent->parent = NULL;
	rent->avail = 1;
	rent->name = NULL;
	rent->dname = spent("/");
	rent->link = NULL;
	rent->linktype = vL_NONE;
	rent->content = ctnt;
	rent->size = 0;
	rent->gid = 0;
	rent->uid = 0;
	rent->cmode = vS_IRWXO | vS_IRWXU | vS_IRWXG;

	*(glctx->cptr) = (void*)tfsc;
	return 0;
}

int tmpfs_init(vfsmod_t* ctx, vfsops_t* disk) {
	if (ctx == NULL || disk == NULL) return -1;

	if (disk->getFd == NULL) return -1;
	ctx->self = (void*)ctx;
	ctx->vfsdisk = (void*)disk;
	glctx = (vfsops_t*)disk;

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
	if (disk->cptr == NULL) return -1;
	if (((void*)*(disk->cptr)) == NULL) {
		return _tmpfs_initcache();
	}
	return -1;
}

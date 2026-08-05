#ifndef _VFS_TYPES_H_
#include <stddef.h>

/*
 * Important notes:
 * - chdir/getcwd etc. functions are handled by the VFS abstraction layer.
 * - The VFS fsmod implementer must request file descriptors by calling the abstraction layer.
 */

/*
 * A side note to vfs_readdir since it is _not_ close to other implementations:
 *  - The function should return subdirectories when (int)fd is pointing to a directory.
 *  - It should return a char** containing siz times char*s containing count bytes (with the NUL terminator).
 */

// vfs_readdir(int fd, size_t siz, size_t count);
typedef char**(*vfs_readdirfn_t)(int, size_t, size_t);

// vfs_open(char* name, int flags);
typedef int(*vfs_openfn_t)(char*, int);

// vfs_close(int fd);
typedef int(*vfs_closefn_t)(int);

// vfs_fchmod(int fd, int mode);
typedef int(*vfs_fchmodfn_t)(int, int);

// vfs_fchown(int fd, int uid, int gid);
typedef int(*vfs_fchownfn_t)(int, int, int);

// vfs_read(int fd, void buf[siz], size_t siz);
typedef ssize_t(*vfs_readfn_t)(int, void*, size_t);

// vfs_write(int fd, void buf[siz], size_t siz);
typedef vfs_readfn_t vfs_writefn_t;

// vfs_lseek(int fd, ssize_t offset, int whence);
typedef ssize_t(*vfs_lseekfn_t)(int, ssize_t, int);

// vfs_mkdir(char* dirpath, int flags);
typedef vfs_openfn_t vfs_mkdirfn_t;

// vfs_rmdir(char* dirpath);
typedef int(*vfs_rmdirfn_t)(char*);

// vfs_creat(char* name, int flags);
typedef vfs_openfn_t vfs_creatfn_t;

// vfs_link(char* old, char* new);
typedef int(*vfs_linkfn_t)(char*, char*);

// vfs_unlink(char* path);
typedef int(*vfs_unlinkfn_t)(char*);

// vfs_symlink(char* old, char* new);
typedef int(*vfs_symlinkfn_t)(char*, char*);

// vfs_readlink(int fd, void buf[siz], size_t siz);
typedef ssize_t(*vfs_readlinkfn_t)(int, void*, size_t);

// vfs_getFd();
typedef int(*vfs_getfdfn_t)();

// vfs_partopW(size_t offset, size_t siz, void buffer[siz]);
// vfs_partopR(size_t offset, size_t siz, void buffer[siz]);
typedef int(*vfs_partoprwfn_t)(size_t, size_t, void*);

// vfs_partSync();
typedef int(*vfs_partsyncfn_t)();

// vfs_fisdir(int fd);
typedef int(*vfs_fisdirfn_t)(int);

// vfs_isdir(char* name);
typedef int(*vfs_isdirfn_t)(char*);

typedef struct {
	void* self;
	void* vfsdisk;
	char fs_info[32];
	vfs_isdirfn_t isdir;
	vfs_fisdirfn_t fisdir;
	vfs_readdirfn_t readdir;
	vfs_openfn_t open;
	vfs_closefn_t close;
	vfs_fchmodfn_t fchmod;
	vfs_fchown_t fchown;
	vfs_readfn_t read;
	vfs_writefn_t write;
	vfs_lseekfn_t lseek;
	vfs_mkdirfn_t mkdir;
	vfs_rmdirfn_t rmdir;
	vfs_creatfn_t creat;
	vfs_linkfn_t link;
	vfs_unlinkfn_t unlink;
	vfs_symlinkfn_t symlink;
	vfs_readlinkfn_t readlink;
} vfsmod_t;

typedef struct {
	vfs_partoprwfn_t partopW;
	vfs_partoprwfn_t partopR;
	vfs_partsyncfn_t sync;
	vfs_getfdfn_t getFd;
	void* cptr;
} vfsops_t;

// vfs_init(vfsmod_t* ctx, vfsops_t* disk);
typedef int(*vfs_initfn_t)(vfsmod_t*, vfsops_t*);

// vfswp(vfsops_t* disk);
typedef int(*vfs_swpfn_t)(vfsops_t*);

/*
 * More notes about VFS module implementation.
 * vfs_init should be called with;
 *  - vfsmod_t allocated but NOT initialized.
 *  - vfsops_t allocated AND initialized.
 * vfs_init must;
 *  - initialize void* self using the address provided in the argument with type vfsmod_t*.
 *  - initialize void* vfsdisk using the address provided in the argument with type vfsops_t*.
 * It's the VFS abstraction layer's job to keep track of partitions and filesystems.
 * EXCEPTION: VFS module must save the filled and initialized vfsmod_t* buffer and should NOT proceed if
 *  - void self* or/and void vfsdisk* is NULL
 * When vfsops_t* field is NULL, only fill the fs_info[32] if possible.
 * To make the module read other disks than the first one initialized, one must call the 'vfswp' function of the module.
 *  - vfswp should validate the next disk and sets NULL state if the disk is bad. Otherwise vfsdisk will point to the disk.
 *  - The module must use the vfsops_t*->cptr to store its caches. cptr is NOT allocated and NOT initialized.
 *  - vfswp should ignore the call if the pointer to the vfsops_t matches the old one.
 * When mounting disk 'none' to a filesystem, the struct must be allocated and the function pointers must be set to NULL.
 * If vfswp's vfsops_t* is NULL the behavior is undefined.
 */

#define _VFS_TYPES_H_
#endif

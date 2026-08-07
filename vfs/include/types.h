#ifndef _VFS_TYPES_H_
#include <sys/types.h>
#include <stddef.h>

typedef ssize_t off_t;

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

// vfs_readdir(int fd);
typedef char**(*vfs_readdirfn_t)(int);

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

// vfs_getFd(void);
typedef int(*vfs_getfdfn_t)(void);

// vfs_partopW(size_t offset, size_t siz, void buffer[siz]);
// vfs_partopR(size_t offset, size_t siz, void buffer[siz]);
typedef int(*vfs_partoprwfn_t)(size_t, size_t, void*);

// vfs_partSync(void);
typedef int(*vfs_partsyncfn_t)(void);

// vfs_fisdir(int fd);
typedef int(*vfs_fisdirfn_t)(int);

// vfs_isdir(char* name);
typedef int(*vfs_isdirfn_t)(char*);

// vfs_gfd(int fd);
typedef void* /* actually vfsfil_t* */ (*vfs_gfdfn_t)(int);

// vfs_tell(int fd);
typedef size_t(*vfs_tellfn_t)(int);

typedef struct {
	void* self;
	void* vfsdisk;

	vfs_isdirfn_t isdir;
	vfs_fisdirfn_t fisdir;
	vfs_readdirfn_t readdir;
	vfs_openfn_t open;
	vfs_closefn_t close;
	vfs_fchmodfn_t fchmod;
	vfs_fchownfn_t fchown;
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
	vfs_gfdfn_t gfd;
	vfs_tellfn_t tell;
} vfsmod_t;

typedef struct {
	vfs_partoprwfn_t partopW;
	vfs_partoprwfn_t partopR;
	vfs_partsyncfn_t sync;
	vfs_getfdfn_t getFd;
	void** cptr;
} vfsops_t;

typedef struct {
	int mod;
	int uid;
	int gid;
	int ltype;
	int type;
} vfsfil_t;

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
 *
 * To make the module read other disks than the first one initialized, one must call the 'vfswp' function of the module.
 *  - vfswp should validate the next disk and sets NULL state if the disk is bad. Otherwise vfsdisk will point to the disk.
 *  - The module must use the vfsops_t*->cptr to store its caches. cptr is NOT allocated and NOT initialized.
 *  - vfswp should ignore the call if the pointer to the vfsops_t matches the old one.
 * When mounting disk 'none' to a filesystem, the struct must be allocated and the function pointers (except getFd) must be set to NULL.
 * If vfswp's vfsops_t* is NULL the behavior is undefined.
 */

enum seek_types {
	vSEEK_SET = 0,
	vSEEK_CUR,
	vSEEK_END
};

#define _VFS_NF(q) ((int)((int)1 << q))

enum open_flags {
	vO_RDONLY = _VFS_NF(0),
	vO_WRONLY = _VFS_NF(1),
	vO_RDWR = _VFS_NF(2),

	vO_APPEND = _VFS_NF(3),
	vO_CREAT = _VFS_NF(4),
	vO_DSYNC = _VFS_NF(5),
	vO_DIRECTORY = _VFS_NF(6),
	vO_NOFOLLOW = _VFS_NF(7),
	vO_EXEC = _VFS_NF(8),
	vO_EXCL = _VFS_NF(9),
	vO_SYNC = _VFS_NF(10),
	vO_TRUNC = _VFS_NF(11)
};

// not really standard but fs implementations may require it
// as a mode argument so _VFS_NF is used for ORing.
enum file_types {
	vT_DEV = _VFS_NF(12),
	vT_FILE = _VFS_NF(13),
	vT_SOCK = _VFS_NF(14),
	vT_DIR = _VFS_NF(15),
	vT_PIPE = _VFS_NF(16)
};

enum file_perms {
	vS_IRWXU = _VFS_NF(17),
	vS_IRUSR = _VFS_NF(18),
	vS_IWUSR = _VFS_NF(19),
	vS_IXUSR = _VFS_NF(20),
	vS_IRWXG = _VFS_NF(21),
	vS_IRGRP = _VFS_NF(22),
	vS_IWGRP = _VFS_NF(23),
	vS_IXGRP = _VFS_NF(24),
	vS_IRWXO = _VFS_NF(25),
	vS_IROTH = _VFS_NF(26),
	vS_IXOTH = _VFS_NF(27),
	vS_IWOTH = _VFS_NF(28)
};

#undef _VFS_NF

// not ORed so enum doesn't need _VFS_NF helper.
enum link_types {
	vL_NONE = 0,
	vL_LINK,
	vL_SYM
};

#define _VFS_TYPES_H_
#endif

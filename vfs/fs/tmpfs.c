#include <stddef.h>
#include "../include/types.h"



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

// int vfs_getFd();

// int vfs_partopW(size_t offset, size_t siz, void* buffer);

// int vfs_partopR(size_t offset, size_t siz, void* buffer);

// int vfs_partSync();

int tmpfs_fisdir(int fd);

int tmpfs_isdir(char* name);

int tmpfs_init(vfsmod_t* ctx, vfsops_t* disk);

int tmpfs_vfswp(vfsops_t* disk);

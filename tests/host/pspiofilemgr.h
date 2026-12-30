#ifndef TEST_PSP_IO_FILE_MANAGER_H
#define TEST_PSP_IO_FILE_MANAGER_H

#define PSP_O_RDONLY 1
#define PSP_O_WRONLY 2
#define PSP_O_RDWR 3
#define PSP_O_CREAT 0x200
#define PSP_O_TRUNC 0x400
#define PSP_O_EXCL 0x800
int sceIoOpen(const char *path, int flags, int mode);
int sceIoClose(int fd);
int sceIoRead(int fd, void *buffer, int size);
int sceIoWrite(int fd, const void *buffer, int size);
int sceIoLseek32(int fd, int offset, int origin);
int sceIoRename(const char *from, const char *to);
int sceIoRemove(const char *path);

#endif

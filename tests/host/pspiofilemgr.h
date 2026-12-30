#ifndef TEST_PSP_IO_FILE_MANAGER_H
#define TEST_PSP_IO_FILE_MANAGER_H

#define PSP_O_RDWR 2
#define PSP_O_CREAT 0x200
int sceIoOpen(const char *path, int flags, int mode);
int sceIoClose(int fd);
int sceIoRead(int fd, void *buffer, int size);
int sceIoWrite(int fd, const void *buffer, int size);
int sceIoLseek32(int fd, int offset, int origin);

#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#include "config.h"
#include "pspiofilemgr.h"

int sceIoOpen(const char *path, int flags, int mode) {
    (void)flags; (void)mode;
    return _open(path, _O_RDWR | _O_CREAT | _O_BINARY, _S_IREAD | _S_IWRITE);
}
int sceIoClose(int fd) { return _close(fd); }
int sceIoRead(int fd, void *buffer, int size) { return _read(fd, buffer, size); }
int sceIoWrite(int fd, const void *buffer, int size) { return _write(fd, buffer, size); }
int sceIoLseek32(int fd, int offset, int origin) { return (int)_lseek(fd, offset, origin); }

static void require_string(const char *actual, const char *expected, const char *name) {
    if (!actual || strcmp(actual, expected) != 0) {
        fprintf(stderr, "FAIL %s: expected %s, got %s\n", name, expected, actual ? actual : "NULL");
        exit(1);
    }
}

int main(int argc, char **argv) {
    char long_name[101];
    char prefix[64];
    FILE *file;
    cfgFile *config;
    if (argc == 3) {
        config = cfgOpen(argv[1]);
        if (!config) return 2;
        require_string(cfgGetString(config, "SETTINGS", "sensitivity", "missing"), "100", "distributed sensitivity");
        require_string(cfgGetString(config, "VSH", "remap", "missing"), "2", "distributed VSH remap");
        puts("PASS distributed ini");
        return 0;
    }
    if (argc != 2) return 2;
    memset(long_name, 'a', 100); long_name[100] = '\0';
    memset(prefix, 'a', 63); prefix[63] = '\0';
    file = fopen(argv[1], "wb");
    if (!file) return 2;
    fprintf(file, "[%s]\nwrong = 1\n[SETTINGS]\n%s = wrong\nvalid = 42\n%s = boundary\n", long_name, long_name, prefix);
    fclose(file);
    config = cfgOpen(argv[1]);
    if (!config) return 2;
    require_string(cfgGetString(config, prefix, "wrong", "missing"), "missing", "oversized section");
    require_string(cfgGetString(config, "SETTINGS", prefix, "missing"), "boundary", "oversized key and 63-character boundary");
    require_string(cfgGetString(config, "SETTINGS", "valid", "missing"), "42", "valid entry after oversized input");
    puts("PASS config read regression");
    return 0;
}

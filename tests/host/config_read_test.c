#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#include "config.h"
#include "pspiofilemgr.h"

static int open_count;
static int fail_open;
static int fail_read_after = -1;
static int fail_seek;
int sceIoOpen(const char *path, int flags, int mode) {
    (void)flags; (void)mode;
    if (fail_open) return -1;
    int fd = _open(path, _O_RDWR | _O_CREAT | _O_BINARY, _S_IREAD | _S_IWRITE);
    if (fd >= 0) open_count++;
    return fd;
}
int sceIoClose(int fd) { int result = _close(fd); if (!result) open_count--; return result; }
int sceIoRead(int fd, void *buffer, int size) {
    if (fail_read_after == 0) return -1;
    if (fail_read_after > 0) {
        if (size > fail_read_after) size = fail_read_after;
        fail_read_after -= size;
    }
    return _read(fd, buffer, size);
}
int sceIoWrite(int fd, const void *buffer, int size) { return _write(fd, buffer, size); }
int sceIoLseek32(int fd, int offset, int origin) { return fail_seek ? -1 : (int)_lseek(fd, offset, origin); }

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
    for (int i = 0; i < 127; ++i) fputc('x', file);
    fprintf(file, "phantom = invalid\nmodes = 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16\ninvalid = abc\nhuge = 9999999999999999999\nbadlist = 1,nope,3\nfinal = 99");
    fclose(file);
    config = cfgOpen(argv[1]);
    if (!config) return 2;
    require_string(cfgGetString(config, prefix, "wrong", "missing"), "missing", "oversized section");
    require_string(cfgGetString(config, "SETTINGS", prefix, "missing"), "boundary", "oversized key and 63-character boundary");
    require_string(cfgGetString(config, "SETTINGS", "valid", "missing"), "42", "valid entry after oversized input");
    require_string(cfgGetString(config, "SETTINGS", "phantom", "missing"), "missing", "overlong line must not become another entry");
    require_string(cfgGetString(config, "SETTINGS", "final", "missing"), "99", "final line without newline");
    if (cfgGetInt(config, "SETTINGS", "invalid", 73) != 73 ||
        cfgGetInt(config, "SETTINGS", "huge", 73) != 73) {
        fprintf(stderr, "FAIL invalid integer fallback\n"); return 1;
    }
    {
        int count = 0;
        int fallback[] = { 99 };
        int *values = cfgGetIntv(config, "SETTINGS", "modes", fallback, &count);
        if (count != 16 || values[0] != 0 || values[15] != 15) {
            fprintf(stderr, "FAIL bounded integer vector: count %d\n", count);
            return 1;
        }
        count = 1;
        values = cfgGetIntv(config, "SETTINGS", "badlist", fallback, &count);
        if (values != fallback || count != 1) {
            fprintf(stderr, "FAIL invalid integer vector fallback\n"); return 1;
        }
    }
    if (cfgSetString(config, "SETTINGS", "valid", "43") != 0) return 1;
    require_string(cfgGetString(config, "SETTINGS", "valid", "missing"), "43", "saved entry");
    require_string(cfgGetString(config, "SETTINGS", "final", "missing"), "99", "final entry after save");
    if (cfgSetString(config, "SETTINGS", "valid", "43") != 0 || open_count != 0) {
        fprintf(stderr, "FAIL unchanged save leaked descriptor\n"); return 1;
    }
    fail_open = 1;
    require_string(cfgGetString(config, "SETTINGS", "valid", "missing"), "missing", "failed open default");
    if (cfgSetString(config, "SETTINGS", "valid", "44") != -1) {
        fprintf(stderr, "FAIL failed open save\n"); return 1;
    }
    fail_open = 0;
    file = fopen(argv[1], "wb");
    if (!file) return 2;
    fputs("[SETTINGS]\nvalid = fresh\n", file);
    fclose(file);
    config = cfgOpen(argv[1]);
    if (!config) return 2;
    require_string(cfgGetString(config, "SETTINGS", "valid", "missing"), "fresh", "reopen after file replacement");
    fail_read_after = 20;
    require_string(cfgGetString(config, "SETTINGS", "valid", "missing"), "missing", "read error must not return partial value");
    fail_read_after = 20;
    if (cfgSetString(config, "SETTINGS", "valid", "damaged") != -1) {
        fprintf(stderr, "FAIL save after read error\n"); return 1;
    }
    fail_read_after = -1;
    require_string(cfgGetString(config, "SETTINGS", "valid", "missing"), "fresh", "read after transient error");
    fail_seek = 1;
    require_string(cfgGetString(config, "SETTINGS", "valid", "missing"), "missing", "failed seek default");
    if (cfgSetString(config, "SETTINGS", "valid", "damaged") != -1) {
        fprintf(stderr, "FAIL save after seek error\n"); return 1;
    }
    fail_seek = 0;
    require_string(cfgGetString(config, "SETTINGS", "valid", "missing"), "fresh", "read after seek error");
    puts("PASS config read regression");
    return 0;
}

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
static int fail_write_after = -1;
static int fail_rename_at = -1;
static int rename_count;
int sceIoOpen(const char *path, int flags, int mode) {
    (void)mode;
    if (fail_open) return -1;
    int options = _O_BINARY | ((flags & PSP_O_RDWR) == PSP_O_RDWR ? _O_RDWR : (flags & PSP_O_WRONLY ? _O_WRONLY : _O_RDONLY));
    if (flags & PSP_O_CREAT) options |= _O_CREAT;
    if (flags & PSP_O_EXCL) options |= _O_EXCL;
    if (flags & PSP_O_TRUNC) options |= _O_TRUNC;
    int fd = _open(path, options, _S_IREAD | _S_IWRITE);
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
int sceIoWrite(int fd, const void *buffer, int size) {
    if (fail_write_after == 0) return -1;
    if (fail_write_after > 0 && size > fail_write_after) size = fail_write_after;
    int result = _write(fd, buffer, size);
    if (fail_write_after > 0 && result > 0) fail_write_after -= result;
    return result;
}
int sceIoRename(const char *from, const char *to) {
    if (++rename_count == fail_rename_at) return -1;
    return rename(from, to);
}
int sceIoRemove(const char *path) { return remove(path); }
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
    fprintf(file, "phantom = invalid\nmodes = 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16\ninvalid = abc\nhuge = 9999999999999999999\nbadlist = 1,nope,3\ndecimal = 3.25\nscientific = 1.5e1\nnegative = -0.5\nbadfloat = 3x\nbadexp = 1e+\nlongexp = 1e0001\nfloatoverflow = 9999999999999999999\nfinal = 99");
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
    if (cfgGetFloat(config, "SETTINGS", "decimal", 7.0f) != 3.25f ||
        cfgGetFloat(config, "SETTINGS", "scientific", 7.0f) != 15.0f ||
        cfgGetFloat(config, "SETTINGS", "negative", 7.0f) != -0.5f ||
        cfgGetFloat(config, "SETTINGS", "badfloat", 7.0f) != 7.0f ||
        cfgGetFloat(config, "SETTINGS", "badexp", 7.0f) != 7.0f ||
        cfgGetFloat(config, "SETTINGS", "longexp", 7.0f) != 7.0f ||
        cfgGetFloat(config, "SETTINGS", "floatoverflow", 7.0f) != 7.0f) {
        fprintf(stderr, "FAIL floating point validation\n"); return 1;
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
    fail_write_after = 3;
    if (cfgSetString(config, "SETTINGS", "valid", "new-value") != -1) {
        fprintf(stderr, "FAIL partial write must fail\n"); return 1;
    }
    fail_write_after = -1;
    require_string(cfgGetString(config, "SETTINGS", "valid", "missing"), "fresh", "partial write preserves original");
    file = fopen(argv[1], "rb");
    if (!file) return 2;
    { char contents[128] = {0}; fread(contents, 1, sizeof(contents)-1, file); fclose(file);
      require_string(contents, "[SETTINGS]\nvalid = fresh\n", "partial write preserves all bytes"); }
    fail_write_after = 28;
    if (cfgSetString(config, "SETTINGS", "valid", "new-value") != -1) {
        fprintf(stderr, "FAIL partial working-file write must fail\n"); return 1;
    }
    fail_write_after = -1;
    require_string(cfgGetString(config, "SETTINGS", "valid", "missing"), "fresh", "working-file write preserves original");
    rename_count = 0; fail_rename_at = 2;
    if (cfgSetString(config, "SETTINGS", "valid", "new-value") != -1) {
        fprintf(stderr, "FAIL replacement failure must fail\n"); return 1;
    }
    fail_rename_at = -1;
    require_string(cfgGetString(config, "SETTINGS", "valid", "missing"), "fresh", "replacement failure preserves original");
    file = fopen(argv[1], "rb");
    if (!file) return 2;
    { char contents[128] = {0}; fread(contents, 1, sizeof(contents)-1, file); fclose(file);
      require_string(contents, "[SETTINGS]\nvalid = fresh\n", "failed replacement preserves all bytes"); }
    if (cfgSetString(config, "SETTINGS", "valid", "new-value") != 0) return 1;
    require_string(cfgGetString(config, "SETTINGS", "valid", "missing"), "new-value", "successful replacement");
    rename_count = 0; fail_rename_at = 3;
    if (cfgSetString(config, "SETTINGS", "valid", "1") != -1) {
        fprintf(stderr, "FAIL shrinking replacement failure must fail\n"); return 1;
    }
    fail_rename_at = -1;
    require_string(cfgGetString(config, "SETTINGS", "valid", "missing"), "new-value", "shrinking failure preserves original");
    if (cfgSetString(config, "SETTINGS", "valid", "1") != 0) return 1;
    file = fopen(argv[1], "rb");
    if (!file) return 2;
    { char contents[128] = {0}; fread(contents, 1, sizeof(contents)-1, file); fclose(file);
      require_string(contents, "[SETTINGS]\nvalid = 1\n", "shorter replacement truncates old bytes"); }
    {
        char backup[160];
        snprintf(backup, sizeof(backup), "%s.bak", argv[1]);
        if (rename(argv[1], backup) != 0) return 1;
        config = cfgOpen(argv[1]);
        if (!config) return 1;
        require_string(cfgGetString(config, "SETTINGS", "valid", "missing"), "1", "recover interrupted replacement");
    }
    /* Prefix section/key collision & missing trailing newline append checks */
    file = fopen(argv[1], "wb");
    if (!file) return 2;
    fputs("[S]\nonly = 1\n[SETTINGS]\nremap = 2\nremapmodes = 0,2", file);
    fclose(file);
    config = cfgOpen(argv[1]);
    if (!config) return 2;
    require_string(cfgGetString(config, "S", "only", "missing"), "1", "short section [S]");
    require_string(cfgGetString(config, "SETTINGS", "remap", "missing"), "2", "prefix key remap");
    if (cfgSetString(config, "S", "added", "7") != 0) return 1;
    require_string(cfgGetString(config, "S", "added", "missing"), "7", "added key in [S]");
    require_string(cfgGetString(config, "SETTINGS", "remap", "missing"), "2", "remap intact after [S] add");
    if (cfgSetString(config, "SETTINGS", "remapmodes", "0,1") != 0) return 1;
    require_string(cfgGetString(config, "SETTINGS", "remap", "missing"), "2", "remap not overwritten by remapmodes");
    require_string(cfgGetString(config, "SETTINGS", "remapmodes", "missing"), "0,1", "remapmodes updated");
    if (cfgSetString(config, "SETTINGS", "tailkey", "ok") != 0) return 1;
    require_string(cfgGetString(config, "SETTINGS", "remapmodes", "missing"), "0,1", "remapmodes intact after EOF append");
    require_string(cfgGetString(config, "SETTINGS", "tailkey", "missing"), "ok", "tailkey appended cleanly after no-newline EOF");
    if (open_count != 0) { fprintf(stderr, "FAIL leaked descriptors: %d\n", open_count); return 1; }
    puts("PASS config read regression");
    return 0;
}

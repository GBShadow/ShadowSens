#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#include "config.h"
#include "save_config.h"
#include "pspiofilemgr.h"

static int open_count;
static int fail_write_after = -1;
static int fail_rename_mode = 0; /* 1: target->bak, 2: tmp->target, 3: tmp->target & bak->target */

static int ends_with(const char *s, const char *suffix) {
    size_t slen = strlen(s), suflen = strlen(suffix);
    return slen >= suflen && strcmp(s + slen - suflen, suffix) == 0;
}

int sceIoOpen(const char *path, int flags, int mode) {
    (void)mode;
    int options = _O_BINARY | ((flags & PSP_O_RDWR) == PSP_O_RDWR ? _O_RDWR : (flags & PSP_O_WRONLY ? _O_WRONLY : _O_RDONLY));
    if (flags & PSP_O_CREAT) options |= _O_CREAT;
    if (flags & PSP_O_EXCL) options |= _O_EXCL;
    if (flags & PSP_O_TRUNC) options |= _O_TRUNC;
    int fd = _open(path, options, _S_IREAD | _S_IWRITE);
    if (fd >= 0) open_count++;
    return fd;
}
int sceIoClose(int fd) {
    int result = _close(fd);
    if (result == 0) open_count--;
    return result;
}
int sceIoRead(int fd, void *buffer, int size) { return _read(fd, buffer, size); }
static int total_writes;
int sceIoWrite(int fd, const void *buffer, int size) {
    total_writes += size;
    if (fail_write_after == 0) return -1;
    if (fail_write_after > 0) {
        if (size > fail_write_after) size = fail_write_after;
        int result = _write(fd, buffer, size);
        if (result > 0) fail_write_after -= result;
        return result;
    }
    return _write(fd, buffer, size);
}
int sceIoRename(const char *from, const char *to) {
    if (fail_rename_mode == 1 && ends_with(to, ".bak")) return -1;
    if ((fail_rename_mode == 2 || fail_rename_mode == 3) && ends_with(from, ".tmp")) return -1;
    if (fail_rename_mode == 3 && ends_with(from, ".bak")) return -1;
    return rename(from, to);
}
int sceIoRemove(const char *path) { return remove(path); }
int sceIoLseek32(int fd, int offset, int origin) { return (int)_lseek(fd, offset, origin); }

static char *read_all(const char *path, size_t *out_len) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = (char *)malloc((size_t)sz + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t n = fread(buf, 1, (size_t)sz, f);
    buf[n] = '\0';
    fclose(f);
    if (out_len) *out_len = n;
    return buf;
}

static void write_all(const char *path, const char *data, size_t len) {
    FILE *f = fopen(path, "wb");
    if (!f) { fprintf(stderr, "FAIL open %s for write\n", path); exit(2); }
    if (fwrite(data, 1, len, f) != len) { fclose(f); exit(2); }
    fclose(f);
}

static int file_exists(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    fclose(f);
    return 1;
}

static void require_eq_str(const char *actual, const char *expected, const char *label) {
    if (!actual || strcmp(actual, expected) != 0) {
        fprintf(stderr, "FAIL %s: expected '%s', got '%s'\n", label, expected, actual ? actual : "NULL");
        exit(1);
    }
}

static void require_eq_int(int actual, int expected, const char *label) {
    if (actual != expected) {
        fprintf(stderr, "FAIL %s: expected %d, got %d\n", label, expected, actual);
        exit(1);
    }
}

int main(int argc, char **argv) {
    if (argc != 2) return 2;
    const char *shipped_path = argv[1];
    char work_path[120], tmp_path[124], bak_path[124], cut_path[124];
    snprintf(work_path, sizeof(work_path), "%s.work", shipped_path);
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", work_path);
    snprintf(bak_path, sizeof(bak_path), "%s.bak", work_path);
    snprintf(cut_path, sizeof(cut_path), "%s.cut", work_path);

    size_t orig_len = 0;
    char *orig_data = read_all(shipped_path, &orig_len);
    if (!orig_data) return 2;

    JoySettings s = { 150, 25, 80, 0, 5, -6, -120, 118, -110, 115, 3, 0, { 0, 2, 4 }, 3, 95, 20, 25 };

    /* 1. Save to existing [VSH] section: remap must NOT be overwritten by remapmodes */
    write_all(work_path, orig_data, orig_len);
    cfgFile *cfg = cfgOpen(work_path);
    if (!cfg) return 2;
    if (saveSettings(cfg, "VSH", &s) != 0) { fprintf(stderr, "FAIL saveSettings VSH\n"); return 1; }
    require_eq_int(cfgGetInt(cfg, "VSH", "forceanalog", -1), 0, "VSH forceanalog");
    require_eq_int(cfgGetInt(cfg, "VSH", "remap", -1), 3, "VSH remap not clobbered by remapmodes");
    require_eq_int(cfgGetInt(cfg, "VSH", "smooth", -1), 80, "VSH smooth");
    require_eq_str(cfgGetString(cfg, "VSH", "adjust", ""), "2.5", "VSH adjust");
    require_eq_int(cfgGetInt(cfg, "VSH", "sensitivity", -1), 150, "VSH sensitivity");
    require_eq_int(cfgGetInt(cfg, "VSH", "enable", -1), 0, "VSH enable");
    require_eq_str(cfgGetString(cfg, "VSH", "remapmodes", ""), "0,2,4", "VSH remapmodes");
    require_eq_str(cfgGetString(cfg, "SETTINGS", "center", ""), "<5,-6>", "SETTINGS center");
    require_eq_str(cfgGetString(cfg, "SETTINGS", "min", ""), "<-120,-110>", "SETTINGS min");
    require_eq_str(cfgGetString(cfg, "SETTINGS", "max", ""), "<118,115>", "SETTINGS max");
    require_eq_int(cfgGetInt(cfg, "SETTINGS", "idlestop", -1), 20, "SETTINGS idlestop");
    require_eq_int(cfgGetInt(cfg, "SETTINGS", "idleback", -1), 25, "SETTINGS idleback");
    require_eq_int(cfgGetInt(cfg, "SETTINGS", "threshold", -1), 95, "SETTINGS threshold");
    require_eq_str(cfgGetString(cfg, "BUTTONS", "primarybtn", ""), "NOTE", "BUTTONS preserved");
    require_eq_int(open_count, 0, "open_count after VSH save");

    /* 2. Save unchanged settings must succeed cleanly without leaking */
    if (saveSettings(cfg, "VSH", &s) != 0) { fprintf(stderr, "FAIL unchanged saveSettings\n"); return 1; }
    require_eq_int(open_count, 0, "open_count after unchanged save");

    /* 3. Save to new [ULUS12345] section */
    write_all(work_path, orig_data, orig_len);
    cfg = cfgOpen(work_path);
    if (!cfg) return 2;
    if (saveSettings(cfg, "ULUS12345", &s) != 0) { fprintf(stderr, "FAIL saveSettings ULUS12345\n"); return 1; }
    require_eq_int(cfgGetInt(cfg, "ULUS12345", "remap", -1), 3, "ULUS12345 remap");
    require_eq_str(cfgGetString(cfg, "ULUS12345", "remapmodes", ""), "0,2,4", "ULUS12345 remapmodes");
    require_eq_str(cfgGetString(cfg, "ULUS12345", "adjust", ""), "2.5", "ULUS12345 adjust");
    require_eq_str(cfgGetString(cfg, "BUTTONS", "mapbtn", ""), "START", "BUTTONS intact after new section");
    require_eq_int(open_count, 0, "open_count after new section save");

    /* 4. Atomicity sweep: inject write failures at byte thresholds spanning copy + all 13 edits */
    write_all(work_path, orig_data, orig_len);
    total_writes = 0;
    cfg = cfgOpen(work_path);
    if (saveSettings(cfg, "VSH", &s) != 0) return 1;
    int baseline_writes = total_writes;

    for (int limit = 0; limit < baseline_writes; limit += (limit < 64 ? 16 : 64)) {
        remove(tmp_path); remove(bak_path); remove(cut_path);
        write_all(work_path, orig_data, orig_len);
        cfg = cfgOpen(work_path);
        fail_write_after = limit;
        int rc = saveSettings(cfg, "VSH", &s);
        fail_write_after = -1;
        if (rc == 0) continue; /* only possible if we exceeded actual bytes written */
        require_eq_int(rc, -1, "write-fail rc");
        const char *msg = saveErrorMessage(1);
        if (!msg || !strstr(msg, "ERRO AO SALVAR") || !strstr(msg, "preservada")) {
            fprintf(stderr, "FAIL saveErrorMessage content\n"); return 1;
        }
        size_t cur_len = 0;
        char *cur_data = read_all(work_path, &cur_len);
        if (!cur_data || cur_len != orig_len || memcmp(cur_data, orig_data, orig_len) != 0) {
            fprintf(stderr, "FAIL atomicity violated at write limit %d\n", limit);
            free(cur_data);
            return 1;
        }
        free(cur_data);
        if (file_exists(tmp_path) || file_exists(cut_path)) {
            fprintf(stderr, "FAIL leftover temp file at write limit %d\n", limit);
            return 1;
        }
        require_eq_int(open_count, 0, "open_count after failed write");
    }

    /* 5. Rename failure at target -> bak, tmp -> target (with rollback), and double rename failure (recoverable via cfgOpen) */
    for (int mode = 1; mode <= 2; mode++) {
        remove(tmp_path); remove(bak_path); remove(cut_path);
        write_all(work_path, orig_data, orig_len);
        cfg = cfgOpen(work_path);
        fail_rename_mode = mode;
        require_eq_int(saveSettings(cfg, "VSH", &s), -1, "rename fail rc");
        fail_rename_mode = 0;
        size_t cur_len = 0;
        char *cur_data = read_all(work_path, &cur_len);
        if (!cur_data || cur_len != orig_len || memcmp(cur_data, orig_data, orig_len) != 0) {
            fprintf(stderr, "FAIL rename mode %d did not preserve original\n", mode);
            free(cur_data);
            return 1;
        }
        free(cur_data);
        if (file_exists(tmp_path) || file_exists(bak_path)) {
            fprintf(stderr, "FAIL leftover file after rename mode %d rollback\n", mode);
            return 1;
        }
    }

    remove(tmp_path); remove(bak_path); remove(cut_path);
    write_all(work_path, orig_data, orig_len);
    cfg = cfgOpen(work_path);
    fail_rename_mode = 3;
    require_eq_int(saveSettings(cfg, "VSH", &s), -1, "double rename fail rc");
    fail_rename_mode = 0;
    if (!file_exists(bak_path)) { fprintf(stderr, "FAIL bak missing after failed rollback\n"); return 1; }
    cfg = cfgOpen(work_path);
    if (!cfg) { fprintf(stderr, "FAIL cfgOpen recovery from bak\n"); return 1; }
    size_t rec_len = 0;
    char *rec_data = read_all(work_path, &rec_len);
    if (!rec_data || rec_len != orig_len || memcmp(rec_data, orig_data, orig_len) != 0) {
        fprintf(stderr, "FAIL recovered data differs from original\n");
        free(rec_data);
        return 1;
    }
    free(rec_data);

    /* 6. Stale 0-byte .bak and stale .tmp self-heal; non-empty .bak stays protected */
    remove(tmp_path); remove(bak_path); remove(cut_path);
    write_all(work_path, orig_data, orig_len);
    write_all(bak_path, "", 0);
    write_all(tmp_path, "partial-junk", 12);
    cfg = cfgOpen(work_path);
    require_eq_int(saveSettings(cfg, "VSH", &s), 0, "stale 0-byte bak and tmp self-heal");
    if (file_exists(bak_path) || file_exists(tmp_path)) {
        fprintf(stderr, "FAIL stale files not cleaned after successful save\n");
        return 1;
    }

    write_all(work_path, orig_data, orig_len);
    write_all(bak_path, "real-backup", 11);
    cfg = cfgOpen(work_path);
    require_eq_int(saveSettings(cfg, "VSH", &s), -1, "non-empty bak protected");
    {
        int step = 0, err = 0;
        cfgGetLastSaveError(&step, &err);
        require_eq_int(step, 2, "non-empty bak error step");
    }
    if (!file_exists(bak_path)) {
        fprintf(stderr, "FAIL real backup was deleted\n");
        return 1;
    }
    remove(bak_path);

    /* 7. Invalid arguments rejected before touching file */
    write_all(work_path, orig_data, orig_len);
    cfg = cfgOpen(work_path);
    JoySettings bad = s;
    bad.num_remapmodes = 0;
    require_eq_int(saveSettings(cfg, "VSH", &bad), -1, "num_remapmodes=0");
    bad = s; bad.num_remapmodes = 8;
    require_eq_int(saveSettings(cfg, "VSH", &bad), -1, "num_remapmodes=8");
    bad = s; bad.adjust = -1;
    require_eq_int(saveSettings(cfg, "VSH", &bad), -1, "adjust=-1");
    bad = s; bad.adjust = 321;
    require_eq_int(saveSettings(cfg, "VSH", &bad), -1, "adjust=321");
    bad = s; bad.remap = 7;
    require_eq_int(saveSettings(cfg, "VSH", &bad), -1, "remap=7");
    bad = s; bad.remapmodes[1] = -1;
    require_eq_int(saveSettings(cfg, "VSH", &bad), -1, "remapmodes[1]=-1");
    require_eq_int(saveSettings(NULL, "VSH", &s), -1, "null cfg");
    require_eq_int(saveSettings(cfg, "", &s), -1, "empty section");
    require_eq_int(saveSettings(cfg, "VSH", NULL), -1, "null settings");
    if (saveErrorMessage(0) != NULL) return 1;
    require_eq_int(open_count, 0, "final open_count");

    /* 7. Clean up */
    remove(work_path); remove(tmp_path); remove(bak_path); remove(cut_path);
    free(orig_data);
    puts("PASS atomic save config");
    return 0;
}

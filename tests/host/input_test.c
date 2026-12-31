#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#include "config.h"
#include "joy_core.h"
#include "pspiofilemgr.h"

int sceIoOpen(const char *path, int flags, int mode) {
    (void)mode;
    int options = _O_BINARY | ((flags & PSP_O_RDWR) == PSP_O_RDWR ? _O_RDWR : (flags & PSP_O_WRONLY ? _O_WRONLY : _O_RDONLY));
    if (flags & PSP_O_CREAT) options |= _O_CREAT;
    if (flags & PSP_O_EXCL) options |= _O_EXCL;
    if (flags & PSP_O_TRUNC) options |= _O_TRUNC;
    return _open(path, options, _S_IREAD | _S_IWRITE);
}
int sceIoClose(int fd) { return _close(fd); }
int sceIoRead(int fd, void *buffer, int size) { return _read(fd, buffer, size); }
int sceIoWrite(int fd, const void *buffer, int size) { return _write(fd, buffer, size); }
int sceIoRename(const char *from, const char *to) { return rename(from, to); }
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

static void require_eq_int(int actual, int expected, const char *label) {
    if (actual != expected) {
        fprintf(stderr, "FAIL %s: expected %d, got %d\n", label, expected, actual);
        exit(1);
    }
}

static void require_eq_u32(unsigned int actual, unsigned int expected, const char *label) {
    if (actual != expected) {
        fprintf(stderr, "FAIL %s: expected 0x%06X, got 0x%06X\n", label, expected, actual);
        exit(1);
    }
}

static void test_config_loading(const char *shipped_path, const char *bad_path) {
    size_t before_len = 0, after_len = 0;
    char *before = read_all(shipped_path, &before_len);
    if (!before) exit(2);

    JoySettings s; JoyButtons b; JoyRuntime r;
    joySettingsInitDefault(&s); joyButtonsInitDefault(&b); joyRuntimeInit(&r);
    cfgFile *cfg = cfgOpen(shipped_path);
    if (!cfg) exit(2);
    joyLoadConfig(cfg, "VSH", &s, &b, &r);
    require_eq_int(s.enabled, 1, "VSH enabled");
    require_eq_int(s.sensitivity, 100, "VSH sensitivity");
    require_eq_int(s.adjust, 30, "VSH adjust");
    require_eq_int(s.remap, 2, "VSH remap");
    require_eq_int(s.num_remapmodes, 2, "VSH num_remapmodes");
    require_eq_int(s.remapmodes[0], 0, "VSH mode 0");
    require_eq_int(s.remapmodes[1], 2, "VSH mode 1");
    require_eq_int(r.remap_idx, 1, "VSH remap_idx synced");
    require_eq_int(b.primary, (int)PSP_CTRL_NOTE, "primarybtn");
    require_eq_int(b.map, (int)PSP_CTRL_START, "mapbtn");

    char *after = read_all(shipped_path, &after_len);
    if (!after || after_len != before_len || memcmp(before, after, before_len) != 0) {
        fprintf(stderr, "FAIL shipped INI mutated during read\n"); exit(1);
    }
    free(before); free(after);

    /* Invalid INI must fall back to defaults and leave bytes untouched */
    const char *bad_ini =
        "[SETTINGS]\n"
        "remap = -1\n"
        "sensitivity = xyz\n"
        "adjust = bad\n"
        "remapmodes = 0,99,-2\n"
        "[GAME]\n"
        "remap = 99\n";
    FILE *f = fopen(bad_path, "wb");
    if (!f) exit(2);
    fputs(bad_ini, f);
    fclose(f);

    before = read_all(bad_path, &before_len);
    joySettingsInitDefault(&s); joyButtonsInitDefault(&b); joyRuntimeInit(&r);
    cfg = cfgOpen(bad_path);
    if (!cfg) exit(2);
    joyLoadConfig(cfg, "GAME", &s, &b, &r);
    require_eq_int(s.remap, 0, "invalid remap fallback");
    require_eq_int(s.sensitivity, 100, "invalid sensitivity fallback");
    require_eq_int(s.adjust, 30, "invalid adjust fallback");
    require_eq_int(s.num_remapmodes, 7, "invalid remapmodes fallback count");
    require_eq_int(s.remapmodes[1], 1, "invalid remapmodes fallback mode 1");
    require_eq_int(r.remap_idx, 0, "invalid remap_idx");

    after = read_all(bad_path, &after_len);
    if (!after || after_len != before_len || memcmp(before, after, before_len) != 0) {
        fprintf(stderr, "FAIL bad INI mutated during read\n"); exit(1);
    }
    free(before); free(after);
}

static void test_map_axis(void) {
    JoySettings s;
    joySettingsInitDefault(&s);

    require_eq_int(joyMapAxis(&s, 0, -128, 127, 128, 128), 128, "center");
    require_eq_int(joyMapAxis(&s, 0, -128, 127, 0, 0), 0, "min extreme");
    require_eq_int(joyMapAxis(&s, 0, -128, 127, 255, 255), 255, "max extreme");

    s.adjust = 0;
    require_eq_int(joyMapAxis(&s, 0, -128, 127, 255, 128), 128, "adjust=0 neutral");

    s.adjust = 10; /* linear */
    require_eq_int(joyMapAxis(&s, 0, -128, 127, 192, 192), 192, "linear half +");
    require_eq_int(joyMapAxis(&s, 0, -128, 127, 64, 64), 64, "linear half -");

    s.adjust = 30; /* cubic curve attenuates mid deflection */
    int mid = joyMapAxis(&s, 0, -128, 127, 192, 192);
    if (!(mid > 128 && mid < 192)) {
        fprintf(stderr, "FAIL cubic curve expected 128 < %d < 192\n", mid); exit(1);
    }

    s.adjust = 10; s.sensitivity = 50;
    require_eq_int(joyMapAxis(&s, 0, -128, 127, 228, 228), 178, "sens 50%");
    s.sensitivity = 200;
    require_eq_int(joyMapAxis(&s, 0, -128, 127, 228, 228), 255, "sens 200% clamp");

    s.sensitivity = 100; s.smooth = 50;
    require_eq_int(joyMapAxis(&s, 0, -128, 127, 208, 128), 168, "smooth 50%");
    require_eq_int(joyMapAxis(&s, 0, -128, 127, 129, 128), 129, "smooth min +1 step");

    s.smooth = 100;
    require_eq_int(joyMapAxis(&s, 16, -128, 127, 144, 128), 128, "center offset +16");
    require_eq_int(joyMapAxis(&s, -16, -128, 127, 112, 128), 128, "center offset -16");
    require_eq_int(joyMapAxis(&s, 0, -80, 80, 208, 255), 255, "calib rescale max");
    require_eq_int(joyMapAxis(&s, 0, -80, 80, 48, 0), 0, "calib rescale min");
}

static void test_remap_modes_and_hold(void) {
    JoySettings s; JoyButtons b; JoyRuntime r;
    unsigned int btns; unsigned char lx, ly;

    /* HOLD forces center */
    joySettingsInitDefault(&s); joyButtonsInitDefault(&b); joyRuntimeInit(&r);
    btns = PSP_CTRL_HOLD; lx = 200; ly = 50;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 1000ULL);
    require_eq_int(lx, 128, "HOLD lx"); require_eq_int(ly, 128, "HOLD ly");

    /* disabled leaves axes unchanged */
    joySettingsInitDefault(&s); joyButtonsInitDefault(&b); joyRuntimeInit(&r);
    s.enabled = 0; btns = 0; lx = 200; ly = 50;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 1000ULL);
    require_eq_int(lx, 200, "disabled lx"); require_eq_int(ly, 50, "disabled ly");

    /* Negative button logic */
    joySettingsInitDefault(&s); joyButtonsInitDefault(&b); joyRuntimeInit(&r);
    s.remap = 1;
    btns = ~PSP_CTRL_RIGHT; lx = 128; ly = 128;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 1, 1000ULL);
    require_eq_int(lx, 255, "neg logic mode 1 RIGHT->Lx");
    require_eq_u32(btns, ~0U, "neg logic clears RIGHT");

    /* Mode 0: none */
    joySettingsInitDefault(&s); joyButtonsInitDefault(&b); joyRuntimeInit(&r);
    s.remap = 0; s.adjust = 10; btns = PSP_CTRL_LEFT; lx = 180; ly = 128;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 1000ULL);
    require_eq_u32(btns, PSP_CTRL_LEFT, "mode 0 keeps dpad");
    require_eq_int(lx, 180, "mode 0 keeps analog");

    /* Mode 1: DPad->analog (suppressed when primary held) */
    s.remap = 1; btns = PSP_CTRL_LEFT | PSP_CTRL_UP; lx = 128; ly = 128;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 1000ULL);
    require_eq_int(lx, 0, "mode 1 lx"); require_eq_int(ly, 0, "mode 1 ly");
    require_eq_u32(btns, 0U, "mode 1 clears dpad");
    btns = PSP_CTRL_NOTE | PSP_CTRL_LEFT; lx = 128; ly = 128;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 2000ULL);
    require_eq_int(lx, 128, "mode 1 suppressed by primary");

    /* Mode 2: Analog->DPad */
    joyRuntimeInit(&r); s.remap = 2; s.adjust = 10; s.threshold = 100;
    btns = 0; lx = 250; ly = 10;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 1000ULL);
    require_eq_int(lx, 128, "mode 2 centers lx"); require_eq_int(ly, 128, "mode 2 centers ly");
    require_eq_u32(btns, PSP_CTRL_RIGHT | PSP_CTRL_UP, "mode 2 sets dpad");

    /* Mode 3: Analog<->DPad */
    joyRuntimeInit(&r); s.remap = 3; s.adjust = 10; s.threshold = 100;
    btns = PSP_CTRL_DOWN; lx = 0; ly = 128;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 1000ULL);
    require_eq_int(lx, 128, "mode 3 dpad->lx"); require_eq_int(ly, 255, "mode 3 dpad->ly");
    require_eq_u32(btns, PSP_CTRL_LEFT, "mode 3 analog->dpad");

    /* Mode 4: Buttons->analog */
    joyRuntimeInit(&r); s.remap = 4; s.adjust = 10;
    btns = PSP_CTRL_CIRCLE | PSP_CTRL_CROSS; lx = 128; ly = 128;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 1000ULL);
    require_eq_int(lx, 255, "mode 4 lx"); require_eq_int(ly, 255, "mode 4 ly");
    require_eq_u32(btns, 0U, "mode 4 clears buttons");

    /* Mode 5: Analog->buttons */
    joyRuntimeInit(&r); s.remap = 5; s.adjust = 10; s.threshold = 100;
    btns = 0; lx = 0; ly = 255;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 1000ULL);
    require_eq_int(lx, 128, "mode 5 centers lx"); require_eq_int(ly, 128, "mode 5 centers ly");
    require_eq_u32(btns, PSP_CTRL_SQUARE | PSP_CTRL_CROSS, "mode 5 sets buttons");

    /* Mode 6: Analog<->buttons */
    joyRuntimeInit(&r); s.remap = 6; s.adjust = 10; s.threshold = 100;
    btns = PSP_CTRL_TRIANGLE; lx = 255; ly = 128;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 1000ULL);
    require_eq_int(lx, 128, "mode 6 buttons->lx"); require_eq_int(ly, 0, "mode 6 buttons->ly");
    require_eq_u32(btns, PSP_CTRL_CIRCLE, "mode 6 analog->buttons");
}

static void test_buttons_variant(void) {
    JoySettings s; JoyButtons b; JoyRuntime r;
    unsigned int btns; unsigned char lx = 128, ly = 128;
    joySettingsInitDefault(&s); joyButtonsInitDefault(&b); joyRuntimeInit(&r);

    /* Both full and lite: NOTE+START cycles remapmodes */
    btns = PSP_CTRL_NOTE | PSP_CTRL_START;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 2000000ULL);
    require_eq_int(s.remap, 1, "NOTE+START cycles remap");
    require_eq_u32(btns, PSP_CTRL_NOTE, "NOTE+START clears START");

#ifndef JOYSENS_LITE
    /* NOTE+SELECT toggles enabled */
    btns = PSP_CTRL_NOTE | PSP_CTRL_SELECT;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 2000000ULL);
    require_eq_int(s.enabled, 0, "NOTE+SELECT disables");

    /* Sensitivity up/down + clamp */
    btns = PSP_CTRL_NOTE | PSP_CTRL_RTRIGGER;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 1000000ULL);
    require_eq_int(s.sensitivity, 110, "sens up");
    s.sensitivity = 400; btns = PSP_CTRL_NOTE | PSP_CTRL_RTRIGGER;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 2000000ULL);
    require_eq_int(s.sensitivity, 400, "sens max clamp");
    s.sensitivity = 10; btns = PSP_CTRL_NOTE | PSP_CTRL_LTRIGGER;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 2000000ULL);
    require_eq_int(s.sensitivity, 10, "sens min clamp");

    /* Smooth up/down */
    btns = PSP_CTRL_NOTE | PSP_CTRL_RIGHT;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 1000000ULL);
    require_eq_int(s.smooth, 110, "smooth up");
    btns = PSP_CTRL_NOTE | PSP_CTRL_LEFT;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 1000000ULL);
    require_eq_int(s.smooth, 100, "smooth down");

    /* Adjust up/down */
    btns = PSP_CTRL_NOTE | PSP_CTRL_UP;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 1000000ULL);
    require_eq_int(s.adjust, 31, "adjust up");
    btns = PSP_CTRL_NOTE | PSP_CTRL_DOWN;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 1000000ULL);
    require_eq_int(s.adjust, 30, "adjust down");

    /* Centering */
    btns = PSP_CTRL_NOTE | PSP_CTRL_SQUARE; lx = 160; ly = 160;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 100000ULL);
    require_eq_int(s.center_x != 0, 1, "center updated");

    /* Calibration capture */
    btns = PSP_CTRL_NOTE | PSP_CTRL_SCREEN; lx = 128; ly = 128;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 2000000ULL);
    require_eq_int(r.calibrate, 1, "calib on");
    btns = 0; lx = 40; ly = 210;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 2100000ULL);
    require_eq_int(s.min_x, -88, "calib min_x");
    require_eq_int(s.max_y, 82, "calib max_y");

    /* Info toggle */
    btns = PSP_CTRL_NOTE | PSP_CTRL_TRIANGLE;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 1000000ULL);
    require_eq_int(r.info, 1, "info pinned");

    /* Save request + 5s debounce fix */
    btns = PSP_CTRL_NOTE | PSP_CTRL_CIRCLE;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 6000000ULL);
    require_eq_int(r.save_requested, 1, "save requested first press");
    r.save_requested = 0;
    btns = PSP_CTRL_NOTE | PSP_CTRL_CIRCLE;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 7000000ULL);
    require_eq_int(r.save_requested, 0, "save debounced within 5s");
    btns = PSP_CTRL_NOTE | PSP_CTRL_CIRCLE;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 12000000ULL);
    require_eq_int(r.save_requested, 1, "save allowed after 5s");

    /* Reset */
    btns = PSP_CTRL_NOTE | PSP_CTRL_CROSS;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 13000000ULL);
    require_eq_int(s.remap, 0, "reset remap");
    require_eq_int(s.sensitivity, 100, "reset sens");
    require_eq_int(s.min_x, -128, "reset min_x");

    /* Panel visibility under positive and negative button logic */
    {
        JoyRuntime pr;
        joyRuntimeInit(&pr);
        require_eq_int(joyShouldShowPanel(&b, &pr, 0U, 0), 0, "show panel pos unpressed");
        require_eq_int(joyShouldShowPanel(&b, &pr, PSP_CTRL_NOTE, 0), 1, "show panel pos NOTE");
        require_eq_int(joyShouldShowPanel(&b, &pr, ~0U, 1), 0, "show panel neg unpressed");
        require_eq_int(joyShouldShowPanel(&b, &pr, ~PSP_CTRL_NOTE, 1), 1, "show panel neg NOTE");
        pr.info = 1;
        require_eq_int(joyShouldShowPanel(&b, &pr, ~0U, 1), 1, "show panel neg pinned info");
    }

    /* Panel formatting */
    {
        char panel[257];
        joyFormatPanel(panel, sizeof(panel), &s, &r, 128, 128, 128, 128, 0, 0, 1, "1.5");
        if (!strstr(panel, "JoySens: version 1.5") || !strstr(panel, "Remap: None")) {
            fprintf(stderr, "FAIL panel info text: %s\n", panel); exit(1);
        }
        joyFormatPanel(panel, sizeof(panel), &s, &r, 128, 128, 128, 128, 1, 0, 1, "1.5");
        if (!strstr(panel, "ERRO AO SALVAR")) exit(1);
        joyFormatPanel(panel, sizeof(panel), &s, &r, 128, 128, 128, 128, 1, 1, 1, "1.5");
        if (!strstr(panel, "ERRO AO INICIAR")) exit(1);
    }
    puts("PASS input, remap, controls, and config (FULL)");
#else
    /* Lite must ignore save, enable, sensitivity, and reset combos */
    s.sensitivity = 100; s.enabled = 1;
    btns = PSP_CTRL_NOTE | PSP_CTRL_CIRCLE;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 6000000ULL);
    btns = PSP_CTRL_NOTE | PSP_CTRL_SELECT;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 6000000ULL);
    btns = PSP_CTRL_NOTE | PSP_CTRL_RTRIGGER;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 6000000ULL);
    btns = PSP_CTRL_NOTE | PSP_CTRL_CROSS;
    joyProcessPad(&s, &b, &r, &btns, &lx, &ly, 0, 6000000ULL);
    require_eq_int(s.enabled, 1, "lite ignores SELECT");
    require_eq_int(s.sensitivity, 100, "lite ignores RTRIGGER");
    require_eq_int(s.remap, 1, "lite ignores CROSS reset");
    puts("PASS input, remap, controls, and config (LITE)");
#endif
}

static void test_select_section(void) {
    char out[64];
    const char *res;
    res = joySelectSection(0x210, NULL, "ignored", out, sizeof(out));
    if (!res || strcmp(res, "VSH") != 0) { fprintf(stderr, "FAIL VSH section\n"); exit(1); }
    res = joySelectSection(0x143, NULL, "ms0:/PSP/GAME/SLUS01476/EBOOT.PBP", out, sizeof(out));
    if (!res || strcmp(res, "POPS") != 0) { fprintf(stderr, "FAIL POPS 0x143\n"); exit(1); }
    res = joySelectSection(0x144, NULL, "ms0:/PSP/GAME/SLUS01476/EBOOT.PBP", out, sizeof(out));
    if (!res || strcmp(res, "POPS") != 0) { fprintf(stderr, "FAIL POPS 0x144\n"); exit(1); }
    res = joySelectSection(0x155, NULL, "ef0:/PSP/GAME/SLUS01476/EBOOT.PBP", out, sizeof(out));
    if (!res || strcmp(res, "POPS") != 0) { fprintf(stderr, "FAIL POPS 0x155\n"); exit(1); }
    res = joySelectSection(0x120, "ULJM-05800", "disc0:/PSP_GAME/SYSDIR/BOOT.BIN", out, sizeof(out));
    if (!res || strcmp(res, "ULJM-05800") != 0) { fprintf(stderr, "FAIL UMD 0x120\n"); exit(1); }
    res = joySelectSection(0x123, "ULJM-05800", "ms0:/ISO/Monster Hunter Portable 3rd.iso", out, sizeof(out));
    if (!res || strcmp(res, "ULJM-05800") != 0) { fprintf(stderr, "FAIL ISO 0x123\n"); exit(1); }
    res = joySelectSection(0x125, "ULUS-10466", "ef0:/ISO/Game With Spaces.iso", out, sizeof(out));
    if (!res || strcmp(res, "ULUS-10466") != 0) { fprintf(stderr, "FAIL ISO 0x125\n"); exit(1); }
    res = joySelectSection(0x123, NULL, "ms0:/ISO/Monster Hunter Portable 3rd (BR) (T1.02) (www.romsportugues.com).iso", out, sizeof(out));
    if (!res || strcmp(res, "SETTINGS") != 0) { fprintf(stderr, "FAIL long spaced ISO fallback\n"); exit(1); }
    res = joySelectSection(0x141, NULL, "ms0:/PSP/GAME/ShadowGBA/EBOOT.PBP", out, sizeof(out));
    if (!res || strcmp(res, "ms0:/PSP/GAME/ShadowGBA/EBOOT.PBP") != 0) { fprintf(stderr, "FAIL homebrew path\n"); exit(1); }
}

int main(int argc, char **argv) {
    if (argc != 3) return 2;
    test_select_section();
    test_config_loading(argv[1], argv[2]);
    test_map_axis();
    test_remap_modes_and_hold();
    test_buttons_variant();
    return 0;
}

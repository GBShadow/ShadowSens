#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "panel.h"

static void require_eq_int(int actual, int expected, const char *label) {
    if (actual != expected) {
        fprintf(stderr, "FAIL %s: expected %d, got %d\n", label, expected, actual);
        exit(1);
    }
}

static void require_eq_size(size_t actual, size_t expected, const char *label) {
    if (actual != expected) {
        fprintf(stderr, "FAIL %s: expected %zu, got %zu\n", label, expected, actual);
        exit(1);
    }
}

static void require_eq_str(const char *actual, const char *expected, const char *label) {
    if (!actual || strcmp(actual, expected) != 0) {
        fprintf(stderr, "FAIL %s: expected '%s', got '%s'\n", label, expected, actual ? actual : "NULL");
        exit(1);
    }
}

static void test_framebuf_validation(void) {
    require_eq_int(panelIsValidFramebuf(0U, 512, 3), 0, "null addr");
    require_eq_int(panelIsValidFramebuf(0x04000000U, 0, 3), 0, "width 0");
    require_eq_int(panelIsValidFramebuf(0x04000000U, 500, 3), 0, "non-multiple-of-64 width");
    require_eq_int(panelIsValidFramebuf(0x04000000U, 512, -1), 0, "psm -1");
    require_eq_int(panelIsValidFramebuf(0x04000000U, 512, 4), 0, "psm 4");
    require_eq_int(panelIsValidFramebuf(0x04000000U, 512, 3), 1, "VRAM cached 32bpp");
    require_eq_int(panelIsValidFramebuf(0x44000000U, 512, 1), 1, "VRAM uncached 16bpp");
    require_eq_int(panelIsValidFramebuf(0x041FF000U, 512, 3), 0, "VRAM overflow");
    require_eq_int(panelIsValidFramebuf(0x08800000U, 512, 3), 1, "PSP-1000 RAM");
    require_eq_int(panelIsValidFramebuf(0x0A000000U, 512, 3), 1, "PSP-2000+ 64MB RAM");
    require_eq_int(panelIsValidFramebuf(0x0BFFF000U, 512, 3), 0, "RAM overflow");
    require_eq_int(panelIsValidFramebuf(0x04000000U, 1024, 3), 1, "VRAM width 1024 32bpp");

    /* Cached framebuffer resolution with bounded D-cache flush & TTL behavior */
    {
        int needs_flush = 0;
        unsigned int addr = panelResolveDrawAddr(0x04000000U, 512, 3, &needs_flush);
        require_eq_int((int)(addr == 0x04000000U), 1, "VRAM stays cached");
        require_eq_int(needs_flush, 1, "VRAM cached requires flush");

        needs_flush = 0;
        addr = panelResolveDrawAddr(0x44088000U, 512, 3, &needs_flush);
        require_eq_int((int)(addr == 0x04088000U), 1, "VRAM uncached normalized to cached");
        require_eq_int(needs_flush, 1, "VRAM normalized requires flush");

        needs_flush = 0;
        addr = panelResolveDrawAddr(0x08800000U, 512, 3, &needs_flush);
        require_eq_int((int)(addr == 0x08800000U), 1, "RAM stays cached");
        require_eq_int(needs_flush, 1, "RAM requires cache flush");

        needs_flush = 0;
        addr = panelResolveDrawAddr(0x0A000000U, 512, 3, &needs_flush);
        require_eq_int((int)(addr == 0x0A000000U), 1, "RAM 64MB stays cached");
        require_eq_int(needs_flush, 1, "RAM 64MB requires cache flush");

        needs_flush = 1;
        addr = panelResolveDrawAddr(0x041FF000U, 512, 3, &needs_flush);
        require_eq_int((int)(addr == 0U), 1, "invalid addr resolves to 0");
        require_eq_int(needs_flush, 0, "invalid addr needs no flush");
    }
    {
        int ttl = PANEL_OSD_TTL_FRAMES;
        for (int i = 0; i < PANEL_OSD_TTL_FRAMES; i++) {
            require_eq_int(panelStepTtl(&ttl, 0, 0), 1, "TTL active frame");
        }
        require_eq_int(ttl, 0, "TTL reached 0");
        require_eq_int(panelStepTtl(&ttl, 0, 0), 0, "TTL expired");
        require_eq_int(panelStepTtl(&ttl, 1, 0), 1, "pinned stays visible at ttl 0");
        require_eq_int(panelStepTtl(&ttl, 0, 1), 1, "error stays visible at ttl 0");
        ttl = 5;
        require_eq_int(panelStepTtl(&ttl, 1, 0), 1, "pinned keeps ttl");
        require_eq_int(ttl, 5, "pinned does not decrement ttl");
    }
    /* Static-buffer fallback trigger logic (POPS gameplay & HOME) */
    require_eq_int(panelShouldDrawFromCtrl(0, 1, 10, 1), 0, "ctrl draw requires valid fb");
    require_eq_int(panelShouldDrawFromCtrl(1, 0, 10, 1), 0, "ctrl draw requires active");
    require_eq_int(panelShouldDrawFromCtrl(1, 1, 1, 1), 0, "ctrl draw skips normal 60Hz apps");
    require_eq_int(panelShouldDrawFromCtrl(1, 1, 2, 1), 0, "ctrl draw skips double-polled frame");
    require_eq_int(panelShouldDrawFromCtrl(1, 1, 3, 1), 1, "ctrl draw triggers every tick once stale >= 3 (changed)");
    require_eq_int(panelShouldDrawFromCtrl(1, 1, 3, 0), 1, "ctrl draw triggers every tick once stale >= 3 (steady)");
    require_eq_int(panelShouldDrawFromCtrl(1, 1, 4, 0), 1, "ctrl draw stays active on stale ticks");
}

static void test_draw_and_bounds(void) {
    unsigned char font_region[256 * 8 * 2];
    unsigned char *font = font_region + 256 * 8;
    memset(font_region, 0xEE, 256 * 8); /* guard before font */
    memset(font, 0x00, 256 * 8);
    /* 'A': single pixel at top-left (bit 7 of row 0) */
    font[(unsigned char)'A' * 8 + 0] = 0x80;
    /* 0xE3: distinct pixel at row 7, col 7 */
    font[0xE3U * 8 + 7] = 0x01;

    /* 16bpp width 512 with sentinel guard after framebuffer */
    {
        size_t fb_bytes = 512U * 272U * 2U;
        unsigned char *mem = (unsigned char *)malloc(fb_bytes + 128U);
        memset(mem, 0x5A, fb_bytes + 128U);
        size_t flushed = panelDrawText("\n\n", mem, 512, 1, font);
        require_eq_size(flushed, 0U, "newline-only 16bpp flush");
        require_eq_int(mem[0], 0x5A, "newline-only untouched");

        memset(mem, 0x11, fb_bytes);
        flushed = panelDrawText("A", mem, 512, 1, font);
        require_eq_size(flushed, (size_t)(2 + 9) * 512U * 2U, "16bpp single line flush");
        unsigned short *px = (unsigned short *)mem;
        require_eq_int(px[2 * 512 + 2], 0xFFFF, "16bpp pixel");
        require_eq_int(px[3 * 512 + 3], 0x0000, "16bpp shadow");
        for (size_t k = 0; k < 128U; k++) require_eq_int(mem[fb_bytes + k], 0x5A, "16bpp sentinel");

        /* High-bit char 0xE3 must index font[0xE3 * 8], never negative guard */
        memset(mem, 0x11, fb_bytes);
        flushed = panelDrawText("\xE3", mem, 512, 0, font);
        require_eq_size(flushed, (size_t)(2 + 9) * 512U * 2U, "high-bit char flush");
        require_eq_int(px[(2 + 7) * 512 + (2 + 7)], 0xFFFF, "high-bit char pixel");
        require_eq_int(px[(2 + 8) * 512 + (2 + 8)], 0x0000, "high-bit char shadow");
        free(mem);
    }

    /* 32bpp width 1024 stride check + vertical wrap preserves max flush */
    {
        size_t fb_bytes = 1024U * 272U * 4U;
        unsigned char *mem = (unsigned char *)malloc(fb_bytes + 128U);
        memset(mem, 0x5A, fb_bytes + 128U);
        memset(mem, 0x11, fb_bytes);
        size_t flushed = panelDrawText("A", mem, 1024, 3, font);
        require_eq_size(flushed, (size_t)(2 + 9) * 1024U * 4U, "32bpp width 1024 flush");
        unsigned int *px = (unsigned int *)mem;
        require_eq_int((int)(px[2 * 1024 + 2] == 0xFFFFFFFFU), 1, "32bpp stride 1024 pixel");
        require_eq_int((int)(px[3 * 1024 + 3] == 0xFF000000U), 1, "32bpp stride 1024 shadow");

        /* 32bpp opaque background clears empty cells and trailing line width */
        memset(mem, 0x33, fb_bytes);
        flushed = panelDrawTextEx("A\n", mem, 1024, 3, font, 1);
        require_eq_size(flushed, (size_t)(2 + 9) * 1024U * 4U, "32bpp opaque flush");
        require_eq_int((int)(px[2 * 1024 + 2] == 0xFFFFFFFFU), 1, "32bpp opaque pixel");
        require_eq_int((int)(px[2 * 1024 + 3] == 0xFF000000U), 1, "32bpp opaque glyph bg");
        require_eq_int((int)(px[2 * 1024 + 200] == 0xFF000000U), 1, "32bpp opaque tail cleared");
        for (size_t k = 0; k < 128U; k++) require_eq_int(mem[fb_bytes + k], 0x5A, "32bpp opaque sentinel");

        /* 35 newlines wrap past row 264 back to start_y=2; max flush must stay at lowest drawn row (258+9=267) */
        char wrap_text[64];
        memset(wrap_text, '\n', 32);
        wrap_text[32] = 'A';
        wrap_text[33] = '\n';
        wrap_text[34] = 'A';
        wrap_text[35] = '\0';
        memset(mem, 0x11, fb_bytes);
        flushed = panelDrawText(wrap_text, mem, 1024, 3, font);
        /* y starts at 2, 32 newlines -> y = 2 + 32*8 = 258 (drawn), 33rd newline -> y = 266 >= 264 -> wraps to y = 2 */
        require_eq_size(flushed, (size_t)(258 + 9) * 1024U * 4U, "wrap keeps max flush");
        for (size_t k = 0; k < 128U; k++) require_eq_int(mem[fb_bytes + k], 0x5A, "32bpp sentinel");
        free(mem);
    }
}

static void test_buffers_and_messages(void) {
    char buf[10];
    panelBufReset(buf, sizeof(buf));
    size_t used = 0;
    used = panelBufAppend(buf, sizeof(buf), used, "hello ");
    require_eq_size(used, 6U, "append 1");
    used = panelBufAppend(buf, sizeof(buf), used, "world!");
    require_eq_size(used, 9U, "append truncated len");
    require_eq_str(buf, "hello wor", "append truncated str");
    used = panelBufAppend(buf, sizeof(buf), used, "more");
    require_eq_size(used, 9U, "append full");
    require_eq_str(buf, "hello wor", "append full str");

    require_eq_str(panelRemapModeName(-1), "Unknown", "remap -1");
    require_eq_str(panelRemapModeName(0), "None", "remap 0");
    require_eq_str(panelRemapModeName(6), "Analog<->buttons", "remap 6");
    require_eq_str(panelRemapModeName(7), "Unknown", "remap 7");
    require_eq_str(panelRemapModeName(99), "Unknown", "remap 99");

    if (initErrorMessage(0) != NULL) exit(1);
    const char *msg = initErrorMessage(1);
    if (!msg || !strstr(msg, "ERRO AO INICIAR")) exit(1);
}

int main(void) {
    test_framebuf_validation();
    test_draw_and_bounds();
    test_buffers_and_messages();
    puts("PASS panel rendering and bounds");
    return 0;
}

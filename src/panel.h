#ifndef JOYSENS_PANEL_H
#define JOYSENS_PANEL_H

#include <stddef.h>

#define PANEL_MSG_SIZE 256
#define PANEL_SCREEN_WIDTH 480
#define PANEL_SCREEN_HEIGHT 272
#define PANEL_OSD_TTL_FRAMES 12

int panelIsValidFramebuf(unsigned int addr, int width, int psm);
unsigned int panelResolveDrawAddr(unsigned int addr, int width, int psm, int* needs_flush);
int panelStepTtl(int* ttl, int pinned, int keep_error);
int panelShouldDrawFromCtrl(int has_valid_fb, int active, int stale_ctrl_ticks, int text_changed);
size_t panelDrawTextEx(const char* text, void* baseptr, int width, int psm, const unsigned char* font, int solid_bg);
size_t panelDrawText(const char* text, void* baseptr, int width, int psm, const unsigned char* font);
void panelBufReset(char* buf, size_t size);
size_t panelBufAppend(char* buf, size_t size, size_t used, const char* text);
const char* panelRemapModeName(int remap);
const char* initErrorMessage(int failed);

#endif

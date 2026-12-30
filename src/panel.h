#ifndef JOYSENS_PANEL_H
#define JOYSENS_PANEL_H

#include <stddef.h>

#define PANEL_MSG_SIZE 256
#define PANEL_SCREEN_WIDTH 480
#define PANEL_SCREEN_HEIGHT 272

int panelIsValidFramebuf(unsigned int addr, int width, int psm);
size_t panelDrawText(const char* text, void* baseptr, int width, int psm, const unsigned char* font);
void panelBufReset(char* buf, size_t size);
size_t panelBufAppend(char* buf, size_t size, size_t used, const char* text);
const char* panelRemapModeName(int remap);
const char* initErrorMessage(int failed);

#endif

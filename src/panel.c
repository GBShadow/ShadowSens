#include <string.h>
#include "panel.h"

#define PSP_VRAM_START 0x04000000U
#define PSP_VRAM_END   0x04200000U
#define PSP_RAM_START  0x08800000U
#define PSP_RAM_END    0x0C000000U

static int isValidDims(int width, int psm)
{
	if (psm < 0 || psm > 3) return 0;
	if (width < PANEL_SCREEN_WIDTH || width > 2048 || (width & 63) != 0) return 0;
	return 1;
}

int panelIsValidFramebuf(unsigned int addr, int width, int psm)
{
	unsigned int base;
	unsigned int bpp;
	unsigned int fb_bytes;
	unsigned int end;

	if (addr == 0 || !isValidDims(width, psm)) return 0;

	base = addr & ~0x40000000U;
	bpp = (psm == 3) ? 4U : 2U;
	fb_bytes = (unsigned int)width * (unsigned int)PANEL_SCREEN_HEIGHT * bpp;
	end = base + fb_bytes;
	if (end <= base) return 0;

	if (base >= PSP_VRAM_START && end <= PSP_VRAM_END) return 1;
	if (base >= PSP_RAM_START && end <= PSP_RAM_END) return 1;
	return 0;
}

unsigned int panelResolveDrawAddr(unsigned int addr, int width, int psm, int* needs_flush)
{
	if (needs_flush) *needs_flush = 0;
	if (!panelIsValidFramebuf(addr, width, psm)) return 0;

	/* Use cached address with bounded D-cache writeback to avoid slow uncached VRAM stores in display hooks */
	if (needs_flush) *needs_flush = 1;
	return addr & ~0x40000000U;
}

int panelStepTtl(int* ttl, int pinned, int keep_error)
{
	if (pinned || keep_error)
		return 1;
	if (ttl && *ttl > 0) {
		(*ttl)--;
		return 1;
	}
	return 0;
}

int panelShouldDrawFromCtrl(int has_valid_fb, int active, int stale_ctrl_ticks, int text_changed)
{
	if (!has_valid_fb || !active)
		return 0;
	if (text_changed && stale_ctrl_ticks >= 3)
		return 1;
	if (stale_ctrl_ticks >= 4)
		return 1;
	return 0;
}

static void clearLineTail(void* baseptr, int width, int psm, int x, int y, int end_x)
{
	int i, px;
	if (end_x > PANEL_SCREEN_WIDTH - 1) end_x = PANEL_SCREEN_WIDTH - 1;
	if (end_x > width - 1) end_x = width - 1;
	if (x >= end_x || y + 8 >= PANEL_SCREEN_HEIGHT) return;
	if (psm == 3) {
		unsigned int* row = (unsigned int*)baseptr + ((size_t)y * (size_t)width + (size_t)x);
		for (i = 0; i < 8; i++) {
			for (px = 0; px < end_x - x; px++)
				row[px] = 0xFF000000U;
			row += width;
		}
	} else {
		unsigned short* row = (unsigned short*)baseptr + ((size_t)y * (size_t)width + (size_t)x);
		for (i = 0; i < 8; i++) {
			for (px = 0; px < end_x - x; px++)
				row[px] = 0U;
			row += width;
		}
	}
}

size_t panelDrawTextEx(const char* text, void* baseptr, int width, int psm, const unsigned char* font, int solid_bg)
{
	int c, i, j;
	int start_x = 2, start_y = 2;
	int x = start_x, y = start_y;
	size_t bpp;
	size_t max_flush_bytes = 0;

	if (!text || *text == '\0' || !baseptr || !font || !isValidDims(width, psm))
		return 0;

	bpp = (psm == 3) ? 4U : 2U;
	for (c = 0; c < PANEL_MSG_SIZE; c++) {
		unsigned char ch = (unsigned char)text[c];
		if (ch == 0) {
			if (solid_bg && x > start_x) {
				size_t end_bytes = (size_t)(y + 9) * (size_t)width * bpp;
				clearLineTail(baseptr, width, psm, x, y, start_x + 44 * 7);
				if (end_bytes > max_flush_bytes) max_flush_bytes = end_bytes;
			}
			break;
		}
		if (ch == '\n') {
			if (solid_bg) {
				size_t end_bytes = (size_t)(y + 9) * (size_t)width * bpp;
				clearLineTail(baseptr, width, psm, x, y, start_x + 44 * 7);
				if (end_bytes > max_flush_bytes) max_flush_bytes = end_bytes;
			}
			x = start_x;
			y += 8;
			if (y >= PANEL_SCREEN_HEIGHT - 8) y = start_y;
			continue;
		}
		if (x >= PANEL_SCREEN_WIDTH - 7 || x + 8 >= width) {
			x = start_x;
			y += 8;
			if (y >= PANEL_SCREEN_HEIGHT - 8) y = start_y;
		}
		if (y + 8 >= PANEL_SCREEN_HEIGHT) y = start_y;

		{
			const unsigned char* glyph = &font[(size_t)ch * 8U];
			int wrote_glyph = solid_bg;
			if (psm == 3) {
				unsigned int* row = (unsigned int*)baseptr + ((size_t)y * (size_t)width + (size_t)x);
				for (i = 0; i < 8; i++) {
					unsigned int* ptr = row;
					unsigned char bits = glyph[i];
					for (j = 0; j < 8; j++) {
						if (bits & (128U >> j)) {
							*ptr = 0xFFFFFFFFU;
							*(ptr + 1 + width) = 0xFF000000U;
							wrote_glyph = 1;
						} else if (solid_bg && j < 7) {
							*ptr = 0xFF000000U;
						}
						ptr++;
					}
					row += width;
				}
			} else {
				unsigned short* row = (unsigned short*)baseptr + ((size_t)y * (size_t)width + (size_t)x);
				for (i = 0; i < 8; i++) {
					unsigned short* ptr = row;
					unsigned char bits = glyph[i];
					for (j = 0; j < 8; j++) {
						if (bits & (128U >> j)) {
							*ptr = 0xFFFFU;
							*(ptr + 1 + width) = 0U;
							wrote_glyph = 1;
						} else if (solid_bg && j < 7) {
							*ptr = 0U;
						}
						ptr++;
					}
					row += width;
				}
			}
			if (wrote_glyph) {
				size_t end_bytes = (size_t)(y + 9) * (size_t)width * bpp;
				if (end_bytes > max_flush_bytes)
					max_flush_bytes = end_bytes;
			}
		}
		x += 7;
	}

	return max_flush_bytes;
}

size_t panelDrawText(const char* text, void* baseptr, int width, int psm, const unsigned char* font)
{
	return panelDrawTextEx(text, baseptr, width, psm, font, 0);
}

void panelBufReset(char* buf, size_t size)
{
	if (buf && size > 0)
		memset(buf, 0, size);
}

size_t panelBufAppend(char* buf, size_t size, size_t used, const char* text)
{
	size_t avail, len, copy;
	if (!buf || size == 0) return 0;
	if (used >= size) {
		buf[size - 1] = '\0';
		return size - 1;
	}
	if (!text) {
		buf[used] = '\0';
		return used;
	}
	avail = size - 1 - used;
	len = strlen(text);
	copy = len < avail ? len : avail;
	if (copy > 0)
		memcpy(buf + used, text, copy);
	used += copy;
	buf[used] = '\0';
	return used;
}

const char* panelRemapModeName(int remap)
{
	static const char* const names[7] = {
		"None",
		"DPad->analog",
		"Analog->DPad",
		"Analog<->DPad",
		"Buttons->analog",
		"Analog->buttons",
		"Analog<->buttons"
	};
	if (remap < 0 || remap >= 7) return "Unknown";
	return names[remap];
}

const char* initErrorMessage(int failed)
{
	return failed ? "ERRO AO INICIAR\nFalha nos hooks de controle.\nPlugin desativado.\n" : 0;
}

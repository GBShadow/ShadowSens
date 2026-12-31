#ifndef JOYSENS_JOY_CORE_H
#define JOYSENS_JOY_CORE_H

#include <stddef.h>
#include "save_config.h"
#ifdef CONFIG
#include "config.h"
#endif

#ifdef BUILD_PLUGIN
#include <pspctrl.h>
#else
#define PSP_CTRL_SELECT     0x000001U
#define PSP_CTRL_START      0x000008U
#define PSP_CTRL_UP         0x000010U
#define PSP_CTRL_RIGHT      0x000020U
#define PSP_CTRL_DOWN       0x000040U
#define PSP_CTRL_LEFT       0x000080U
#define PSP_CTRL_LTRIGGER   0x000100U
#define PSP_CTRL_RTRIGGER   0x000200U
#define PSP_CTRL_TRIANGLE   0x001000U
#define PSP_CTRL_CIRCLE     0x002000U
#define PSP_CTRL_CROSS      0x004000U
#define PSP_CTRL_SQUARE     0x008000U
#define PSP_CTRL_HOLD       0x020000U
#define PSP_CTRL_VOLUP      0x100000U
#define PSP_CTRL_VOLDOWN    0x200000U
#define PSP_CTRL_SCREEN     0x400000U
#define PSP_CTRL_NOTE       0x800000U
#endif

typedef struct JoyButtons
{
	int primary;
	int map;
#ifndef JOYSENS_LITE
	int enable;
	int sensup;
	int sensdown;
	int info;
	int reset;
	int center;
	int adjustup;
	int adjustdown;
	int smoothup;
	int smoothdown;
	int save;
	int force;
	int calib;
	int thresholdup;
	int thresholddown;
#endif
} JoyButtons;

typedef struct JoyRuntime
{
	unsigned char last_pad_lx;
	unsigned char last_pad_ly;
	unsigned char last_real_lx;
	unsigned char last_real_ly;
	int remap_idx;
	unsigned long long last_map_tick;
#ifndef JOYSENS_LITE
	char calibrate;
	char info;
	volatile char save_requested;
	int minx;
	int miny;
	int maxx;
	int maxy;
	unsigned long long last_calib_tick;
	unsigned long long last_force_tick;
	unsigned long long last_enable_tick;
	unsigned long long last_sensdown_tick;
	unsigned long long last_sensup_tick;
	unsigned long long last_smoothdown_tick;
	unsigned long long last_smoothup_tick;
	unsigned long long last_adjustdown_tick;
	unsigned long long last_adjustup_tick;
	unsigned long long last_center_tick;
	unsigned long long last_info_tick;
	unsigned long long last_save_tick;
	unsigned long long last_threshup_tick;
	unsigned long long last_threshdown_tick;
#endif
} JoyRuntime;

void joySettingsInitDefault(JoySettings* settings);
void joyButtonsInitDefault(JoyButtons* buttons);
void joyRuntimeInit(JoyRuntime* runtime);
const char* joySelectSection(int apitype, const char* umd_id, const char* init_filename,
	char* out, size_t out_size);

int joyMapAxis(const JoySettings* settings, int center, int min_v, int max_v, int real, int old);
void joyProcessPad(JoySettings* settings, const JoyButtons* buttons, JoyRuntime* runtime,
	unsigned int* pad_buttons, unsigned char* pad_lx, unsigned char* pad_ly,
	int neg, unsigned long long this_tick);

#ifdef CONFIG
int joyMapButton(const char* str);
const char* joyButtonName(int btn);
void joyLoadConfig(cfgFile* config, const char* executable,
	JoySettings* settings, JoyButtons* buttons, JoyRuntime* runtime);
#endif

#ifndef JOYSENS_LITE
int joyShouldShowPanel(const JoyButtons* buttons, const JoyRuntime* runtime,
	unsigned int pad_buttons, int neg);
void joyFormatPanel(char* out, size_t out_size, const JoySettings* settings,
	const JoyRuntime* runtime, int real_lx, int real_ly, int adj_lx, int adj_ly,
	int save_error, int init_error, int show_panel, const char* version);
#endif

#endif

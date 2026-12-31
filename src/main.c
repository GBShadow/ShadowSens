#include <pspkernel.h>
#include <pspinit.h>
#include <pspsdk.h>
#include <psprtc.h>
#include <pspumd.h>
#include <pspdisplay.h>
#include <pspdisplay_kernel.h>
#include <pspctrl.h>
#include <pspctrl_kernel.h>
#include <psputilsforkernel.h>
#include <pspiofilemgr.h>
#include <psppower.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hook.h"
#include "debug.h"
#include "kernelLibcEx.h"
#include "save_config.h"
#include "joy_core.h"
#ifndef JOYSENS_LITE
#include "panel.h"
#endif
#ifdef CONFIG
#include "config.h"
#endif

PSP_MODULE_INFO("JoySens", PSP_MODULE_KERNEL, 1, 5);
#ifdef JOYSENS_LITE
#define JOYSENSVERSION "1.5lite"
#else
#define JOYSENSVERSION "1.5"
#endif

int (*g_ctrl_common)(SceCtrlData *, int count, int type, int type2);
int (*g_setframebuf)(int unk, void* addr, int width, int psm, int sync);

#ifndef JOYSENS_LITE
static char debugmsg[PANEL_MSG_SIZE + 1];
static char last_ctrl_msg[PANEL_MSG_SIZE + 1];
static volatile int g_osd_ttl = 0;
static volatile unsigned int g_last_fb_addr = 0;
static volatile int g_last_fb_width = 0;
static volatile int g_last_fb_psm = 0;
static volatile int g_stale_ctrl_ticks = 0;
extern u8 msx[];

static void dbgprint_ex(const char* text, void* where, int width, int psm, int solid_bg)
{
	int needs_flush = 0;
	unsigned int draw_addr;
	size_t flush_bytes;

	draw_addr = panelResolveDrawAddr((unsigned int)where, width, psm, &needs_flush);
	if (draw_addr == 0) return;
	flush_bytes = panelDrawTextEx(text, (void*)draw_addr, width, psm, msx, solid_bg);
	if (needs_flush && flush_bytes > 0)
		sceKernelDcacheWritebackRange((void*)draw_addr, flush_bytes);
}
#endif

static JoySettings g_settings = { 100, 30, 100, 1, 0, 0, -128, 127, -128, 127, 0, 1, { 0, 1, 2, 3, 4, 5, 6 }, 7, 112, 32, 32 };
static JoyButtons g_buttons;
static JoyRuntime g_runtime;

#ifdef CONFIG
static cfgFile* g_config = 0;
#endif

static CtrlHookSet g_ctrl_hooks;
#ifndef JOYSENS_LITE
static HookRecord g_framebuf_hook;
static volatile int g_init_error = 0;
#endif
static volatile char g_quit = 0;
#if !defined(JOYSENS_LITE) && defined(CONFIG) && !defined(CONFIG_NOSAVE)
static volatile int g_save_error = 0;
#endif

static char* g_executable = 0;
static char g_stringbuffer[64];

void adjust_values(SceCtrlData *pad_data, int count, int neg)
{
	int i;
	int intc;
	u64 this_tick;
#ifndef JOYSENS_LITE
	char ctrl_snap[PANEL_MSG_SIZE + 1];
	unsigned int fb_addr = 0;
	int fb_w = 0, fb_psm = 0;
	ctrl_snap[0] = '\0';
#endif
	sceRtcGetCurrentTick(&this_tick);

	intc = pspSdkDisableInterrupts();
	for (i = 0; i < count; i++) {
		unsigned int btns = pad_data[i].Buttons;
		joyProcessPad(&g_settings, &g_buttons, &g_runtime,
			&btns, &pad_data[i].Lx, &pad_data[i].Ly, neg, this_tick);
		pad_data[i].Buttons = btns;

#ifndef JOYSENS_LITE
		{
			int save_err = 0;
			int show_panel = joyShouldShowPanel(&g_buttons, &g_runtime, btns, neg);
			int active;
#if defined(CONFIG) && !defined(CONFIG_NOSAVE)
			save_err = g_save_error;
#endif
			active = (show_panel || save_err || g_init_error) ? 1 : 0;
			joyFormatPanel(debugmsg, sizeof(debugmsg), &g_settings, &g_runtime,
				g_runtime.last_real_lx, g_runtime.last_real_ly,
				pad_data[i].Lx, pad_data[i].Ly,
				save_err, g_init_error, show_panel, JOYSENSVERSION);
			g_osd_ttl = show_panel ? PANEL_OSD_TTL_FRAMES : 0;
			if (i == count - 1) {
				int text_changed = (strcmp(debugmsg, last_ctrl_msg) != 0);
				if (g_stale_ctrl_ticks < 1000) g_stale_ctrl_ticks++;
				if (panelShouldDrawFromCtrl(g_last_fb_addr != 0, active, g_stale_ctrl_ticks, text_changed)) {
					memcpy(ctrl_snap, debugmsg, sizeof(ctrl_snap));
					ctrl_snap[PANEL_MSG_SIZE] = '\0';
					memcpy(last_ctrl_msg, ctrl_snap, sizeof(last_ctrl_msg));
					fb_addr = g_last_fb_addr;
					fb_w = g_last_fb_width;
					fb_psm = g_last_fb_psm;
					if (g_stale_ctrl_ticks >= 4) g_stale_ctrl_ticks = 0;
				} else if (!active) {
					last_ctrl_msg[0] = '\0';
				}
			}
		}
#endif
	}
	pspSdkEnableInterrupts(intc);

#ifndef JOYSENS_LITE
	if (ctrl_snap[0] != '\0')
		dbgprint_ex(ctrl_snap, (void*)fb_addr, fb_w, fb_psm, 1);
#endif
}

int higher_fw_flag = 0;

int ctrl_hook_func(SceCtrlData *pad_data, int count, int type, int type2)
{
	int ret;

	if (g_settings.forceanalog)
		sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

	ret = g_ctrl_common(pad_data, count, type, type2);
	if (ret <= 0)
		return ret;

	if (higher_fw_flag)
		type = type2;

	adjust_values(pad_data, ret, type & 1);
	return ret;
}

#ifndef JOYSENS_LITE
int setframebuf_hook_func(int unk, void* addr, int width, int psm, int sync)
{
	char snapshot[PANEL_MSG_SIZE + 1];
	int intc;
	int ttl;
	int keep_err;
	int keep;

	intc = pspSdkDisableInterrupts();
	if (panelIsValidFramebuf((unsigned int)addr, width, psm)) {
		g_last_fb_addr = (unsigned int)addr;
		g_last_fb_width = width;
		g_last_fb_psm = psm;
		g_stale_ctrl_ticks = 0;
	}
	ttl = g_osd_ttl;
	keep_err = g_init_error;
#if defined(CONFIG) && !defined(CONFIG_NOSAVE)
	keep_err = keep_err || g_save_error;
#endif
	keep = panelStepTtl(&ttl, g_runtime.info, keep_err);
	g_osd_ttl = ttl;
	if (keep) {
		memcpy(snapshot, debugmsg, sizeof(snapshot));
		snapshot[PANEL_MSG_SIZE] = '\0';
	} else {
		panelBufReset(debugmsg, sizeof(debugmsg));
		snapshot[0] = '\0';
	}
	pspSdkEnableInterrupts(intc);

	if (snapshot[0] != '\0')
		dbgprint_ex(snapshot, addr, width, psm, 0);
	return g_setframebuf ? g_setframebuf(unk, addr, width, psm, sync) : 0;
}
#endif

#ifdef CONFIG
static int load_config(void)
{
	g_config = cfgOpen("ms0:/SEPLUGINS/joysens.ini");
	if (g_config == 0)
		return 0;

	joyLoadConfig(g_config, g_executable, &g_settings, &g_buttons, &g_runtime);

	debuglog("g_enabled = %i\ng_sensitivity = %i\ng_center = <%i,%i>\n", g_settings.enabled, g_settings.sensitivity, g_settings.center_x, g_settings.center_y);
	debuglog("g_adjust = %i.%i\ng_smooth = %i\ng_remap = %i\n", (g_settings.adjust / 10), (g_settings.adjust - (g_settings.adjust / 10 * 10)), g_settings.smooth, g_settings.remap);
	debuglog("g_forceanalog = %i\n", g_settings.forceanalog);
	return 1;
}
#else
#define load_config()
#endif

int main_thread(SceSize args, void *argp)
{
	const unsigned int* ctrl_jumps[4];
	(void)args;
	(void)argp;

	sceKernelDelayThread(10000);
	debuglog("Hooking ctrl functions...\n");
	ctrl_jumps[0] = (const unsigned int*)sceCtrlReadBufferPositive;
	ctrl_jumps[1] = (const unsigned int*)sceCtrlPeekBufferPositive;
	ctrl_jumps[2] = (const unsigned int*)sceCtrlReadBufferNegative;
	ctrl_jumps[3] = (const unsigned int*)sceCtrlPeekBufferNegative;
	if (hook_install_ctrl(ctrl_jumps, ctrl_hook_func, &g_ctrl_hooks, (void**)&g_ctrl_common) != 0) {
		debuglog("Could not hook controller functions\n");
#ifndef JOYSENS_LITE
		if (hook_install_single((const unsigned int*)sceDisplaySetFrameBuf, setframebuf_hook_func, &g_framebuf_hook, (void**)&g_setframebuf) == 0) {
			int ticks;
			g_init_error = 1;
			joyFormatPanel(debugmsg, sizeof(debugmsg), &g_settings, &g_runtime,
				128, 128, 128, 128, 0, 1, 0, JOYSENSVERSION);
			for (ticks = 0; ticks < 50 && !g_quit; ticks++)
				sceKernelDelayThread(100000);
			g_init_error = 0;
			panelBufReset(debugmsg, sizeof(debugmsg));
			hook_uninstall_single(&g_framebuf_hook, (void**)&g_setframebuf);
		}
#endif
		return -1;
	}

#ifndef JOYSENS_LITE
	debuglog("\nHooking sceDisplaySetFrameBuf...\n");
	if (hook_install_single((const unsigned int*)sceDisplaySetFrameBuf, setframebuf_hook_func, &g_framebuf_hook, (void**)&g_setframebuf) != 0)
		debuglog("Could not hook setframebuf function\n");
#endif

#ifdef CONFIG
	debuglog("\nLoading configuration...\n");
	load_config();
	debuglog("\nDone.\n");
#endif
	sceCtrlSetIdleCancelThreshold(g_settings.idlestop, g_settings.idleback);
#if defined(CONFIG) && !defined(CONFIG_NOSAVE) && !defined(JOYSENS_LITE)
	while (!g_quit) {
		sceKernelDelayThread(100000);
		if (g_runtime.save_requested) {
			JoySettings snapshot;
			int intc = pspSdkDisableInterrupts();
			snapshot = g_settings;
			g_runtime.save_requested = 0;
			pspSdkEnableInterrupts(intc);
			g_save_error = saveSettings(g_config, g_executable, &snapshot) != 0;
		}
	}
#endif
	return 0;
}

int module_start(SceSize args, void *argp)
{
	int thid;
	int apitype;
	const char* init_name;
	char umdID[11];

	apitype = sceKernelInitApitype();
	debuglog("\n\napitype: %x\n", apitype);
	if (apitype <= 0x100)
		return 0;

	init_name = sceKernelInitFileName();
	if (init_name && stristr(init_name, "PSPLINK") != 0) {
		debuglog("\nQuitting... this plugin will not start in PSPLink");
		return 0;
	}

	joySettingsInitDefault(&g_settings);
	joyButtonsInitDefault(&g_buttons);
	joyRuntimeInit(&g_runtime);

	umdID[0] = '\0';
	if (apitype == 0x120 || (apitype >= 0x123 && apitype <= 0x126)) {
		int mounted_by_us = 0;
		int fdUMD = sceIoOpen("disc0:/UMD_DATA.BIN", PSP_O_RDONLY, 0);
		if (fdUMD < 0 && sceUmdCheckMedium()) {
			sceUmdActivate(1, "disc0:");
			sceUmdWaitDriveStat(UMD_WAITFORINIT);
			mounted_by_us = 1;
			fdUMD = sceIoOpen("disc0:/UMD_DATA.BIN", PSP_O_RDONLY, 0);
		}
		if (fdUMD >= 0) {
			int nread = sceIoRead(fdUMD, umdID, 10);
			if (nread > 0) {
				umdID[nread] = '\0';
			} else {
				strcpy(umdID, "unknown");
			}
			sceIoClose(fdUMD);
		}
		if (mounted_by_us)
			sceUmdDeactivate(1, "disc0:");
		debuglog("UMD ID: %s\n", umdID);
	}

	g_executable = (char*)joySelectSection(apitype, umdID[0] ? umdID : 0, init_name,
		g_stringbuffer, sizeof(g_stringbuffer));
	debuglog("executable: %s\n", g_executable);

	higher_fw_flag = (sceKernelDevkitVersion() > 0x06000000) ? 1 : 0;

	debuglog("\n<-------------------------------------------------------------------->");
	debuglog("\nCreating thread...");
	thid = sceKernelCreateThread("JoySens", main_thread, 0x18, 4 * 1024, 0, NULL);
	if (thid >= 0) {
		debuglog("success.\n");
		sceKernelStartThread(thid, args, argp);
		sceKernelDeleteThread(thid);
	} else {
		debuglog("failed!\n");
	}
	return 0;
}

int module_stop(SceSize args, void *argp)
{
	(void)args;
	(void)argp;
	debuglog("\nStopping module...\n");
	g_quit = 1;
	hook_uninstall_ctrl(&g_ctrl_hooks, (void**)&g_ctrl_common);
#ifndef JOYSENS_LITE
	hook_uninstall_single(&g_framebuf_hook, (void**)&g_setframebuf);
#endif
	return 0;
}

int module_reboot_before(SceSize args, void *argp)
{
	(void)args;
	(void)argp;
	debuglog("\nReboot module...\n");
	g_quit = 1;
	hook_uninstall_ctrl(&g_ctrl_hooks, (void**)&g_ctrl_common);
#ifndef JOYSENS_LITE
	hook_uninstall_single(&g_framebuf_hook, (void**)&g_setframebuf);
#endif
	return 0;
}

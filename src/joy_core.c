#include <stdio.h>
#include <string.h>
#ifndef NOLIBM
#include <math.h>
#else
#include "minimath.h"
#endif
#include "joy_core.h"
#ifdef CONFIG
#include "kernelLibcEx.h"
#endif
#ifndef JOYSENS_LITE
#include "panel.h"
#endif

#define CLAMP127(x) ((x) < -128 ? -128 : (x) > 127 ? 127 : (x))

void joySettingsInitDefault(JoySettings* settings)
{
	int i;
	if (!settings) return;
	settings->sensitivity = 100;
	settings->adjust = 30;
	settings->smooth = 100;
	settings->enabled = 1;
	settings->center_x = 0;
	settings->center_y = 0;
	settings->min_x = -128;
	settings->max_x = 127;
	settings->min_y = -128;
	settings->max_y = 127;
	settings->remap = 0;
	settings->forceanalog = 1;
	for (i = 0; i < 7; i++)
		settings->remapmodes[i] = (char)i;
	settings->num_remapmodes = 7;
	settings->threshold = 112;
	settings->idlestop = 32;
	settings->idleback = 32;
}

void joyButtonsInitDefault(JoyButtons* buttons)
{
	if (!buttons) return;
	memset(buttons, 0, sizeof(*buttons));
	buttons->primary = PSP_CTRL_NOTE;
	buttons->map = PSP_CTRL_START;
#ifndef JOYSENS_LITE
	buttons->enable = PSP_CTRL_SELECT;
	buttons->sensup = PSP_CTRL_RTRIGGER;
	buttons->sensdown = PSP_CTRL_LTRIGGER;
	buttons->info = PSP_CTRL_TRIANGLE;
	buttons->reset = PSP_CTRL_CROSS;
	buttons->center = PSP_CTRL_SQUARE;
	buttons->adjustup = PSP_CTRL_UP;
	buttons->adjustdown = PSP_CTRL_DOWN;
	buttons->smoothup = PSP_CTRL_RIGHT;
	buttons->smoothdown = PSP_CTRL_LEFT;
	buttons->save = PSP_CTRL_CIRCLE;
	buttons->force = 0;
	buttons->calib = PSP_CTRL_SCREEN;
	buttons->thresholdup = 0;
	buttons->thresholddown = 0;
#endif
}

void joyRuntimeInit(JoyRuntime* runtime)
{
	if (!runtime) return;
	memset(runtime, 0, sizeof(*runtime));
#ifndef JOYSENS_LITE
	runtime->minx = 127;
	runtime->miny = 127;
	runtime->maxx = -128;
	runtime->maxy = -128;
#endif
}

const char* joySelectSection(int apitype, const char* umd_id, const char* init_filename,
	char* out, size_t out_size)
{
	if (!out || out_size < 16) return 0;
	out[0] = '\0';

	if (apitype >= 0x210) {
		strcpy(out, "VSH");
		return out;
	}
	/* 0x143 = MS4 (historical), 0x144 = MS5 (PS1 on MS), 0x155 = EF5 (PS1 on ef0) */
	if (apitype == 0x143 || apitype == 0x144 || apitype == 0x155) {
		strcpy(out, "POPS");
		return out;
	}
	/* 0x120 = UMD disc, 0x123..0x126 = UMD-EMU / Inferno ISO on ms0:/ef0: */
	if (apitype == 0x120 || (apitype >= 0x123 && apitype <= 0x126)) {
		if (umd_id && *umd_id) {
			size_t len = strlen(umd_id);
			if (len < out_size && len < 64) {
				memcpy(out, umd_id, len + 1);
				return out;
			}
		}
	}
	if (init_filename && *init_filename) {
		size_t len = strlen(init_filename);
		if (len < out_size && len < 64 && strchr(init_filename, ' ') == 0) {
			memcpy(out, init_filename, len + 1);
			return out;
		}
	}
	strcpy(out, "SETTINGS");
	return out;
}

int joyMapAxis(const JoySettings* settings, int center, int min_v, int max_v, int real, int old)
{
	int val1, val2, delta;

	if (!settings || settings->adjust == 0)
		return 128;

	val1 = real - 128;

	/* Rescale value into range -128 to 127 */
	if (val1 < 0 && min_v > -128) {
		if (min_v)
			val1 = CLAMP127(val1 * -128 / min_v);
	} else if (val1 > 0 && max_v < 127) {
		if (max_v)
			val1 = CLAMP127(val1 * 127 / max_v);
	}

	/* Center value correctly */
	if (center) {
		val1 -= center;
		if (val1 < 0 && center > -128)
			val1 = (val1 * 128) / (128 + center);
		else if (val1 > 0 && center < 127)
			val1 = (val1 * 127) / (127 - center);
	}

	/* Apply adjust curve */
	if (val1 != 0 && settings->adjust != 10) {
		float val = val1 < 0 ? ((float)(-val1) / 128.f) : ((float)val1 / 127.f);
		if (val < 0.9999f)
			val1 = (int)((float)val1 * powf(val, (settings->adjust - 10) / 10.f));
	}

	val2 = old - 128;
	/* Apply linear smoothing */
	delta = (val1 - val2) * settings->smooth / 100;
	if ((val1 - val2) != 0 && delta == 0)
		delta = (val1 > val2 ? 1 : -1);
	val1 = val2 + delta;

	/* Apply sensitivity and convert back to unsigned char */
	return 128 + CLAMP127(val1 * settings->sensitivity / 100);
}

void joyProcessPad(JoySettings* settings, const JoyButtons* buttons, JoyRuntime* runtime,
	unsigned int* pad_buttons, unsigned char* pad_lx, unsigned char* pad_ly,
	int neg, unsigned long long this_tick)
{
	unsigned int btns;
	if (!settings || !buttons || !runtime || !pad_buttons || !pad_lx || !pad_ly)
		return;

	btns = *pad_buttons;
	if (neg) btns = ~btns;

	if ((btns & PSP_CTRL_HOLD) == PSP_CTRL_HOLD) {
		*pad_lx = 128;
		*pad_ly = 128;
		return;
	}

	runtime->last_real_lx = *pad_lx;
	runtime->last_real_ly = *pad_ly;

#ifndef JOYSENS_LITE
	if (runtime->calibrate) {
		if ((int)*pad_lx - 128 < settings->min_x) settings->min_x = (char)((int)*pad_lx - 128);
		if ((int)*pad_lx - 128 > settings->max_x) settings->max_x = (char)((int)*pad_lx - 128);
		if ((int)*pad_ly - 128 < settings->min_y) settings->min_y = (char)((int)*pad_ly - 128);
		if ((int)*pad_ly - 128 > settings->max_y) settings->max_y = (char)((int)*pad_ly - 128);
	}
#endif

	if (settings->enabled) {
		*pad_lx = (unsigned char)joyMapAxis(settings, settings->center_x, settings->min_x, settings->max_x, *pad_lx, runtime->last_pad_lx);
		*pad_ly = (unsigned char)joyMapAxis(settings, settings->center_y, settings->min_y, settings->max_y, *pad_ly, runtime->last_pad_ly);
	}
	runtime->last_pad_lx = *pad_lx;
	runtime->last_pad_ly = *pad_ly;

	if (buttons->primary && (btns & (unsigned int)buttons->primary) == (unsigned int)buttons->primary) {
#ifndef JOYSENS_LITE
		if (buttons->calib && (btns & (unsigned int)buttons->calib) == (unsigned int)buttons->calib) {
			if (this_tick - runtime->last_calib_tick > 1000000ULL) {
				runtime->calibrate ^= 1;
				if (runtime->calibrate) {
					settings->min_x = 0;
					settings->max_x = 0;
					settings->min_y = 0;
					settings->max_y = 0;
				}
				runtime->last_calib_tick = this_tick;
			}
			btns &= ~(unsigned int)buttons->calib;
		} else if (buttons->force && (btns & (unsigned int)buttons->force) == (unsigned int)buttons->force) {
			if (this_tick - runtime->last_force_tick > 1000000ULL) {
				settings->forceanalog ^= 1;
				runtime->last_force_tick = this_tick;
			}
			btns &= ~(unsigned int)buttons->force;
		} else if (buttons->map && (btns & (unsigned int)buttons->map) == (unsigned int)buttons->map) {
			if (this_tick - runtime->last_map_tick > 1000000ULL && settings->num_remapmodes > 0) {
				runtime->remap_idx = (runtime->remap_idx + 1) % settings->num_remapmodes;
				settings->remap = settings->remapmodes[runtime->remap_idx];
				runtime->last_map_tick = this_tick;
			}
			btns &= ~(unsigned int)buttons->map;
		} else if (buttons->enable && (btns & (unsigned int)buttons->enable) == (unsigned int)buttons->enable) {
			if (this_tick - runtime->last_enable_tick > 1000000ULL) {
				settings->enabled ^= 1;
				runtime->last_enable_tick = this_tick;
			}
			btns &= ~(unsigned int)buttons->enable;
		} else if (buttons->sensdown && (btns & (unsigned int)buttons->sensdown) == (unsigned int)buttons->sensdown) {
			if (this_tick - runtime->last_sensdown_tick > 250000ULL) {
				settings->sensitivity -= (settings->sensitivity <= 70 ? 5 : (settings->sensitivity > 200 ? 20 : 10));
				if (settings->sensitivity < 10) settings->sensitivity = 10;
				runtime->last_sensdown_tick = this_tick;
			}
			btns &= ~(unsigned int)buttons->sensdown;
		} else if (buttons->sensup && (btns & (unsigned int)buttons->sensup) == (unsigned int)buttons->sensup) {
			if (this_tick - runtime->last_sensup_tick > 250000ULL) {
				settings->sensitivity += (settings->sensitivity < 70 ? 5 : (settings->sensitivity >= 200 ? 20 : 10));
				if (settings->sensitivity > 400) settings->sensitivity = 400;
				runtime->last_sensup_tick = this_tick;
			}
			btns &= ~(unsigned int)buttons->sensup;
		} else if (buttons->smoothdown && (btns & (unsigned int)buttons->smoothdown) == (unsigned int)buttons->smoothdown) {
			if (this_tick - runtime->last_smoothdown_tick > 250000ULL) {
				settings->smooth -= (settings->smooth <= 70 ? 5 : (settings->smooth > 200 ? 20 : 10));
				if (settings->smooth < 10) settings->smooth = 10;
				runtime->last_smoothdown_tick = this_tick;
			}
			btns &= ~(unsigned int)buttons->smoothdown;
		} else if (buttons->smoothup && (btns & (unsigned int)buttons->smoothup) == (unsigned int)buttons->smoothup) {
			if (this_tick - runtime->last_smoothup_tick > 250000ULL) {
				settings->smooth += (settings->smooth < 70 ? 5 : (settings->smooth >= 200 ? 20 : 10));
				if (settings->smooth > 400) settings->smooth = 400;
				runtime->last_smoothup_tick = this_tick;
			}
			btns &= ~(unsigned int)buttons->smoothup;
		} else if (buttons->adjustdown && (btns & (unsigned int)buttons->adjustdown) == (unsigned int)buttons->adjustdown) {
			if (this_tick - runtime->last_adjustdown_tick > 250000ULL) {
				settings->adjust -= (settings->adjust <= 100 ? 1 : 5);
				if (settings->adjust < 0) settings->adjust = 0;
				runtime->last_adjustdown_tick = this_tick;
			}
			btns &= ~(unsigned int)buttons->adjustdown;
		} else if (buttons->adjustup && (btns & (unsigned int)buttons->adjustup) == (unsigned int)buttons->adjustup) {
			if (this_tick - runtime->last_adjustup_tick > 250000ULL) {
				settings->adjust += (settings->adjust < 100 ? 1 : 5);
				if (settings->adjust > 320) settings->adjust = 320;
				runtime->last_adjustup_tick = this_tick;
			}
			btns &= ~(unsigned int)buttons->adjustup;
		} else if (buttons->center && (btns & (unsigned int)buttons->center) == (unsigned int)buttons->center) {
			if (this_tick - runtime->last_center_tick > 25000ULL) {
				int ry = (int)runtime->last_real_ly - 128;
				int rx = (int)runtime->last_real_lx - 128;
				if (runtime->miny > ry) runtime->miny = ry;
				if (runtime->maxy < ry) runtime->maxy = ry;
				if (ry < 0) runtime->miny = (runtime->miny * 15 + ry) / 16;
				else runtime->maxy = (runtime->maxy * 15 + ry) / 16;
				settings->center_y = (char)((runtime->maxy + runtime->miny) / 2);

				if (runtime->minx > rx) runtime->minx = rx;
				if (runtime->maxx < rx) runtime->maxx = rx;
				if (rx < 0) runtime->minx = (runtime->minx * 15 + rx) / 16;
				else runtime->maxx = (runtime->maxx * 15 + rx) / 16;
				settings->center_x = (char)((runtime->maxx + runtime->minx) / 2);
				runtime->last_center_tick = this_tick;
			}
			btns &= ~(unsigned int)buttons->center;
		} else if (buttons->reset && (btns & (unsigned int)buttons->reset) == (unsigned int)buttons->reset) {
			settings->center_x = settings->center_y = 0;
			settings->sensitivity = 100;
			settings->adjust = 30;
			settings->smooth = 100;
			settings->remap = 0;
			runtime->remap_idx = 0;
			runtime->minx = runtime->miny = 127;
			runtime->maxx = runtime->maxy = -128;
			settings->min_x = -128;
			settings->max_x = 127;
			settings->min_y = -128;
			settings->max_y = 127;
			btns &= ~(unsigned int)buttons->reset;
		} else if (buttons->info && (btns & (unsigned int)buttons->info) == (unsigned int)buttons->info) {
			if (this_tick - runtime->last_info_tick > 250000ULL) {
				runtime->info ^= 1;
				runtime->last_info_tick = this_tick;
			}
			btns &= ~(unsigned int)buttons->info;
		} else if (buttons->save && (btns & (unsigned int)buttons->save) == (unsigned int)buttons->save) {
			if (this_tick - runtime->last_save_tick > 5000000ULL) {
				runtime->save_requested = 1;
				runtime->last_save_tick = this_tick;
			}
			btns &= ~(unsigned int)buttons->save;
		} else if (buttons->thresholdup && (btns & (unsigned int)buttons->thresholdup) == (unsigned int)buttons->thresholdup) {
			if (this_tick - runtime->last_threshup_tick > 250000ULL) {
				if (settings->threshold < 126) settings->threshold++;
				runtime->last_threshup_tick = this_tick;
			}
		} else if (buttons->thresholddown && (btns & (unsigned int)buttons->thresholddown) == (unsigned int)buttons->thresholddown) {
			if (this_tick - runtime->last_threshdown_tick > 250000ULL) {
				if (settings->threshold > 0) settings->threshold--;
				runtime->last_threshdown_tick = this_tick;
			}
		}
#else
		if (buttons->map && (btns & (unsigned int)buttons->map) == (unsigned int)buttons->map) {
			if (this_tick - runtime->last_map_tick > 1000000ULL && settings->num_remapmodes > 0) {
				runtime->remap_idx = (runtime->remap_idx + 1) % settings->num_remapmodes;
				settings->remap = settings->remapmodes[runtime->remap_idx];
				runtime->last_map_tick = this_tick;
			}
			btns &= ~(unsigned int)buttons->map;
		}
#endif
	}

	/* Remap DPad->Analog */
	if ((settings->remap == 3 || settings->remap == 1) && (btns & (unsigned int)buttons->primary) == 0) {
		if (settings->remap == 3) {
			*pad_lx = 128;
			*pad_ly = 128;
		}
		if (btns & PSP_CTRL_LEFT) {
			*pad_lx = 0;
			btns &= ~PSP_CTRL_LEFT;
		}
		if (btns & PSP_CTRL_RIGHT) {
			*pad_lx = 255;
			btns &= ~PSP_CTRL_RIGHT;
		}
		if (btns & PSP_CTRL_UP) {
			*pad_ly = 0;
			btns &= ~PSP_CTRL_UP;
		}
		if (btns & PSP_CTRL_DOWN) {
			*pad_ly = 255;
			btns &= ~PSP_CTRL_DOWN;
		}
	}

	/* Remap Analog->DPad */
	if (settings->remap == 3 || settings->remap == 2) {
		if (settings->remap == 3) {
			btns &= ~(PSP_CTRL_LEFT | PSP_CTRL_RIGHT | PSP_CTRL_UP | PSP_CTRL_DOWN);
		} else {
			*pad_lx = 128;
			*pad_ly = 128;
		}
		if (runtime->last_pad_lx < -settings->threshold + 128) btns |= PSP_CTRL_LEFT;
		else if (runtime->last_pad_lx > settings->threshold + 128) btns |= PSP_CTRL_RIGHT;
		if (runtime->last_pad_ly < -settings->threshold + 128) btns |= PSP_CTRL_UP;
		else if (runtime->last_pad_ly > settings->threshold + 128) btns |= PSP_CTRL_DOWN;
	}

	/* Remap Buttons->Analog */
	if ((settings->remap == 6 || settings->remap == 4) && (btns & (unsigned int)buttons->primary) == 0) {
		if (settings->remap == 6) {
			*pad_lx = 128;
			*pad_ly = 128;
		}
		if (btns & PSP_CTRL_SQUARE) {
			*pad_lx = 0;
			btns &= ~PSP_CTRL_SQUARE;
		}
		if (btns & PSP_CTRL_CIRCLE) {
			*pad_lx = 255;
			btns &= ~PSP_CTRL_CIRCLE;
		}
		if (btns & PSP_CTRL_TRIANGLE) {
			*pad_ly = 0;
			btns &= ~PSP_CTRL_TRIANGLE;
		}
		if (btns & PSP_CTRL_CROSS) {
			*pad_ly = 255;
			btns &= ~PSP_CTRL_CROSS;
		}
	}

	/* Remap Analog->Buttons */
	if (settings->remap == 6 || settings->remap == 5) {
		if (settings->remap == 6) {
			btns &= ~(PSP_CTRL_SQUARE | PSP_CTRL_CIRCLE | PSP_CTRL_TRIANGLE | PSP_CTRL_CROSS);
		} else {
			*pad_lx = 128;
			*pad_ly = 128;
		}
		if (runtime->last_pad_lx < -settings->threshold + 128) btns |= PSP_CTRL_SQUARE;
		else if (runtime->last_pad_lx > settings->threshold + 128) btns |= PSP_CTRL_CIRCLE;
		if (runtime->last_pad_ly < -settings->threshold + 128) btns |= PSP_CTRL_TRIANGLE;
		else if (runtime->last_pad_ly > settings->threshold + 128) btns |= PSP_CTRL_CROSS;
	}

	*pad_buttons = neg ? ~btns : btns;
}

#ifdef CONFIG
int joyMapButton(const char* str)
{
	if (!str || *str == 0) return 0;

	if (strncasecmp(str, "START", 5) == 0) return PSP_CTRL_START;
	if (strncasecmp(str, "SELECT", 6) == 0) return PSP_CTRL_SELECT;
	if (strncasecmp(str, "RTRIGGER", 8) == 0) return PSP_CTRL_RTRIGGER;
	if (strncasecmp(str, "LTRIGGER", 8) == 0) return PSP_CTRL_LTRIGGER;
	if (strncasecmp(str, "CROSS", 5) == 0) return PSP_CTRL_CROSS;
	if (strncasecmp(str, "SQUARE", 6) == 0) return PSP_CTRL_SQUARE;
	if (strncasecmp(str, "CIRCLE", 6) == 0) return PSP_CTRL_CIRCLE;
	if (strncasecmp(str, "TRIANGLE", 8) == 0) return PSP_CTRL_TRIANGLE;
	if (strncasecmp(str, "LEFT", 4) == 0) return PSP_CTRL_LEFT;
	if (strncasecmp(str, "RIGHT", 5) == 0) return PSP_CTRL_RIGHT;
	if (strncasecmp(str, "UP", 2) == 0) return PSP_CTRL_UP;
	if (strncasecmp(str, "DOWN", 4) == 0) return PSP_CTRL_DOWN;
	if (strncasecmp(str, "SCREEN", 6) == 0) return PSP_CTRL_SCREEN;
	if (strncasecmp(str, "VOLUP", 5) == 0) return PSP_CTRL_VOLUP;
	if (strncasecmp(str, "VOLDOWN", 7) == 0) return PSP_CTRL_VOLDOWN;
	if (strncasecmp(str, "NOTE", 4) == 0) return PSP_CTRL_NOTE;
	return 0;
}

const char* joyButtonName(int btn)
{
	switch ((unsigned int)btn) {
		case PSP_CTRL_START:    return "START";
		case PSP_CTRL_SELECT:   return "SELECT";
		case PSP_CTRL_LTRIGGER: return "LTRIGGER";
		case PSP_CTRL_RTRIGGER: return "RTRIGGER";
		case PSP_CTRL_LEFT:     return "LEFT";
		case PSP_CTRL_RIGHT:    return "RIGHT";
		case PSP_CTRL_UP:       return "UP";
		case PSP_CTRL_DOWN:     return "DOWN";
		case PSP_CTRL_TRIANGLE: return "TRIANGLE";
		case PSP_CTRL_CROSS:    return "CROSS";
		case PSP_CTRL_SQUARE:   return "SQUARE";
		case PSP_CTRL_CIRCLE:   return "CIRCLE";
		case PSP_CTRL_SCREEN:   return "SCREEN";
		case PSP_CTRL_VOLUP:    return "VOLUP";
		case PSP_CTRL_VOLDOWN:  return "VOLDOWN";
		case PSP_CTRL_NOTE:     return "NOTE";
		default:                return "";
	}
}

void joyLoadConfig(cfgFile* config, const char* executable,
	JoySettings* settings, JoyButtons* buttons, JoyRuntime* runtime)
{
	int base_remap, exe_remap;
	float adjust;
	int count;
	int* c;
	int* minv;
	int* maxv;
	int default_modes[7];
	int* modes;
	int i;

	if (!config || !settings || !buttons || !runtime)
		return;

	settings->enabled = (char)(cfgGetInt(config, executable, "enable",
		cfgGetInt(config, "SETTINGS", "enable", settings->enabled)) & 1);

	base_remap = cfgGetInt(config, "SETTINGS", "remap", settings->remap);
	if (base_remap < 0 || base_remap >= 7) base_remap = settings->remap;
	exe_remap = cfgGetInt(config, executable, "remap", base_remap);
	settings->remap = (char)((exe_remap >= 0 && exe_remap < 7) ? exe_remap : base_remap);

	settings->forceanalog = (char)(cfgGetInt(config, executable, "forceanalog",
		cfgGetInt(config, "SETTINGS", "forceanalog", settings->forceanalog)) & 1);
	settings->sensitivity = (short)cfgGetInt(config, executable, "sensitivity",
		cfgGetInt(config, "SETTINGS", "sensitivity", settings->sensitivity));
	settings->smooth = (short)cfgGetInt(config, executable, "smooth",
		cfgGetInt(config, "SETTINGS", "smooth", settings->smooth));
	adjust = cfgGetFloat(config, executable, "adjust",
		cfgGetFloat(config, "SETTINGS", "adjust", settings->adjust / 10.0f));
	settings->adjust = (short)(adjust <= 0 ? 0 : (adjust >= 32.0f ? 320 : (int)((adjust + 0.05f) * 10.0f)));

	settings->threshold = (char)cfgGetInt(config, "SETTINGS", "threshold", settings->threshold);
	settings->idlestop = (char)cfgGetInt(config, "SETTINGS", "idlestop", settings->idlestop);
	settings->idleback = (char)cfgGetInt(config, "SETTINGS", "idleback", settings->idleback);

	runtime->remap_idx = 0;
	c = cfgGetIntv(config, "SETTINGS", "center", 0, &count);
	if (c && count >= 2) {
		settings->center_x = (char)(c[0] < -64 ? -64 : (c[0] > 64 ? 64 : c[0]));
		settings->center_y = (char)(c[1] < -64 ? -64 : (c[1] > 64 ? 64 : c[1]));
	}
	minv = cfgGetIntv(config, "SETTINGS", "min", 0, &count);
	if (minv && count >= 2) {
		settings->min_x = (char)(minv[0] < -128 ? -128 : (minv[0] > 127 ? 127 : minv[0]));
		settings->min_y = (char)(minv[1] < -128 ? -128 : (minv[1] > 127 ? 127 : minv[1]));
	}
	maxv = cfgGetIntv(config, "SETTINGS", "max", 0, &count);
	if (maxv && count >= 2) {
		settings->max_x = (char)(maxv[0] < -128 ? -128 : (maxv[0] > 127 ? 127 : maxv[0]));
		settings->max_y = (char)(maxv[1] < -128 ? -128 : (maxv[1] > 127 ? 127 : maxv[1]));
	}

	for (i = 0; i < 7; i++)
		default_modes[i] = settings->remapmodes[i];
	count = settings->num_remapmodes;
	modes = cfgGetIntv(config, executable, "remapmodes",
		cfgGetIntv(config, "SETTINGS", "remapmodes", default_modes, &count), &count);
	if (modes && count > 0) {
		int n = count < 7 ? count : 7;
		int valid = 1;
		for (i = 0; i < n; i++) {
			if (modes[i] < 0 || modes[i] >= 7) {
				valid = 0;
				break;
			}
		}
		if (valid) {
			settings->num_remapmodes = (char)n;
			for (i = 0; i < n; i++) {
				settings->remapmodes[i] = (char)modes[i];
				if (settings->remap == modes[i])
					runtime->remap_idx = i;
			}
			for (; i < 7; i++)
				settings->remapmodes[i] = 0;
		} else {
			for (i = 0; i < settings->num_remapmodes; i++) {
				if (settings->remap == settings->remapmodes[i])
					runtime->remap_idx = i;
			}
		}
	} else {
		settings->num_remapmodes = 1;
		for (i = 0; i < 7; i++)
			settings->remapmodes[i] = 0;
	}

	buttons->primary = joyMapButton(cfgGetString(config, "BUTTONS", "primarybtn", joyButtonName(buttons->primary)));
	buttons->map = joyMapButton(cfgGetString(config, "BUTTONS", "mapbtn", joyButtonName(buttons->map)));
#ifndef JOYSENS_LITE
	buttons->enable = joyMapButton(cfgGetString(config, "BUTTONS", "enablebtn", joyButtonName(buttons->enable)));
	buttons->sensup = joyMapButton(cfgGetString(config, "BUTTONS", "sensupbtn", joyButtonName(buttons->sensup)));
	buttons->sensdown = joyMapButton(cfgGetString(config, "BUTTONS", "sensdownbtn", joyButtonName(buttons->sensdown)));
	buttons->info = joyMapButton(cfgGetString(config, "BUTTONS", "infobtn", joyButtonName(buttons->info)));
	buttons->reset = joyMapButton(cfgGetString(config, "BUTTONS", "resetbtn", joyButtonName(buttons->reset)));
	buttons->center = joyMapButton(cfgGetString(config, "BUTTONS", "centerbtn", joyButtonName(buttons->center)));
	buttons->calib = joyMapButton(cfgGetString(config, "BUTTONS", "calibbtn", joyButtonName(buttons->calib)));
	buttons->adjustup = joyMapButton(cfgGetString(config, "BUTTONS", "adjustupbtn", joyButtonName(buttons->adjustup)));
	buttons->adjustdown = joyMapButton(cfgGetString(config, "BUTTONS", "adjustdownbtn", joyButtonName(buttons->adjustdown)));
	buttons->smoothup = joyMapButton(cfgGetString(config, "BUTTONS", "smoothupbtn", joyButtonName(buttons->smoothup)));
	buttons->smoothdown = joyMapButton(cfgGetString(config, "BUTTONS", "smoothdownbtn", joyButtonName(buttons->smoothdown)));
	buttons->force = joyMapButton(cfgGetString(config, "BUTTONS", "forcebtn", joyButtonName(buttons->force)));
	buttons->thresholdup = joyMapButton(cfgGetString(config, "BUTTONS", "thresholdupbtn", joyButtonName(buttons->thresholdup)));
	buttons->thresholddown = joyMapButton(cfgGetString(config, "BUTTONS", "thresholddownbtn", joyButtonName(buttons->thresholddown)));
#endif
}
#endif

#ifndef JOYSENS_LITE
int joyShouldShowPanel(const JoyButtons* buttons, const JoyRuntime* runtime,
	unsigned int pad_buttons, int neg)
{
	unsigned int pos_btns;
	if (!buttons || !runtime)
		return 0;
	if (runtime->info)
		return 1;
	pos_btns = neg ? ~pad_buttons : pad_buttons;
	return (buttons->primary && (pos_btns & (unsigned int)buttons->primary) == (unsigned int)buttons->primary) ? 1 : 0;
}

void joyFormatPanel(char* out, size_t out_size, const JoySettings* settings,
	const JoyRuntime* runtime, int real_lx, int real_ly, int adj_lx, int adj_ly,
	int save_error, int init_error, int show_panel, const char* version)
{
	size_t used = 0;
	char line[96];

	panelBufReset(out, out_size);
	if (!out || out_size == 0) return;

	if (init_error) {
		panelBufAppend(out, out_size, used, initErrorMessage(1));
		return;
	}
	if (save_error) {
		used = panelBufAppend(out, out_size, used, saveErrorMessage(1));
#if defined(CONFIG) && !defined(CONFIG_NOSAVE)
		{
			int step = 0, err = 0;
			cfgGetLastSaveError(&step, &err);
			if (step != 0) {
				sprintf(line, "(S%i:%08X)\n", step, (unsigned int)err);
				panelBufAppend(out, out_size, used, line);
			}
		}
#endif
		return;
	}
	if (!show_panel || !settings || !runtime || !version)
		return;

#ifdef DEBUG
	sprintf(line, "Adjusted analog axes: <%+04i,%+04i> -> <%+04i,%+04i>\n",
		real_lx - 128, real_ly - 128, adj_lx - 128, adj_ly - 128);
#else
	sprintf(line, "Adjusted analog axes: <%i,%i> -> <%i,%i>\n",
		real_lx - 128, real_ly - 128, adj_lx - 128, adj_ly - 128);
#endif
	used = panelBufAppend(out, out_size, used, line);
	sprintf(line, "JoySens: version %s - %s (info %s)\n",
		version, settings->enabled ? "on" : "off", runtime->info ? "pinned" : "unpinned");
	used = panelBufAppend(out, out_size, used, line);
	sprintf(line, "Sensitivity: %i%%\n", (int)settings->sensitivity);
	used = panelBufAppend(out, out_size, used, line);
	sprintf(line, "Smooth: %i%%\n", (int)settings->smooth);
	used = panelBufAppend(out, out_size, used, line);
	sprintf(line, "Adjust: %i.%i\n", settings->adjust / 10, settings->adjust - (settings->adjust / 10 * 10));
	used = panelBufAppend(out, out_size, used, line);
	sprintf(line, "Center: <%i,%i> (%i,%i)->(%i,%i)\n",
		(int)settings->center_x, (int)settings->center_y,
		(int)settings->min_x, (int)settings->min_y,
		(int)settings->max_x, (int)settings->max_y);
	used = panelBufAppend(out, out_size, used, line);
	sprintf(line, "Remap: %s\n", panelRemapModeName(settings->remap));
	panelBufAppend(out, out_size, used, line);
}
#endif

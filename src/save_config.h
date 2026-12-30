#ifndef JOYSENS_SAVE_CONFIG_H
#define JOYSENS_SAVE_CONFIG_H

#include "config.h"

typedef struct
{
	short sensitivity, adjust, smooth;
	char enabled;
	char center_x, center_y;
	char min_x, max_x;
	char min_y, max_y;
	char remap, forceanalog;
	char remapmodes[7];
	char num_remapmodes;
	char threshold;
	char idlestop, idleback;
} JoySettings;

int saveSettings(cfgFile* config, const char* executable, const JoySettings* settings);
const char* saveErrorMessage(int failed);

#endif

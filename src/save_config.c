#include <stdio.h>
#include "save_config.h"

const char* saveErrorMessage(int failed)
{
	return failed ? "ERRO AO SALVAR\nAjustes podem estar parciais.\nVerifique o cartao e tente novamente.\n" : 0;
}

int saveSettings(cfgFile* config, const char* executable, const JoySettings* settings)
{
	char buffer[64];
	char* cursor;
	int i;
	if (!config || !executable || !settings || settings->num_remapmodes < 1 || settings->num_remapmodes > 7) return -1;
	if (cfgSetInt(config, executable, "forceanalog", settings->forceanalog) < 0) return -1;
	if (cfgSetInt(config, executable, "remap", settings->remap) < 0) return -1;
	if (cfgSetInt(config, executable, "smooth", settings->smooth) < 0) return -1;
	sprintf(buffer, "%i.%i", settings->adjust / 10, settings->adjust % 10);
	if (cfgSetString(config, executable, "adjust", buffer) < 0) return -1;
	if (cfgSetInt(config, executable, "sensitivity", settings->sensitivity) < 0) return -1;
	if (cfgSetInt(config, executable, "enable", settings->enabled) < 0) return -1;
	cursor = buffer;
	cursor += sprintf(cursor, "%i", settings->remapmodes[0]);
	for (i = 1; i < settings->num_remapmodes; i++) cursor += sprintf(cursor, ",%i", settings->remapmodes[i]);
	if (cfgSetString(config, executable, "remapmodes", buffer) < 0) return -1;
	sprintf(buffer, "<%i,%i>", settings->center_x, settings->center_y);
	if (cfgSetString(config, "SETTINGS", "center", buffer) < 0) return -1;
	sprintf(buffer, "<%i,%i>", settings->min_x, settings->min_y);
	if (cfgSetString(config, "SETTINGS", "min", buffer) < 0) return -1;
	sprintf(buffer, "<%i,%i>", settings->max_x, settings->max_y);
	if (cfgSetString(config, "SETTINGS", "max", buffer) < 0) return -1;
	if (cfgSetInt(config, "SETTINGS", "idlestop", settings->idlestop) < 0) return -1;
	if (cfgSetInt(config, "SETTINGS", "idleback", settings->idleback) < 0) return -1;
	if (cfgSetInt(config, "SETTINGS", "threshold", settings->threshold) < 0) return -1;
	return 0;
}

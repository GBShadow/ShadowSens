#include <stdio.h>
#include "save_config.h"

const char* saveErrorMessage(int failed)
{
	return failed ? "ERRO AO SALVAR\nConfiguracao anterior preservada.\nVerifique o cartao e tente novamente.\n" : 0;
}

int saveSettings(cfgFile* config, const char* executable, const JoySettings* settings)
{
	char forceanalog[16], remap[16], smooth[16], adjust[16];
	char sensitivity[16], enabled[16], remapmodes[32];
	char center[24], minv[24], maxv[24];
	char idlestop[16], idleback[16], threshold[16];
	char* cursor;
	int i;

	if (!config || !executable || *executable == '\0' || !settings)
		return -1;
	if (settings->num_remapmodes < 1 || settings->num_remapmodes > 7)
		return -1;
	if (settings->adjust < 0 || settings->adjust > 320)
		return -1;
	if (settings->remap < 0 || settings->remap > 6)
		return -1;
	for (i = 0; i < settings->num_remapmodes; i++) {
		if (settings->remapmodes[i] < 0 || settings->remapmodes[i] > 6)
			return -1;
	}

	sprintf(forceanalog, "%i", (int)settings->forceanalog);
	sprintf(remap, "%i", (int)settings->remap);
	sprintf(smooth, "%i", (int)settings->smooth);
	sprintf(adjust, "%i.%i", settings->adjust / 10, settings->adjust % 10);
	sprintf(sensitivity, "%i", (int)settings->sensitivity);
	sprintf(enabled, "%i", (int)settings->enabled);

	cursor = remapmodes;
	cursor += sprintf(cursor, "%i", (int)settings->remapmodes[0]);
	for (i = 1; i < settings->num_remapmodes; i++)
		cursor += sprintf(cursor, ",%i", (int)settings->remapmodes[i]);

	sprintf(center, "<%i,%i>", (int)settings->center_x, (int)settings->center_y);
	sprintf(minv, "<%i,%i>", (int)settings->min_x, (int)settings->min_y);
	sprintf(maxv, "<%i,%i>", (int)settings->max_x, (int)settings->max_y);
	sprintf(idlestop, "%i", (int)settings->idlestop);
	sprintf(idleback, "%i", (int)settings->idleback);
	sprintf(threshold, "%i", (int)settings->threshold);

	{
		const cfgEntry entries[13] = {
			{ executable, "forceanalog", forceanalog },
			{ executable, "remap", remap },
			{ executable, "smooth", smooth },
			{ executable, "adjust", adjust },
			{ executable, "sensitivity", sensitivity },
			{ executable, "enable", enabled },
			{ executable, "remapmodes", remapmodes },
			{ "SETTINGS", "center", center },
			{ "SETTINGS", "min", minv },
			{ "SETTINGS", "max", maxv },
			{ "SETTINGS", "idlestop", idlestop },
			{ "SETTINGS", "idleback", idleback },
			{ "SETTINGS", "threshold", threshold }
		};
		return cfgSetEntries(config, entries, 13);
	}
}

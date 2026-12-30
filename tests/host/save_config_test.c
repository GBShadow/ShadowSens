#include <stdio.h>
#include <string.h>
#include "save_config.h"

static int calls;
static int fail_at;
int cfgSetInt(cfgFile* cfg, const char* section, const char* element, int value)
{
    (void)cfg; (void)section; (void)element; (void)value;
    calls++;
    return calls == fail_at ? -1 : 0;
}
int cfgSetString(cfgFile* cfg, const char* section, const char* element, char* value)
{
    (void)cfg; (void)section; (void)element; (void)value;
    calls++;
    return calls == fail_at ? -1 : 0;
}
int main(void)
{
    cfgFile file = {0};
    JoySettings settings = {100, 30, 100, 1, 0, 0, -128, 127, -128, 127, 0, 1, {0, 1, 2, 3, 4, 5, 6}, 7, 112, 32, 32};
    for (fail_at = 1; fail_at <= 13; fail_at++) {
        calls = 0;
        if (saveSettings(&file, "GAME", &settings) != -1 || calls != fail_at) {
            fprintf(stderr, "FAIL error at operation %d, calls %d\n", fail_at, calls);
            return 1;
        }
        if (!saveErrorMessage(1) || !strstr(saveErrorMessage(1), "ERRO AO SALVAR") ||
            !strstr(saveErrorMessage(1), "parciais")) return 1;
    }
    fail_at = 0; calls = 0;
    if (saveSettings(&file, "GAME", &settings) != 0 || calls != 13) {
        fprintf(stderr, "FAIL successful save\n"); return 1;
    }
    if (saveErrorMessage(0) != NULL) return 1;
    puts("PASS save result propagation");
    return 0;
}

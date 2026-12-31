---
id: ERR-012
title: OSD piscava/cortava na tela HOME do POPS e apitype de PS1/ISO ignorava secoes esperadas
date: 2026-12-30
status: resolvido
evidence: verificado
source_refs:
  - repo: joysens
    path: src/panel.h
  - repo: joysens
    path: src/panel.c
  - repo: joysens
    path: src/joy_core.h
  - repo: joysens
    path: src/joy_core.c
  - repo: joysens
    path: src/main.c
  - repo: joysens
    path: tests/host/panel_test.c
  - repo: joysens
    path: tests/host/input_test.c
verified_at: 2026-12-30
---

# OSD piscava/cortava na tela HOME do POPS e apitype de PS1/ISO ignorava secoes esperadas

## Problemas reproduzidos no PSP-3000 (`6.61 ARK-4 cIPL`)

1. **OSD cortada e piscando na tela HOME do POPS:** `setframebuf_hook_func` apagava `debugmsg` imediatamente apos desenhar um frame, lia o buffer sem snapshot protegido por interrupcoes enquanto `adjust_values` podia reescreve-lo linha a linha e desenhava na VRAM pelo endereco cacheado (`0x04000000`) com `sceKernelDcacheWritebackRange`, permitindo conflito com linhas de cache da GPU (GE).
2. **Secao `[POPS]` ignorada e risco de secao invalida em ISOs:** `module_start` testava apenas `apitype == 0x143` (`MS4`) para `POPS`, mas jogos PS1 no Memory Stick usam `0x144` (`PSP_INIT_APITYPE_MS5`) e na memoria interna `0x155` (`EF5`), fazendo o plugin salvar `[ms0:/PSP/GAME/SLUS01476/EBOOT.PBP]` em vez de `[POPS]`. Para ISOs em `0x123..0x126` (UMD-EMU/Inferno), o caminho caia no nome longo do arquivo `.iso` (com espacos) em vez de ler o ID de 10 caracteres em `disc0:/UMD_DATA.BIN`.

## Correcoes aplicadas

- `src/panel.h/.c`: adicionados `PANEL_OSD_TTL_FRAMES` (`12`), `panelResolveDrawAddr` (usa o espelho de VRAM sem cache `0x44000000..0x44200000` sem flush de D-cache; mantem flush apenas para RAM de usuario) e `panelStepTtl` (mantem a OSD viva por ate 12 frames entre leituras de controle e nunca expira quando fixada ou em erro).
- `src/main.c`: `setframebuf_hook_func` agora captura um snapshot local de `debugmsg` sob `pspSdkDisableInterrupts`/`pspSdkEnableInterrupts` antes de chamar `dbgprint`.
- `src/joy_core.h/.c` e `src/main.c`: extraida `joySelectSection`, reconhecendo `0x143`/`0x144`/`0x155` como `"POPS"`, lendo `disc0:/UMD_DATA.BIN` diretamente para `0x120` e `0x123..0x126` (so chamando `sceUmdActivate` se `disc0:` nao estiver montado) e usando `"SETTINGS"` quando o caminho excede 63 bytes ou contem espacos.

## Verificacao e pendencia

Os testes no computador (`tests/host/panel_test.c`, `tests/host/input_test.c` via `tests/host/run_all.py`) e a compilacao PSPSDK Docker (`lite` e `full`) cobrem a logica de endereco sem cache, TTL e selecao de secao. A revalidacao visual da OSD na tela HOME do POPS e do salvamento em `[POPS]` e por UMD ID no PSP-3000 ainda esta pendente antes de promover para `release/SEPLUGINS/`.

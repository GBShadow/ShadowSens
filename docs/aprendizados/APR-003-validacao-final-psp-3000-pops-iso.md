---
id: APR-003
title: Validacao final no PSP-3000 em VSH, ISO e POPS e limitacao de buffer unico
date: 2026-12-31
status: vigente
transferivel: projeto
evidence: verificado
source_refs:
  - repo: joysens
    path: src/main.c
  - repo: joysens
    path: src/panel.c
  - repo: joysens
    path: src/config.c
  - repo: joysens
    path: src/joy_core.c
  - repo: joysens
    path: release/SEPLUGINS/joysens.prx
  - repo: joysens
    path: release/SEPLUGINS/joysens_lite.prx
verified_at: 2026-12-31
---

# Validacao final no PSP-3000 em VSH, ISO e POPS e limitacao de buffer unico

## Ambiente e binarios promovidos

- **Hardware:** PSP-3000 (`6.61 ARK-4 cIPL`)
- **Plugins ativos:** `category_lite.prx` (`vsh`), `cwcheat.prx` e `pspstates.prx` (`game`), `cwcheatpops.prx` (`pops`, com `SCREENSHT BTN= 0x0`)
- **`joysens.prx` (`full`):** `39746` bytes, SHA-256 `4b0fbe9f20b34cb1bbe79041045d823189685bc3115ef1ecb5a0e733bb7bb22d`
- **`joysens_lite.prx` (`lite`):** `21886` bytes, SHA-256 `f2eea8955c3cf8d5c1842b25313cf360dd64f3ce64ebeb3aa26a265cdca0d94e`

## Resultados confirmados em hardware real

- **`VSH` (XMB):** carregamento sem travamento, navegacao analogica, OSD limpa e salvamento/recarga atomica em `[VSH]` (`sensitivity = 90`, `adjust = 0.3`, `smooth = 70`, preservando `remap = 2` e `remapmodes = 0,2`).
- **Jogo PSP ISO (`ULJM-05479`):** carregamento sem travamento, analogico, OSD limpa e deteccao automatica do UMD ID via `disc0:/UMD_DATA.BIN` com salvamento atomico em `[ULJM-05479]` (`sensitivity = 80`, `adjust = 2.0`, `smooth = 120`).
- **Modo `POPS` (`apitype = 0x144`):** carregamento sem travamento, analogico funcional, edicao de ajustes, autorrecuperacao de `joysens.ini.bak` de `0` bytes, salvamento atomico em `[POPS]` (`sensitivity = 120`, `adjust = 2.8`, `smooth = 80`, `remap = 0`) e ausencia de tela preta apos desativar `SCREENSHT BTN` no `cwcheatpops.ini`.
- **Variante `lite`:** carregamento e analogico sem erros, mantendo `joysens.ini` inalterado.
- **Integridade do arquivo:** `D:\SEPLUGINS\joysens.ini` gravado sem bytes nulos e sem sobras `.tmp`, `.bak` ou `.cut`.

## Limitacoes conhecidas e fora da matriz testada

- **Corrida visual em buffer unico no `POPS`:** como o POPS desenha o gameplay (`0x041BC000`) e a tela HOME (`0x09410000`) em buffer unico sem chamar `sceDisplaySetFrameBuf` a cada frame, a escrita transparente pelo espelho sem cache (`0x40000000`) elimina o borrao de D-cache e o piscar, mas o proprio jogo/HOME pode ocasionalmente desenhar faixas com as cores de fundo por cima de parte da OSD (voltando ao normal conforme a fase muda). `VSH` e jogos PSP de buffer duplo nao apresentam esse efeito.
- **Conflito externo documentado:** `cwcheatpops.ini` usa por padrao `SCREENSHT BTN= 0x800000` (`PSP_CTRL_NOTE`), que colide com `primarybtn = NOTE` do ShadowSens no modo `POPS` (causando tela preta por ~3 segundos e disputa de I/O durante `NOTE + CIRCLE`). Para uso conjunto, desative o screenshot no `cwcheatpops.ini` (`0x0`) ou altere `primarybtn` no `joysens.ini`.
- **Fora da matriz verificada em hardware:** outros modelos de PSP (`1000`/`2000`/`Go`/`Street`), outros firmwares, perda fisica de energia durante gravacao, falha parcial real de hooks e paridade numerica exata entre `src/minimath.c` e `powf` de `<math.h>`.

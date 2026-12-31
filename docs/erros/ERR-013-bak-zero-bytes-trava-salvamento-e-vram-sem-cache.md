---
id: ERR-013
title: Backup de 0 bytes bloqueava salvamentos futuros e VRAM sem cache degrada display no POPS
date: 2026-12-30
status: resolvido
evidence: verificado
source_refs:
  - repo: joysens
    path: src/config.h
  - repo: joysens
    path: src/config.c
  - repo: joysens
    path: src/panel.c
  - repo: joysens
    path: src/joy_core.c
  - repo: joysens
    path: tests/host/save_config_test.c
  - repo: joysens
    path: tests/host/panel_test.c
verified_at: 2026-12-30
---

# Backup de 0 bytes bloqueava salvamentos futuros e VRAM sem cache degrada display no POPS

## Evidencia coletada no PSP-3000 (`6.61 ARK-4 cIPL`)

- Apos o travamento no POPS com o build `7989ac1`, a inspecao de `D:\SEPLUGINS\` revelou `joysens.ini.bak` com **0 bytes** (`22:15:18`), sem `joysens.ini.tmp`, enquanto `joysens.ini` permanecia em `22:02:38` (`836` bytes).
- Como `cfgSetEntries` criava um arquivo-sonda `.bak` com `PSP_O_WRONLY | PSP_O_CREAT | PSP_O_EXCL` antes de iniciar a copia e recusava qualquer `.bak` existente, uma falha/interrupcao entre a criacao e a remocao do arquivo-sonda passava a bloquear **todos** os salvamentos subsequentes (tanto no POPS quanto no XMB).
- No mesmo build, `panelResolveDrawAddr` passou a escrever diretamente no espelho de VRAM sem cache (`0x44000000`) dentro de `sceDisplaySetFrameBuf`, gerando milhares de escritas nao-cacheadas por frame. Alem disso, a mensagem `ERRO AO SALVAR` nao indicava a etapa nem o codigo de erro `sceIo`.

## Correcoes aplicadas

- `src/config.h/.c`: removida a criacao antecipada de `.bak` com `O_CREAT | O_EXCL`. A verificacao agora abre `.bak` com `PSP_O_RDONLY`: arquivos `.bak` com tamanho `> 0` continuam protegidos (recusa sobrescrever backup real), enquanto um `.bak` obsoleto de **0 bytes** ou `.tmp` residual e removido com seguranca. Adicionada `cfgGetLastSaveError(step, err)` registrando etapa (`S1..S8`) e codigo de retorno `sceIo`.
- `src/joy_core.c`: quando ha erro de salvamento na variante `full`, a OSD exibe `(S<etapa>:<codigo_hex>)` junto a `ERRO AO SALVAR`.
- `src/panel.c`: `panelResolveDrawAddr` voltou a usar o endereco cacheado (`addr & ~0x40000000U`) com `sceKernelDcacheWritebackRange` limitado as linhas efetivamente desenhadas, mantendo o snapshot sob interrupcoes desabilitadas e o TTL de `12` frames em `src/main.c`.

## Verificacao e pendencias

- `tests/host/save_config_test.c` cobre recuperacao automatica de `.bak` de 0 bytes e `.tmp` residual, preservacao de `.bak` nao vazio (`step == 2`) e limpeza final. `tests/host/panel_test.c` cobre normalizacao para endereco cacheado com flush.
- A revalidacao no PSP-3000 (`6.61 ARK-4 cIPL`) deve confirmar: autorrecuperacao sobre o `joysens.ini.bak` de 0 bytes ja presente em `D:\SEPLUGINS\`, salvamento funcional em `[POPS]` e `[VSH]`, ausencia de travamento no POPS e comportamento visual da OSD na tela HOME do PS1.

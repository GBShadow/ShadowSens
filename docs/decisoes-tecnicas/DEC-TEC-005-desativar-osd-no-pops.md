---
id: DEC-TEC-005
title: Desativar overlay OSD no modo POPS preservando analogico e salvamento
date: 2026-12-30
status: superada
superseded_by: DEC-TEC-006
evidence: verificado
source_refs:
  - repo: joysens
    path: src/main.c
  - repo: joysens
    path: src/panel.c
  - repo: joysens
    path: tests/host/panel_test.c
verified_at: 2026-12-30
---

# Desativar overlay OSD no modo POPS preservando analogico e salvamento

## Contexto observado no PSP-3000 (`6.61 ARK-4 cIPL`)

Apos testar tres abordagens de OSD no modo `POPS` (`api=0x144`):

1. Apenas no hook `sceDisplaySetFrameBuf` (VRAM cacheada): OSD ausente durante o gameplay (`0x041BC000` sem novos flips por ~27s) e cortada/piscando na tela HOME (`0x09410000`).
2. Com VRAM sem cache (`0x44000000`): edicoes na HOME so apareciam ao soltar e apertar `NOTE` novamente e o jogo travou durante o uso.
3. Com redraw automatico a partir de `ctrl_hook_func` e fundo opaco (`11ae815`): atualizacao ficou em tempo real, mas a tela inteira (`480x272`) ficava preta enquanto `NOTE` estava pressionado e levava ~3 segundos para retornar ao jogo/HOME apos soltar.

Em contraste, no `VSH` (XMB) e no jogo PSP (`ULJM-05479`), a OSD funcionou normalmente em todas as etapas.

## Decisao

Por decisao do usuario, o codigo de desenho da OSD foi simplificado (removendo o fallback de `ctrl_hook_func`, `panelShouldDrawFromCtrl` e o fundo opaco `solid_bg`) e a instalacao do hook `sceDisplaySetFrameBuf` passou a ser ignorada quando `g_executable` e `"POPS"` (`apitype` `0x143`, `0x144` ou `0x155`).

No modo `POPS` permanecem ativos o ajuste do analogico, todos os 7 modos de remapeamento, as combinacoes de edicao por botoes e o salvamento atomico na secao `[POPS]`. No `VSH` e em jogos PSP, a OSD segue ativa com snapshot sob interrupcoes desabilitadas, TTL de 12 frames, endereco cacheado com `sceKernelDcacheWritebackRange` limitado e alpha opaco (`0xFF000000U`) na sombra 32bpp.

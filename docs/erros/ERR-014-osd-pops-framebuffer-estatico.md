---
id: ERR-014
title: OSD ausente no gameplay do POPS e sem atualizacao ao editar na tela HOME
date: 2026-12-30
status: resolvido
evidence: verificado
source_refs:
  - repo: joysens
    path: src/panel.h
  - repo: joysens
    path: src/panel.c
  - repo: joysens
    path: src/main.c
  - repo: joysens
    path: tests/host/panel_test.c
verified_at: 2026-12-30
---

# OSD ausente no gameplay do POPS e sem atualizacao ao editar na tela HOME

## Diagnostico coletado no PSP-3000 (`6.61 ARK-4 cIPL`)

Com a sonda temporaria de diagnostico no modo `POPS` (`api=0x144`), o log `joysens_osd.log` revelou:

- No gameplay de PS1, o POPS definiu `[3] p=2 a=0x041BC000 w=512 psm=0 s=1` uma unica vez e nao chamou `sceDisplaySetFrameBuf` novamente por ~27 segundos (`ctrl=261..1868`, `fb=161`). Como o plugin so desenhava dentro de `setframebuf_hook_func`, a OSD nunca aparecia no gameplay.
- Na tela HOME do PS1, o POPS usou `[4] p=2 a=0x09410000 w=512 psm=0 s=1` (RAM de usuario em buffer unico/estatico, 16bpp RGB565), com apenas ~1 chamada de `sceDisplaySetFrameBuf` a cada ~5,8 leituras de controle (`fb=162..533`, `ctrl=1868..4028`). Assim, ao editar valores segurando `NOTE`, o texto so atualizava quando `NOTE` era solto e pressionado de novo, e o fundo transparente deixava partes cortadas/sobrando.

## Correcao aplicada

- `src/panel.h/.c`: adicionados `panelShouldDrawFromCtrl(has_valid_fb, active, stale_ctrl_ticks, text_changed)` (ignora apps normais de 60 Hz onde `setframebuf` roda a cada frame; ativa fallback quando o texto muda apos 3 ticks sem `setframebuf` ou a cada 4 ticks) e `panelDrawTextEx(..., solid_bg)` (quando `solid_bg=1`, preenche fundo opaco atras dos glifos e limpa o fim da linha ate 44 colunas para evitar digitos fantasmas). O alpha da sombra em 32bpp foi ajustado para `0xFF000000U`.
- `src/main.c`: `setframebuf_hook_func` registra o ultimo framebuffer valido (`g_last_fb_*`) e zera `g_stale_ctrl_ticks`. `adjust_values` aciona `dbgprint_ex(..., solid_bg=1)` fora da secao critica de interrupcoes apenas quando `panelShouldDrawFromCtrl` retorna `1`, preservando 100% do comportamento transparente em `VSH` e jogos PSP.

## Verificacao e pendencia

Os testes em `tests/host/panel_test.c` cobrem `panelShouldDrawFromCtrl`, sombra 32bpp opaca (`0xFF000000U`) e preenchimento/limpeza de linha com `solid_bg=1`. A validacao visual final no PSP-3000 (gameplay de PS1 e edicao ao vivo na tela HOME) permanece pendente antes de promover para `release/SEPLUGINS/`.

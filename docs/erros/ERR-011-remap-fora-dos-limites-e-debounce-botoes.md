---
id: ERR-011
title: Modos de remapeamento fora da faixa, debounce ausente e visibilidade do painel invertida
date: 2026-12-30
status: resolvido
evidence: verificado
source_refs:
  - repo: joysens
    path: src/joy_core.h
  - repo: joysens
    path: src/joy_core.c
  - repo: joysens
    path: src/main.c
  - repo: joysens
    path: tests/host/input_test.c
verified_at: 2026-12-30
---

# Modos de remapeamento fora da faixa, debounce ausente e visibilidade do painel invertida

Na carga de configuracao anterior, `remap` negativo passava por `% 7` (em C, `-1 % 7 == -1`), permitindo indice negativo na tabela de nomes de remapeamento, e valores de `remapmodes` fora de `0..6` eram aceitos sem validacao. No tratamento de botoes, `savebtn`, `thresholdupbtn` e `thresholddownbtn` nao atualizavam `last_tick = this_tick`, quebrando o debounce. Alem disso, na revisao da extracao, a checagem de visibilidade do painel (`show_panel`) em jogos com logica negativa (`neg == 1`) testava `primary` diretamente contra `btns` invertido, mantendo o painel visivel quando o botao nao estava pressionado.

A logica pura de configuracao, mapeamento de eixos, modos de remapeamento 0..6, combinacoes de botoes, visibilidade do painel (`joyShouldShowPanel`) e formatacao foi extraida para `src/joy_core.h` e `src/joy_core.c` (compilados nas variantes `lite` e `full`). Valores de `remap` e `remapmodes` agora sao validados na faixa `0..6` com precedencia `[executavel] -> [SETTINGS] -> padrao`, os tres debounces ausentes foram corrigidos e `save_requested` / `g_quit` foram marcados como `volatile`.

Os testes em `tests/host/input_test.c` (executados via `tests/host/run_input.py` e `tests/host/run_all.py`) cobrem carga do INI distribuido sem alteracao de bytes, entradas invalidas, `joyMapAxis`, modos 0..6, logica positiva e negativa, `joyShouldShowPanel`, combinacoes `full` e restricoes `lite`. Os testes no computador usam `powf` de `<math.h>`, enquanto o build PSP usa `src/minimath.c`; a paridade matematica e a execucao no hardware PSP real permanecem pendentes.

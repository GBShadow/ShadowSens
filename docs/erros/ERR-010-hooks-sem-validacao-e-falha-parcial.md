---
id: ERR-010
title: Instalacao de hooks sem validacao de opcode, sem limite de varredura e com falha parcial
date: 2026-12-30
status: resolvido
evidence: verificado
source_refs:
  - repo: joysens
    path: src/hook.c
  - repo: joysens
    path: src/main.c
  - repo: joysens
    path: tests/host/hook_test.c
verified_at: 2026-12-30
---

# Instalacao de hooks sem validacao de opcode, sem limite de varredura e com falha parcial

A funcao `hook_function` anterior nao verificava se o stub continha instrucao `J` (`0x08000000`), decodificando um `jr ra` (`0x03E00008`) nao resolvido como o endereco `0x8F800020`, e percorria memoria em loop sem limite quando nao havia instrucao `JAL`. Em `src/main.c`, `g_ctrl_common` e `g_setframebuf` eram preenchidos apos o patch ativo, nao havia verificacao de destino comum entre os quatro hooks, falhas parciais deixavam patches ativos, `module_start` nao protegia `g_executable` nulo antes de `stristr` e `higher_fw_flag` era atribuido apos criar a thread.

A correcao separa validacao MIPS e instalacao em duas fases em `src/hook.c`, garante atribuicao dos ponteiros originais antes do patch, reverte hooks em falha ou encerramento, protege `g_executable` nulo, define `higher_fw_flag` antes de iniciar a thread e tira snapshot de `g_settings` sob interrupcoes desabilitadas antes de salvar. Os testes no computador passaram e ambas as variantes compilaram no Docker; validacao em hardware PSP continua pendente.

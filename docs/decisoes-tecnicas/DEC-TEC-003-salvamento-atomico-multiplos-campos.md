---
id: DEC-TEC-003
title: Salvar todos os campos do INI em uma unica troca atomica
date: 2026-12-30
status: vigente
evidence: verificado
source_refs:
  - repo: joysens
    path: src/config.h
  - repo: joysens
    path: src/config.c
  - repo: joysens
    path: src/save_config.c
  - repo: joysens
    path: tests/host/save_config_test.c
verified_at: 2026-12-30
---

# Salvar todos os campos do INI em uma unica troca atomica

Esta decisao supera `DEC-TEC-001` e `DEC-TEC-002`. Em vez de treze chamadas independentes de `cfgSetInt`/`cfgSetString` (que podiam deixar o arquivo com parte dos campos gravados em caso de erro intermediario), `cfgSetEntries` valida todas as entradas antes de tocar o sistema de arquivos, copia o INI original uma unica vez para `<nome>.tmp`, aplica todas as alteracoes no arquivo temporario e so entao executa a troca com backup `<nome>.bak` e tentativa de reversao se a segunda renomeacao falhar.

Se nenhum campo mudou, a troca e evitada. Os tres buffers de 512 bytes usados na pilha em `trimWorkingFile`, `cfgSetStringWorking` e `cfgSetEntries` foram unificados em um unico buffer estatico para reduzir pressao sobre a pilha de 4 KB da thread no PSP, e o corte do arquivo so ocorre quando o novo tamanho e menor que o anterior. Em caso de falha, `saveErrorMessage` exibe mensagem em ASCII puro informando que a configuracao anterior foi preservada.

A variante lite permanece sem salvamento. Os testes no computador cobrem injecao de falha em escrita, falhas de renomeacao e recuperacao via `.bak`; semantica real de renomeacao e perda de energia no hardware PSP permanecem pendentes.

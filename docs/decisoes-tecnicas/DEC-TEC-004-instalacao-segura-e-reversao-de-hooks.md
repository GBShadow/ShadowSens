---
id: DEC-TEC-004
title: Instalar hooks de controle em duas fases com reversao em falha
date: 2026-12-30
status: vigente
evidence: verificado
source_refs:
  - repo: joysens
    path: src/hook.h
  - repo: joysens
    path: src/hook.c
  - repo: joysens
    path: src/main.c
  - repo: joysens
    path: tests/host/hook_test.c
verified_at: 2026-12-30
---

# Instalar hooks de controle em duas fases com reversao em falha

Os quatro hooks de controle (`sceCtrlReadBufferPositive`, `sceCtrlPeekBufferPositive`, `sceCtrlReadBufferNegative` e `sceCtrlPeekBufferNegative`) agora passam por duas fases: primeiro validam opcode `J`, localizam `JAL` com limite de varredura (`HOOK_SCAN_LIMIT = 64`) e confirmam que todos compartilham o mesmo destino interno sem modificar memoria; somente depois, com interrupcoes desabilitadas, publicam `g_ctrl_common`, aplicam os patches e invalidam os caches.

Se qualquer etapa falhar, nenhum hook parcial permanece ativo, o plugin retorna erro em `main_thread` e, na variante `full`, tenta exibir a mensagem de falha via `sceDisplaySetFrameBuf` por cerca de 5 segundos antes de desfazer o hook de display. Em `module_stop` e `module_reboot_before`, os hooks registrados sao restaurados. Os testes no computador validam decodificacao MIPS, limite de varredura, inconsistencia de destino, falha parcial e restauracao; a execucao real no PSP permanece pendente.

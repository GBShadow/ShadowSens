---
id: ERR-004
title: Estado obsoleto e falhas de validação na configuração
date: 2026-12-30
status: resolvido
evidence: verificado
source_refs:
  - repo: joysens
    path: src/config.c
  - repo: joysens
    path: tests/host/config_read_test.c
verified_at: 2026-12-30
---

# Estado obsoleto e falhas de validação na configuração

Testes com I/O simulado reproduziram leitura obsoleta ao reabrir um INI substituído, aceitação de inteiros inválidos e vazamento de descritor ao salvar valor inalterado. O estado de leitura agora é reiniciado a cada operação, inteiros e listas inválidos usam os padrões e o descritor é fechado no retorno antecipado. O teste também verifica tratamento de falha de abertura. `make -C src lite full` concluiu no Docker com PSPSDK.

Esta correção não comprova preservação de dados em gravações parciais, tratamento de todas as falhas de I/O ou funcionamento no PSP.

---
id: ERR-005
title: Falha de leitura de INI interpretada como fim de arquivo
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

# Falha de leitura de INI interpretada como fim de arquivo

No teste de I/O simulado, uma falha após 20 bytes de leitura fez `cfgGetString` retornar apenas o primeiro caractere de um valor como se fosse completo. A leitura agora distingue erro de fim de arquivo, usa o valor padrão em caso de erro e cancela o salvamento quando falham a leitura preparatória ou o posicionamento do arquivo. Os testes verificam também uma nova leitura após falhas transitórias.

A proteção contra falha ou escrita parcial durante a própria gravação ainda não está implementada. O teste não comprova a operação no PSP real.

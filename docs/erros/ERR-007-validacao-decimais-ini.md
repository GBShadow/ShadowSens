---
id: ERR-007
title: Decimais inválidos do INI eram aceitos parcialmente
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

# Decimais inválidos do INI eram aceitos parcialmente

O teste de leitura com I/O simulado reproduziu a aceitação de valores decimais com texto excedente ou expoente incompleto. A conversão anterior também acumulava dígitos em inteiro sem verificar seu limite.

`cfgGetFloat` valida o formato completo e os limites do conversor legado antes de usá-lo; dados inválidos retornam o padrão informado pelo chamador. O teste cobre decimais positivos e negativos, notação científica, texto excedente, expoente inválido e valores grandes. O limite de mantissa inteira e o limite de expoente efetivo são conservadores; números fora desses limites usam o padrão. A execução no PSP continua pendente.

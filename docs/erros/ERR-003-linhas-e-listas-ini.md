---
id: ERR-003
title: Linhas longas geram entradas falsas e listas informam tamanho incorreto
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

# Linhas longas geram entradas falsas e listas informam tamanho incorreto

O teste de leitura com I/O simulado demonstrou que a segunda parte de uma linha maior que o buffer era interpretada como entrada independente. Um teste de uma lista com 17 inteiros demonstrou contagem 17 apesar do limite de 16 posições no vetor de retorno.

A leitura consome linhas excessivas sem interpretá-las em partes e aceita uma última linha sem quebra final. A contagem da lista agora corresponde aos itens efetivamente armazenados. O teste cobre esses casos e uma gravação seguida de releitura. Ambas as variantes foram compiladas; a validação no PSP permanece pendente.

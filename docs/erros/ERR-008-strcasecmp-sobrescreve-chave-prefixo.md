---
id: ERR-008
title: strcasecmp aceitava prefixo e sobrescrevia chave ou secao errada
date: 2026-12-30
status: resolvido
evidence: verificado
source_refs:
  - repo: joysens
    path: src/kernelLibcEx.c
  - repo: joysens
    path: src/config.c
  - repo: joysens
    path: tests/host/config_read_test.c
  - repo: joysens
    path: tests/host/save_config_test.c
verified_at: 2026-12-30
---

# strcasecmp aceitava prefixo e sobrescrevia chave ou secao errada

A implementacao local de `strcasecmp` em `src/kernelLibcEx.c` delegava para `strncasecmp(s1, s2, strlen(s1))`. Quando o primeiro argumento era prefixo do segundo, a comparacao retornava zero: `[S]` correspondia a `[SETTINGS]` e a chave `remap` correspondia a `remapmodes`. Nos testes no computador com as funcoes de string do proprio projeto ativadas, a leitura retornou a secao errada e o salvamento em `[VSH]` sobrescreveu `remap` com o valor de `remapmodes`.

A comparacao agora percorre ambas as strings ate o terminador e usa `unsigned char`. Alem disso, a insercao de nova chave ao final de secao sem quebra de linha passou a inserir `\n` antes da nova linha, e a leitura de secao em cache verifica erro antes de prosseguir. A validacao no dispositivo PSP permanece pendente.

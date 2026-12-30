---
id: ERR-002
title: Leitura de INI sobrescreve memória com nomes longos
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

# Leitura de INI sobrescreve memória com nomes longos

O analisador próprio recebia `%s` sem largura para nomes de seção e chaves armazenados em vetores de 64 bytes. O teste do caminho `cfgGetString`, compilado para Windows com I/O PSP simulado, encerrou com violação de acesso ao ler uma seção de 100 caracteres antes da correção.

A leitura agora limita as conversões, ignora nomes acima de 63 caracteres e mantém seções longas como limites de seção. O teste cobre nomes longos, chave válida de 63 caracteres, entrada válida subsequente e valores do INI distribuído. Ambas as variantes compilaram com PSPSDK. O teste usa I/O simulado e não substitui validação no hardware.

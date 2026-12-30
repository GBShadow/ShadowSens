---
id: DEC-TEC-002
title: Exibir falhas de salvamento no painel do plugin
date: 2026-12-30
status: superada
superseded_by: DEC-TEC-003
evidence: verificado
source_refs:
  - repo: joysens
    path: src/main.c
  - repo: joysens
    path: src/save_config.c
  - repo: joysens
    path: tests/host/save_config_test.c
verified_at: 2026-12-30
---

# Exibir falhas de salvamento no painel do plugin

Na variante full, a sequência de configuração interrompe no primeiro erro e sinaliza o resultado ao painel existente. O aviso permanece até uma tentativa bem-sucedida e informa que parte dos ajustes pode ter sido salva. A variante lite não salva configurações.

O teste no computador injeta falha em cada operação de salvamento e verifica a mensagem correspondente; a integração gráfica foi inspecionada e compilada. A exibição visual depende do hook de framebuffer, que o documento original informa não funcionar em todos os jogos. A validação no PSP permanece pendente.

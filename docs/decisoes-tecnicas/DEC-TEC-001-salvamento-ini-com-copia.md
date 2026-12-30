---
id: DEC-TEC-001
title: Salvar configurações em cópia antes de substituir o INI
date: 2026-12-30
status: superada
superseded_by: DEC-TEC-003
evidence: verificado
source_refs:
  - repo: joysens
    path: src/config.c
  - repo: joysens
    path: tests/host/config_read_test.c
verified_at: 2026-12-30
---

# Salvar configurações em cópia antes de substituir o INI

O salvamento prepara uma cópia temporária e verifica as operações de leitura, escrita e fechamento antes de alterar o caminho original. A troca guarda o original em arquivo `.bak`; caso a segunda renomeação falhe, tenta restaurá-lo. Se o INI estiver ausente e houver backup, a próxima abertura tenta restaurá-lo. Arquivos temporários e backups existentes não são sobrescritos.

Os testes usam I/O simulado no Windows. A semântica de renomeação, interrupção de energia e persistência no dispositivo PSP ainda precisa de validação. Não há garantia de atomicidade para a sequência de vários campos de `save_config`, e essa função ainda não propaga os erros ao usuário.

---
id: ERR-006
title: Gravação parcial do INI podia ser reportada como sucesso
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

# Gravação parcial do INI podia ser reportada como sucesso

O teste de I/O simulado reproduziu sucesso após escrita parcial no arquivo original. A gravação agora ocorre em cópia e o retorno das operações de escrita é conferido. Os testes simulam escrita parcial, falha na substituição, recuperação do backup e redução de valor; comparam os bytes originais após os erros. A proteção cobre os cenários simulados e não comprova durabilidade contra perda de energia no PSP.

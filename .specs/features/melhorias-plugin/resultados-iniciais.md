# Resultados iniciais

## Compilação

Em 2026-12-30, `docker run --rm -v "${PWD}:/work" -w /work pspdev/pspdev:latest make -C src lite full` terminou com código 0 e gerou os dois PRX. Permanecem avisos do compilador. Compilar não prova funcionamento no PSP.

## PPSSPP

Executável instalado: versão 2.0.2. A [documentação oficial do PPSSPP](https://www.ppsspp.org/docs/reference/plugins/) informa que plugins PSP tradicionais de CFW, `SEPLUGINS` e funções de kernel não são suportados. Este projeto é um plugin de kernel e usa `SEPLUGINS` (`src/Makefile` e `release/SEPLUGINS/game.txt`). O carregamento real não foi tentado nem comprovado; a documentação indica bloqueio para o mecanismo existente. A validação de hooks e integração permanece pendente no PSP real.

## Analisador de configuração

Um teste temporário de caixa com sentinela compilou no computador a função `sscanf` extraída de `src/kernelLibcEx.c` e passou 100 caracteres a `%s` com destino de 64 bytes. A sentinela adjacente foi alterada. `src/config.c` chama o mesmo analisador com `%s` sem largura em buffers de 64 bytes, o que justifica um teste de regressão pelo caminho completo de leitura antes da correção. O teste isolado não prova por si só que um INI específico chegou a causar corrupção no PSP.

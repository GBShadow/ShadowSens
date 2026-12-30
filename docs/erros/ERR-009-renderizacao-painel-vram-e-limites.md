---
id: ERR-009
title: Renderizacao do painel usava vram nao inicializado, stride fixo e indice sem limite
date: 2026-12-30
status: resolvido
evidence: verificado
source_refs:
  - repo: joysens
    path: src/panel.h
  - repo: joysens
    path: src/panel.c
  - repo: joysens
    path: src/main.c
  - repo: joysens
    path: tests/host/panel_test.c
verified_at: 2026-12-30
---

# Renderizacao do painel usava vram nao inicializado, stride fixo e indice sem limite

A rotina `dbgprint` anterior apresentava aviso e risco real de usar `vram` sem inicializacao quando o texto continha apenas quebras de linha, usava stride fixo de 512 pixels ignorando o parametro `width`, nao validava `psm` nem o limite final do framebuffer, rejeitava a RAM estendida de 64 MB do PSP-2000+ (`0x0A000000..0x0C000000`), indexava a tabela de fontes `msx` com `char` com sinal (gerando indice negativo `-232` para `0xE3`) e calculava o flush de cache a partir do ultimo ponteiro desenhado em vez do maior deslocamento. Alem disso, `DEBUG_PRINTF` podia ultrapassar o buffer de mensagem e `g_remapmodes[g_settings.remap]` usava `char` sem validacao de faixa.

A logica de validacao, renderizacao e formatacao limitada foi extraida para `src/panel.c` e `src/panel.h` (compilados apenas na variante `full`), usando apenas `strlen`/`memcpy` sem introduzir novos imports de kernel. O painel agora valida endereco, largura (multiplo de 64 entre 480 e 2048), `psm` (0..3) e tamanho total do buffer, usa `unsigned char` na fonte, preserva o maior alcance de flush mesmo apos quebra vertical e evita flush quando nada foi desenhado. Os avisos de `vram` e `-Wchar-subscripts` desapareceram na compilacao PSPSDK e os testes no computador passaram; a exibicao visual no PSP real permanece pendente.

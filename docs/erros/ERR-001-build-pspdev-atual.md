---
id: ERR-001
title: Build com PSPSDK atual falha em código C legado
date: 2026-12-30
status: resolvido
evidence: verificado
source_refs:
  - repo: joysens
    path: src/main.c
  - repo: joysens
    path: src/config.c
  - repo: joysens
    path: src/kernelLibcEx.c
  - repo: joysens
    path: .github/workflows/build.yml
verified_at: 2026-12-30
---

# Build com PSPSDK atual falha em código C legado

O compilador da imagem `pspdev/pspdev:latest` rejeitou chamadas sem declaração de `strnicmp` e `stricmp`, ponteiros incompatíveis para a configuração e os hooks, e ponteiros sem qualificação `const` nos conversores numéricos. A ligação também falhou por referência não resolvida a `atoi` na libc de kernel.

A correção usa as funções de comparação sem distinção de caixa disponíveis no projeto, passa valores com tipos compatíveis aos hooks e conversores e usa o conversor inteiro local para configuração. O vetor padrão de modos é convertido para inteiros antes da leitura e a quantidade é limitada à capacidade do destino.

Verificação: `make -C src lite full` na imagem Docker `pspdev/pspdev:latest` concluiu e gerou `joysens_lite.prx` e `joysens.prx`. Permanecem avisos preexistentes de compilação, inclusive de qualificadores `const`, variáveis não usadas e possível uso de `vram` não inicializado.

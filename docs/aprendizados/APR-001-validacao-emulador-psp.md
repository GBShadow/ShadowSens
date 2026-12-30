---
id: APR-001
title: Limites do PPSSPP para plugins de kernel
date: 2026-12-30
status: vigente
evidence: verificado
source_refs:
  - repo: joysens
    path: src/Makefile
  - repo: joysens
    path: release/SEPLUGINS/game.txt
---

# Limites do PPSSPP para plugins de kernel

O ShadowSens é compilado com bibliotecas de kernel e distribuído como plugin de CFW em `SEPLUGINS`. A [documentação do PPSSPP](https://www.ppsspp.org/docs/reference/plugins/) informa que plugins tradicionais e funções de kernel não são suportados. Testes de algoritmos isolados podem contribuir para a regressão, mas não demonstram que o PRX carregou nem que seus hooks funcionam no PSP real.

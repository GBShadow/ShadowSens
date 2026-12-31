---
id: DEC-TEC-006
title: Reativar OSD em tempo real no POPS apos resolver conflito de tecla com cwcheatpops
date: 2026-12-30
status: vigente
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

# Reativar OSD em tempo real no POPS apos resolver conflito de tecla com cwcheatpops

Esta decisao supera `DEC-TEC-005`.

## Causa raiz confirmada no PSP-3000 (`6.61 ARK-4 cIPL`)

Mesmo apos `a023857` deixar de instalar o hook de `sceDisplaySetFrameBuf` no modo `POPS`, a tela inteira (`480x272`) continuava ficando preta ao segurar `NOTE` e levando ~3 segundos para voltar apos soltar.

A inspecao de `D:\SEPLUGINS\cwcheat\cwcheatpops.ini` revelou o conflito exato:

```ini
SCREENSHT BTN= 0x800000
```

`0x800000` corresponde a `PSP_CTRL_NOTE`, o mesmo botao `primarybtn = NOTE` usado pelo ShadowSens. Ao pressionar `NOTE` no modo `POPS`, o `cwcheatpops.prx` interceptava o botao para captura de tela, escurecendo o display por ~3 segundos e disputando acesso ao Memory Stick durante `NOTE + CIRCLE` (o que tambem explicou o travamento anterior e o `joysens.ini.bak` de `0` bytes).

## Decisao

- No ambiente de teste do usuario, `SCREENSHT BTN` em `cwcheatpops.ini` foi alterado para `0x0`.
- As alteracoes de codigo de `a023857` foram revertidas, restaurando o comportamento de `11ae815` (`panelShouldDrawFromCtrl` e `panelDrawTextEx` com fundo opaco no fallback de framebuffer estatico do `POPS`, mantendo o comportamento transparente original em `VSH` e jogos PSP).
- A validacao final no PSP-3000 (`6.61 ARK-4 cIPL`) confirmara a OSD em tempo real sem tela preta no gameplay e na tela HOME do PS1.

---
id: APR-002
title: Validacao em hardware real no PSP-3000 (6.61 ARK-4 cIPL)
date: 2026-12-30
status: vigente
transferivel: projeto
evidence: verificado
source_refs:
  - repo: joysens
    path: src/main.c
  - repo: joysens
    path: src/config.c
  - repo: joysens
    path: src/panel.c
  - repo: joysens
    path: src/hook.c
  - repo: joysens
    path: release/SEPLUGINS/joysens.prx
  - repo: joysens
    path: release/SEPLUGINS/joysens_lite.prx
verified_at: 2026-12-30
---

# Validacao em hardware real no PSP-3000 (6.61 ARK-4 cIPL)

## Ambiente

- **Hardware:** PSP-3000
- **Firmware / CFW:** `6.61 ARK-4 cIPL`
- **Configuracao ativa (`D:\SEPLUGINS\PLUGINS.TXT`):** `category_lite.prx` ativo em `vsh`, `cwcheat` e `pspstates` ativos em `game`

## Binarios testados

- `joysens.prx` (`full`, `37578` bytes, SHA-256 `fd6e14873dcd1d25b1804513a7e7fae11af49fccede9ccaf4a0eaf2028859997`)
- `joysens_lite.prx` (`lite`, `21470` bytes, SHA-256 `73fe769d69df503b6f94397975e3c4703799478410d72e8c56ebff2a510c2d8f`)

## Resultados observados no PSP-3000

- Ambas as variantes (`full` e `lite`) carregaram sem travar no VSH (XMB) e em jogo PSP, com funcionamento do analogico sem erros.
- Na variante `full`, o painel OSD (`NOTE` / `NOTE + TRIANGLE`) apareceu legivel e desapareceu ao soltar `NOTE`, sem artefatos nem erros.
- Na variante `full`, a alteracao de ajustes e gravacao via `NOTE + CIRCLE` atualizaram `D:\SEPLUGINS\joysens.ini` (`21:37:18`, `691` bytes, sem bytes nulos nem sobras `.tmp`, `.bak` ou `.cut`): `[VSH]` registrou `sensitivity = 120` e `adjust = 0.6`, preservando `remap = 2`, `remapmodes = 0,2`, `[SETTINGS]`, `[POPS]` e `[BUTTONS]`. A troca atomica via `sceIoRename` foi comprovada inclusive pela mudanca de caixa do nome `JOYSENS.INI` -> `joysens.ini` e truncamento limpo (`693 -> 691` bytes).
- Na variante `lite`, `joysens.ini` permaneceu inalterado.

## Limites explicitos da evidencia

- Injecao de falhas de I/O, perda de energia durante gravacao e falha parcial de hooks permanecem validadas apenas em testes de host (`tests/host/run_all.py`).
- Modo `POPS`, outros modelos de PSP (`1000`/`2000`/`Go`/`Street`) e outros firmwares permanecem fora da matriz verificada ate novos testes.

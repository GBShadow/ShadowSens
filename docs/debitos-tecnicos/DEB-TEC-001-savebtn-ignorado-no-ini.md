---
id: "DEB-TEC-001"
title: "Débito Técnico: savebtn não é carregado de [BUTTONS] no joysens.ini"
date: "2026-12-31"
severity: "baixa"
status: "aberto"
category: "debitos-tecnicos"
tags: ["debito-tecnico", "config", "input"]
immutable: true
---

# ⚠️ DEB-TEC-001: `savebtn` não é carregado de `[BUTTONS]` no `joysens.ini`

> 🔒 **Corpo Imutável:** A descrição do problema identificado abaixo é congelada. Ao resolver este débito, adicione **apenas** a seção `## ✅ Resolução` no final deste arquivo e mude o status para `resolvido`.

## 📌 Descrição do Problema
Em `src/joy_core.c` (`joyLoadConfig`, linhas 546–564), todos os botões configuráveis de `[BUTTONS]` (`primarybtn`, `mapbtn`, `enablebtn`, `sensupbtn`, `sensdownbtn`, `infobtn`, `resetbtn`, `centerbtn`, `calibbtn`, `adjustupbtn`, `adjustdownbtn`, `smoothupbtn`, `smoothdownbtn`, `forcebtn`, `thresholdupbtn` e `thresholddownbtn`) são lidos do INI, mas `savebtn` não é lido — `buttons->save` permanece sempre no valor padrão `PSP_CTRL_CIRCLE` definido em `joyButtonsInitDefault()`.

## 💥 Impacto e Risco
- **Risco:** usuários não conseguem remapear ou desativar o atalho de salvamento via `joysens.ini` para evitar salvamentos acidentais ou conflitos de botão.
- **Severidade:** baixa

## 💡 Sugestão de Correção
Adicionar leitura de `savebtn` em `joyLoadConfig()` sob `#ifndef JOYSENS_LITE` (com fallback para `joyButtonName(buttons->save)`), cobrir em `tests/host/input_test.c` (incluindo valor vazio para desabilitar o salvamento) e documentar em `docs/GUIA-VALORES-E-OSD.md` e `README.md`.

---
id: "DEB-TEC-003"
title: "Débito Técnico: ausência de CI automatizada e aviso de alvo clean no Makefile"
date: "2026-12-31"
severity: "baixa"
status: "aberto"
category: "debitos-tecnicos"
tags: ["debito-tecnico", "ci", "build"]
immutable: true
---

# ⚠️ DEB-TEC-003: Ausência de CI automatizada e aviso de alvo `clean` no `Makefile`

> 🔒 **Corpo Imutável:** A descrição do problema identificado abaixo é congelada. Ao resolver este débito, adicione **apenas** a seção `## ✅ Resolução` no final deste arquivo e mude o status para `resolvido`.

## 📌 Descrição do Problema
Não há workflow em `.github/workflows/` executando automaticamente a suíte de host (`python tests/host/run_all.py`), a checagem de integridade da documentação (`python scripts/sync_docs.py --check`) e a compilação PSPSDK (`make -C src lite full`). Além disso, `src/Makefile` emite um aviso pré-existente de sobrescrita do alvo `clean` durante o build.

## 💥 Impacto e Risco
- **Risco:** regressões de compilação, testes de host ou drift em `docs/INDEX.md` podem passar despercebidos antes de chegar à branch principal.
- **Severidade:** baixa

## 💡 Sugestão de Correção
Adicionar um workflow do GitHub Actions cobrindo os três comandos (usando a imagem `pspdev/pspdev:latest` para o build) e ajustar o alvo `clean` em `src/Makefile` para eliminar o aviso de sobrescrita.

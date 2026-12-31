---
id: "DEB-TEC-002"
title: "Débito Técnico: paridade numérica entre minimath.c e powf não testada"
date: "2026-12-31"
severity: "media"
status: "aberto"
category: "debitos-tecnicos"
tags: ["debito-tecnico", "testes", "minimath"]
immutable: true
---

# ⚠️ DEB-TEC-002: Paridade numérica entre `src/minimath.c` e `powf` não testada

> 🔒 **Corpo Imutável:** A descrição do problema identificado abaixo é congelada. Ao resolver este débito, adicione **apenas** a seção `## ✅ Resolução` no final deste arquivo e mude o status para `resolvido`.

## 📌 Descrição do Problema
Os builds de PSP usam `-DNOLIBM` e compilam `src/minimath.c` para `powf()` (chamado por `joyMapAxis()` na curva `Adjust`). Já a suíte de host em `tests/host/input_test.c` compila contra `<math.h>` padrão da libc do host, deixando a precisão e o comportamento em bordas (`0`, próximo de `1`, expoentes negativos para `Adjust < 1.0`) de `src/minimath.c` sem cobertura automatizada.

## 💥 Impacto e Risco
- **Risco:** divergências silenciosas entre o comportamento testado no host (e ilustrado nos diagramas de `Adjust`) e a curva efetivamente executada no PSP real.
- **Severidade:** media

## 💡 Sugestão de Correção
Criar um teste de host dedicado em `tests/host/` que compile `src/minimath.c` diretamente e compare sua saída contra `powf()` de `<math.h>` em toda a faixa útil de entrada (`0..1`) e `Adjust` (`0.1..32.0`), registrando tolerância máxima aceitável e integrando ao `tests/host/run_all.py`.

# 🧭 Índice de Conhecimento e Governança — ShadowSens

Este documento é o catálogo central de governança, arquitetura e histórico deste repositório.
Qualquer desenvolvedor ou agente de IA que trabalhar neste projeto deve consultar e alimentar as tabelas abaixo.

> ⚙️ Gerado e sincronizado automaticamente por `scripts/sync_docs.py`. Para atualizar, execute o script.

---

## 🏛️ Decisões Técnicas (ADRs)

| ID | Título | Status | Data | Arquivo |
| :--- | :--- | :--- | :--- | :--- |
| `DEC-TEC-001` | [Salvar configurações em cópia antes de substituir o INI](./decisoes-tecnicas/DEC-TEC-001-salvamento-ini-com-copia.md) | `superada` | 2026-12-30 | `DEC-TEC-001-salvamento-ini-com-copia.md` |
| `DEC-TEC-002` | [Exibir falhas de salvamento no painel do plugin](./decisoes-tecnicas/DEC-TEC-002-erro-de-salvamento-na-interface.md) | `superada` | 2026-12-30 | `DEC-TEC-002-erro-de-salvamento-na-interface.md` |
| `DEC-TEC-003` | [Salvar todos os campos do INI em uma unica troca atomica](./decisoes-tecnicas/DEC-TEC-003-salvamento-atomico-multiplos-campos.md) | `vigente` | 2026-12-30 | `DEC-TEC-003-salvamento-atomico-multiplos-campos.md` |
| `DEC-TEC-004` | [Instalar hooks de controle em duas fases com reversao em falha](./decisoes-tecnicas/DEC-TEC-004-instalacao-segura-e-reversao-de-hooks.md) | `vigente` | 2026-12-30 | `DEC-TEC-004-instalacao-segura-e-reversao-de-hooks.md` |
| `DEC-TEC-005` | [Desativar overlay OSD no modo POPS preservando analogico e salvamento](./decisoes-tecnicas/DEC-TEC-005-desativar-osd-no-pops.md) | `superada` | 2026-12-30 | `DEC-TEC-005-desativar-osd-no-pops.md` |
| `DEC-TEC-006` | [Reativar OSD em tempo real no POPS apos resolver conflito de tecla com cwcheatpops](./decisoes-tecnicas/DEC-TEC-006-reativar-osd-pops-apos-conflito-cwcheat.md) | `vigente` | 2026-12-30 | `DEC-TEC-006-reativar-osd-pops-apos-conflito-cwcheat.md` |

---

## 📋 Decisões de Negócio (BDRs)

| ID | Título | Status | Data | Arquivo |
| :--- | :--- | :--- | :--- | :--- |

---

## 🚫 Regras & Diretrizes Técnicas

| ID | Título | Escopo | Arquivo |
| :--- | :--- | :--- | :--- |

---

## 🔥 Erros Conhecidos & Postmortems

| ID | Sintoma / Título | Data | Arquivo |
| :--- | :--- | :--- | :--- |
| `ERR-001` | [Build com PSPSDK atual falha em código C legado](./erros/ERR-001-build-pspdev-atual.md) | 2026-12-30 | `ERR-001-build-pspdev-atual.md` |
| `ERR-002` | [Leitura de INI sobrescreve memória com nomes longos](./erros/ERR-002-leitura-ini-nomes-longos.md) | 2026-12-30 | `ERR-002-leitura-ini-nomes-longos.md` |
| `ERR-003` | [Linhas longas geram entradas falsas e listas informam tamanho incorreto](./erros/ERR-003-linhas-e-listas-ini.md) | 2026-12-30 | `ERR-003-linhas-e-listas-ini.md` |
| `ERR-004` | [Estado obsoleto e falhas de validação na configuração](./erros/ERR-004-cache-numeros-e-arquivos-ini.md) | 2026-12-30 | `ERR-004-cache-numeros-e-arquivos-ini.md` |
| `ERR-005` | [Falha de leitura de INI interpretada como fim de arquivo](./erros/ERR-005-falha-leitura-parcial-ini.md) | 2026-12-30 | `ERR-005-falha-leitura-parcial-ini.md` |
| `ERR-006` | [Gravação parcial do INI podia ser reportada como sucesso](./erros/ERR-006-gravacao-parcial-ini.md) | 2026-12-30 | `ERR-006-gravacao-parcial-ini.md` |
| `ERR-007` | [Decimais inválidos do INI eram aceitos parcialmente](./erros/ERR-007-validacao-decimais-ini.md) | 2026-12-30 | `ERR-007-validacao-decimais-ini.md` |
| `ERR-008` | [strcasecmp aceitava prefixo e sobrescrevia chave ou secao errada](./erros/ERR-008-strcasecmp-sobrescreve-chave-prefixo.md) | 2026-12-30 | `ERR-008-strcasecmp-sobrescreve-chave-prefixo.md` |
| `ERR-009` | [Renderizacao do painel usava vram nao inicializado, stride fixo e indice sem limite](./erros/ERR-009-renderizacao-painel-vram-e-limites.md) | 2026-12-30 | `ERR-009-renderizacao-painel-vram-e-limites.md` |
| `ERR-010` | [Instalacao de hooks sem validacao de opcode, sem limite de varredura e com falha parcial](./erros/ERR-010-hooks-sem-validacao-e-falha-parcial.md) | 2026-12-30 | `ERR-010-hooks-sem-validacao-e-falha-parcial.md` |
| `ERR-011` | [Modos de remapeamento fora da faixa, debounce ausente e visibilidade do painel invertida](./erros/ERR-011-remap-fora-dos-limites-e-debounce-botoes.md) | 2026-12-30 | `ERR-011-remap-fora-dos-limites-e-debounce-botoes.md` |
| `ERR-012` | [OSD piscava/cortava na tela HOME do POPS e apitype de PS1/ISO ignorava secoes esperadas](./erros/ERR-012-osd-piscando-e-apitype-pops-iso.md) | 2026-12-30 | `ERR-012-osd-piscando-e-apitype-pops-iso.md` |
| `ERR-013` | [Backup de 0 bytes bloqueava salvamentos futuros e VRAM sem cache degrada display no POPS](./erros/ERR-013-bak-zero-bytes-trava-salvamento-e-vram-sem-cache.md) | 2026-12-30 | `ERR-013-bak-zero-bytes-trava-salvamento-e-vram-sem-cache.md` |
| `ERR-014` | [OSD ausente no gameplay do POPS e sem atualizacao ao editar na tela HOME](./erros/ERR-014-osd-pops-framebuffer-estatico.md) | 2026-12-30 | `ERR-014-osd-pops-framebuffer-estatico.md` |

---

## ⚠️ Débitos Técnicos Abertos

| ID | Título | Severidade | Status | Arquivo |
| :--- | :--- | :--- | :--- | :--- |
| `DEB-TEC-001` | [Débito Técnico: savebtn não é carregado de [BUTTONS] no joysens.ini](./debitos-tecnicos/DEB-TEC-001-savebtn-ignorado-no-ini.md) | **baixa** | `aberto` | `DEB-TEC-001-savebtn-ignorado-no-ini.md` |
| `DEB-TEC-002` | [Débito Técnico: paridade numérica entre minimath.c e powf não testada](./debitos-tecnicos/DEB-TEC-002-paridade-minimath-vs-libm.md) | **media** | `aberto` | `DEB-TEC-002-paridade-minimath-vs-libm.md` |
| `DEB-TEC-003` | [Débito Técnico: ausência de CI automatizada e aviso de alvo clean no Makefile](./debitos-tecnicos/DEB-TEC-003-sem-ci-automatizada.md) | **baixa** | `aberto` | `DEB-TEC-003-sem-ci-automatizada.md` |

---

## 💡 Aprendizados Consolidados

| ID | Título / Padrão | Transferível | Arquivo |
| :--- | :--- | :--- | :--- |
| `APR-001` | [Limites do PPSSPP para plugins de kernel](./aprendizados/APR-001-validacao-emulador-psp.md) | universal | `APR-001-validacao-emulador-psp.md` |
| `APR-002` | [Validacao em hardware real no PSP-3000 (6.61 ARK-4 cIPL)](./aprendizados/APR-002-validacao-psp-3000-ark4.md) | projeto | `APR-002-validacao-psp-3000-ark4.md` |
| `APR-003` | [Validacao final no PSP-3000 em VSH, ISO e POPS e limitacao de buffer unico](./aprendizados/APR-003-validacao-final-psp-3000-pops-iso.md) | projeto | `APR-003-validacao-final-psp-3000-pops-iso.md` |

---

## 📐 Estruturas & Contratos

| ID | Descrição | Arquivo |
| :--- | :--- | :--- |

---

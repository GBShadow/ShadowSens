# Levantamento inicial — ShadowSens

Este documento é um rascunho para discussão, não uma especificação aprovada. O plugin ajusta o analógico do PSP e permite remapeamento; existem variantes lite e full.

## Pontos para investigar

1. **Configuração e persistência:** `src/config.c` usa buffers de tamanho fixo, leitura e escrita sem verificar todos os retornos de I/O e conversões sem limites explícitos em chamadas de análise. Verificar entradas longas, arquivo malformado, falhas de I/O, gravação parcial e preservação das outras configurações. Essas observações são riscos de código, não bugs reproduzidos.
2. **Renderização:** `src/main.c` usa `vram` em uma operação de cache; o registro `docs/erros/ERR-001-build-pspdev-atual.md` relata aviso de possível uso sem inicialização. Confirmar os caminhos e efeitos antes de alterar.
3. **Hooks de controle:** `src/main.c` instala quatro hooks e agrega os resultados. Investigar o comportamento quando apenas parte da instalação funciona, incluindo inicialização e encerramento.
4. **Compilação e regressão:** o projeto não dispõe de suíte automatizada. A documentação registra que as duas variantes compilaram anteriormente com PSPSDK atual, mas ainda havia avisos. Definir verificações reproduzíveis para ambas e para a configuração existente.
5. **Experiência e compatibilidade:** examinar preservação dos ajustes de sensibilidade, zonas, remapeamento e modos existentes nos ambientes escolhidos para validação.

## Decisões pendentes

- Prioridade entre estabilidade e novas funcionalidades.
- Ambientes disponíveis: hardware PSP, PPSSPP e/ou testes no computador.
- Comportamento esperado em configuração inválida e falhas de gravação, após análise das opções.

## Evidências consultadas

- `README.md`, `src/Makefile`, `src/config.c`, `src/main.c`, `src/hook.c` e `docs/erros/ERR-001-build-pspdev-atual.md`.
- O mapa `docs/CODE-STRUCTURE.md` contém exemplos genéricos e não descreve a árvore real; não deve ser tratado como arquitetura comprovada.

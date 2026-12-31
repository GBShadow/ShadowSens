# Estabilidade e compatibilidade do ShadowSens

Rascunho para revisão: critérios com evidência de host e build PSPSDK estão registrados separadamente dos critérios que exigem PSP real.

## Problem Statement

O plugin PSP usa código legado para entrada, hooks e configuração. Há riscos identificados por inspeção e avisos de compilação documentados, mas não existe uma linha de base executada nem suíte automatizada para distinguir correções de regressões.

## Goals

- Preservar os recursos atuais das variantes full e lite e investigar falhas reproduzíveis.
- Validar primeiro no PPSSPP e depois em PSP real, registrando separadamente os resultados.

## Out of Scope

| Item | Motivo |
| --- | --- |
| Novas funcionalidades | Prioridade definida em estabilidade e compatibilidade. |
| Garantia para todos os jogos e firmwares | A matriz de compatibilidade ainda é desconhecida. |

## Assumptions & Open Questions

| Decisão | Padrão proposto | Justificativa | Confirmado? |
| --- | --- | --- | --- |
| Campo inválido no INI | Usar o padrão do campo, sem alterar o arquivo na leitura. | Preservar dados e permitir recuperação. | Não |
| Falha ao salvar | Reportar falha e preservar a última configuração completa. | Evitar perda silenciosa. | Não |
| Suporte do PPSSPP | Registrar bloqueios e não presumir suporte a VSH, POPS ou hooks. | O carregamento ainda não foi verificado. | Não |
| Linha de base | Comparar versões com as mesmas entradas e configuração, exceto falhas reproduzidas e documentadas. | Preservar recursos sem congelar bugs. | Não |

**Open questions: none** — as decisões não confirmadas estão registradas como pressupostos acima.

## User Stories

### P1: Compilar e iniciar

Como usuário, quero carregar as duas variantes para utilizar o plugin.

**Acceptance Criteria**
1. WHEN `make -C src lite full` é executado com PSPSDK THEN o build SHALL gerar `joysens_lite.prx` e `joysens.prx` com saída zero. (EST-01)
2. WHEN cada variante é carregada em ambiente que suporta seu carregamento THEN o plugin SHALL iniciar sem travar o aplicativo de teste. (EST-02)
3. IF o PPSSPP não suportar o mecanismo necessário THEN o registro de validação SHALL classificar o cenário como bloqueado e apresentar evidência. (EST-03)

**Independent Test**: compilar ambas as variantes e registrar o carregamento ou o bloqueio de cada uma.

### P1: Preservar configuração

Como usuário, quero manter meus ajustes e evitar perda de configuração.

**Acceptance Criteria**
1. WHEN cada variante lê o INI fornecido THEN o plugin SHALL aplicar os valores válidos segundo a precedência existente. (EST-04)
2. IF um campo numérico contém texto inválido THEN o plugin SHALL usar o valor padrão desse campo. (EST-05)
3. WHEN um INI inválido é lido THEN o plugin SHALL deixar seus bytes inalterados. (EST-06)
4. WHEN a variante full salva uma alteração válida THEN uma nova leitura SHALL retornar o valor salvo e preservar os demais valores. (EST-07)
5. IF ocorrer falha ou escrita parcial THEN a operação SHALL sinalizar erro ao chamador. (EST-08)
6. IF ocorrer falha ou escrita parcial THEN uma leitura posterior SHALL recuperar a última configuração completa. (EST-09)
7. WHILE a variante lite está em uso o plugin SHALL manter desativado o salvamento de configuração. (EST-10)

**Independent Test**: usar cópias do INI para leitura, alteração e releitura; injetar erros de escrita e conferir retorno e arquivo. Determinar precedência e padrões existentes antes das mudanças.

### P1: Preservar entrada e controles

Como jogador, quero manter ajuste e remapeamento do analógico.

**Acceptance Criteria**
1. WHEN as versões anterior e alterada recebem a mesma sequência de entrada e configuração válida THEN as saídas SHALL ser idênticas, exceto para falhas reproduzidas e documentadas. (EST-11)
2. WHEN a variante full recebe uma combinação de controle documentada e suportada no ambiente THEN a ação SHALL corresponder à linha de base, exceto para falhas reproduzidas e documentadas. (EST-12)
3. IF a instalação dos hooks de controle falhar parcialmente THEN o plugin SHALL comunicar falha de inicialização. (EST-13)

**Independent Test**: comparar entradas e saídas para centro, extremos, sensibilidade, suavização, calibração e modos de remapeamento 0 a 6; simular falhas dos hooks.

### P2: Validar no hardware

Como usuário de PSP, quero conhecer os cenários comprovados no dispositivo.

**Acceptance Criteria**
1. WHEN a execução em PSP real for concluída THEN o registro SHALL incluir modelo, firmware, variante, cenário e resultado observado. (EST-14)
2. WHEN um cenário passar apenas no PPSSPP THEN o registro SHALL classificá-lo como pendente no PSP real. (EST-15)

**Independent Test**: registrar resultados e limitações do PSP separadamente dos resultados do emulador.

## Edge Cases

Investigar linhas e nomes longos, fim de arquivo, erro de abertura, leitura e escrita parcial, alternância de seções, números fora dos limites, reinício após salvamento e falha de cada hook. Determinar limites e resultados esperados por cenário antes de implementar. O aviso de `vram` em renderização foi corrigido em `src/panel.c` e validado em host/build PSPSDK; a exibição visual no PSP real segue pendente.

## Requirement Traceability

| Requirement ID | História | Fase | Status |
| --- | --- | --- | --- |
| EST-01 | Compilar | Verify | Verified (Docker `pspdev/pspdev:latest`: `lite` e `full`, saída 0, 0 avisos C) |
| EST-02 | Iniciar | Verify | Verified PSP-3000 (`6.61 ARK-4 cIPL`: VSH, ISO `ULJM-05479` e POPS `0x144`, `full` e `lite`; `APR-003`) |
| EST-03 | Limites do emulador | Verify | Blocked/Documented (PPSSPP 2.0.2 não suporta plugins CFW/kernel; `APR-001`) |
| EST-04 | Leitura INI | Verify | Host-verified + PSP-3000 (`[VSH]`, `[POPS]` e `[ULJM-05479]` lidos e respeitados; `APR-003`) |
| EST-05 | Campo inválido | Verify | Host-verified + PSPSDK build (`config_read_test.c`, `input_test.c`); não exercitado no PSP real |
| EST-06 | Preservar INI | Verify | Host-verified + PSPSDK build (`input_test.c` compara bytes antes/depois); não exercitado com INI inválido no PSP real |
| EST-07 | Salvar INI | Verify | Host-verified + Verified PSP-3000 (`[VSH]`, `[POPS]` e `[ULJM-05479]` salvos preservando demais seções; `APR-003`) |
| EST-08 | Erro de gravação | Verify | Host-verified + PSPSDK build (`save_config_test.c` + `(S<etapa>:<hex>)`); falha física não injetada no PSP real |
| EST-09 | Recuperação | Verify | Host-verified + PSP-3000 (autorrecuperação de `joysens.ini.bak` de `0` bytes e troca sem sobras; perda de energia não testada) |
| EST-10 | Lite | Verify | Host-verified + Verified PSP-3000 (`lite` manteve `joysens.ini` inalterado; `APR-002`, `APR-003`) |
| EST-11 | Entrada | Verify | Host-verified (`<math.h>` `powf`) + analógico validado sem erros em VSH, ISO e POPS no PSP-3000 (`APR-003`); paridade exata `minimath.c` pendente |
| EST-12 | Controles | Verify | Host-verified + OSD e salvamento verificados no PSP-3000 (`APR-003`; limitação de buffer único no POPS e conflito `cwcheatpops` documentados) |
| EST-13 | Hooks | Verify | Host-verified + PSPSDK build (`hook_test.c`, reversão + `initErrorMessage`); falha parcial não injetada no PSP real |
| EST-14 | Hardware | Verify | Verified PSP-3000 (`6.61 ARK-4 cIPL`, `full` e `lite`, VSH + ISO + POPS; `APR-003`); outros modelos/firmwares pendentes |
| EST-15 | Limites de evidência | Verify | Verified (evidências de host, PPSSPP bloqueado e PSP-3000 registradas separadamente em `APR-001`, `APR-002` e `APR-003`) |

## Coverage (Join)

| Superfície | Requirement IDs |
| --- | --- |
| Compilação lite e full | EST-01 |
| Inicialização e hooks | EST-02, EST-03, EST-13 |
| INI e salvamento | EST-04, EST-05, EST-06, EST-07, EST-08, EST-09, EST-10 |
| Entrada e remapeamento | EST-11, EST-12 |
| Registro de validação | EST-14, EST-15 |

## Success Criteria

- Os critérios aplicáveis passam com evidências reproduzíveis; bloqueios são documentados sem serem classificados como aprovação.
- Resultados de PSP real são registrados separadamente, após o emulador.
- Cada correção tem reprodução anterior e verificação posterior.

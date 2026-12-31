# Guia de Valores, Curvas e OSD — ShadowSens

Este guia explica cada linha exibida na tela (**OSD**) da variante `full`, o efeito real de cada parâmetro no analógico (com base na implementação em [`src/joy_core.c`](../src/joy_core.c)), os modos de remapeamento, os atalhos padrão e a configuração no **ARK-4**.

---

## 1. O que aparece na OSD

Ao segurar **`NOTE` (♪)** (ou fixar com **`NOTE + TRIANGLE`**) na variante `full`, o plugin exibe 7 linhas:

![OSD do ShadowSens explicada](./assets/osd-explicada.svg)

| Linha | Exemplo | Significado |
| :--- | :--- | :--- |
| 1 | `Adjusted analog axes: <12,-6> -> <0,0>` | Leitura física do stick (`-128..127`) → valor final enviado ao jogo/XMB após aplicar calibração, `center`, `adjust`, `smooth` e `sensitivity`. |
| 2 | `JoySens: version 1.5 - on (info unpinned)` | Versão do plugin, estado (`on` = ajuste ativo, `off` = eixos crus) e fixação da OSD (`pinned` = sempre visível, `unpinned` = só ao segurar `NOTE`). |
| 3 | `Sensitivity: 100%` | Multiplicador final aplicado à saída (`10%` a `400%`). |
| 4 | `Smooth: 100%` | Percentual de suavização temporal aplicado a cada leitura de controle (`10%` a `400%`). |
| 5 | `Adjust: 3.0` | Expoente da curva de resposta (`0.0` a `32.0`). |
| 6 | `Center: <0,0> (-128,-128)->(127,127)` | Offset de centro (`center_x, center_y`) e limites físicos calibrados (`min_x, min_y` → `max_x, max_y`). |
| 7 | `Remap: None` | Modo de remapeamento ativo (`0` a `6`). |

### Mensagens de erro na OSD

- **`ERRO AO SALVAR (S<etapa>:<codigo_hex>)`**: falha ao gravar `joysens.ini`; a configuração anterior é preservada via troca atômica. A etapa `S1..S8` identifica o ponto exato (validação, backup `.bak`, `.tmp`, cópia, edição ou renomeação).
- **`ERRO AO INICIAR`**: falha ao instalar os hooks de controle; nenhum patch parcial permanece ativo.

---

## 2. Efeito de cada valor no analógico

O processamento de cada eixo em `joyMapAxis()` segue esta ordem fixa:

1. **`Adjust == 0.0`** → trava o eixo no centro (`0` / `128`).
2. **`Min` / `Max`** → re-escala o curso físico para `-128..127`.
3. **`Center`** → desloca o ponto de repouso do stick para `0`.
4. **`Adjust`** → aplica a curva de potência `val1 * |val|^(adjust - 1)` (no código, `settings->adjust` é guardado ×10: `val1 * powf(|val|, (settings->adjust - 10) / 10.f)`, então `Adjust: 3.0` resulta em `x * |x|^2`).
5. **`Smooth`** → interpola entre o valor anterior e o novo.
6. **`Sensitivity`** → multiplica o resultado final e limita em `-128..127`.

### `Adjust` (`0.0` a `32.0`, padrão `3.0`)

Controla o formato da curva de resposta entre o centro e a borda do analógico:

![Curvas de resposta do Adjust](./assets/adjust-curvas.svg)

- **`0.0`**: desativa o movimento do eixo (retorna sempre `0`).
- **`0.1` – `0.9`**: resposta mais agressiva perto do centro (útil quando o stick mal reage).
- **`1.0`**: curva linear (`1:1`, sem alteração).
- **`2.0` – `5.0`** (padrão `3.0`): suaviza bastante pequenos desvios no centro (ótimo para *drift* leve e mira precisa) e ainda atinge `100%` ao encostar na borda.

### `Sensitivity` (`10%` a `400%`, padrão `100%`)

Multiplicador final do eixo após `Adjust` e `Smooth`:

![Curvas de ganho e saturação do Sensitivity](./assets/sensitivity-curvas.svg)

- **`< 100%`** (ex.: `50%`): reduz a velocidade/amplitude máxima (útil para mira ou jogos sensíveis demais).
- **`100%`**: escala padrão (`1:1`).
- **`> 100%`** (ex.: `200%`): atinge o máximo (`127` / `-128`) antes da borda física (útil se o analógico gasto não chega mais ao fim do curso).

### `Smooth` (`10%` a `400%`, padrão `100%`)

Suaviza mudanças bruscas entre uma leitura de controle e a próxima:

![Resposta temporal do Smooth](./assets/smooth-resposta.svg)

- **`100%`**: resposta instantânea (padrão).
- **`< 100%`** (ex.: `25%` ou `50%`): amortece saltos e trepidações de um potenciômetro com mau contato. O passo mínimo é sempre `±1` para que o valor eventualmente chegue ao destino.
- **`> 100%`**: acelera a transição (ultrapassa o alvo antes de estabilizar).

### `Center`, `Min`/`Max` e `Threshold`

![Geometria de Center, Min/Max e Threshold](./assets/center-minmax-threshold.svg)

- **`center = <x,y>`** (faixa `-64..64`, padrão `<0,0>`): compensa *drift* deslocando o ponto de repouso do stick para `0`.
- **`min = <x,y>` / `max = <x,y>`** (faixa `-128..127`, padrão `<-128,-128>` e `<127,127>`): define o alcance físico máximo alcançado pelo stick. Se o stick só chega até `±95`, o plugin re-escala automaticamente para `±127`.
- **`threshold`** (faixa `0..126`, padrão `112`): define o ponto em que o analógico aciona botões digitais nos modos `2`, `3`, `5` e `6` (abaixo de `-threshold` ou acima de `+threshold`).

---

## 3. Modos de remapeamento (`remap` / `remapmodes`)

| Valor | Nome na OSD | Comportamento |
| :---: | :--- | :--- |
| `0` | `None` | Sem remapeamento (padrão em jogos). |
| `1` | `DPad->analog` | Direcional digital controla o analógico (suspenso enquanto `primarybtn` é segurado). |
| `2` | `Analog->DPad` | Analógico controla o direcional digital (padrão no `VSH`/XMB). |
| `3` | `Analog<->DPad` | Troca mútua entre analógico e direcional digital. |
| `4` | `Buttons->analog` | `SQUARE`/`CIRCLE`/`TRIANGLE`/`CROSS` controlam o analógico (suspenso com `primarybtn`). |
| `5` | `Analog->buttons` | Analógico controla `SQUARE`/`CIRCLE`/`TRIANGLE`/`CROSS`. |
| `6` | `Analog<->buttons` | Troca mútua entre analógico e botões de ação. |

`remapmodes` define a lista (até 7 modos em `0..6`) percorrida pelo atalho **`NOTE + START`**.

---

## 4. Demais chaves de `joysens.ini`

| Chave | Seções | Padrão | Função |
| :--- | :--- | :---: | :--- |
| `enable` | `[SETTINGS]`, `[VSH]`, `[POPS]`, `[UMD-ID]` | `1` | Liga (`1`) ou desliga (`0`) o ajuste do analógico. |
| `forceanalog` | `[SETTINGS]`, `[VSH]`, `[POPS]`, `[UMD-ID]` | `1` | Força `PSP_CTRL_MODE_ANALOG` a cada leitura de controle (necessário para o analógico funcionar no XMB e em alguns jogos). |
| `idlestop` / `idleback` | `[SETTINGS]` | `32` / `32` | Limites passados a `sceCtrlSetIdleCancelThreshold` para evitar que o PSP entre em repouso ou fique ligado por *drift*. |

Precedência na leitura: **`[seção ativa]` (`VSH`, `POPS` ou `UMD-ID`) → `[SETTINGS]` → valor padrão** para `enable`, `remap`, `forceanalog`, `sensitivity`, `smooth`, `adjust` e `remapmodes`. Já `center`, `min`, `max`, `threshold`, `idlestop` e `idleback` são lidos de `[SETTINGS]`.

---

## 5. Atalhos padrão (`joysens.ini` — `[BUTTONS]`)

| Atalho | Variante | Ação |
| :--- | :---: | :--- |
| `NOTE` (segurar) | `full` | Exibe a OSD temporariamente. |
| `NOTE + TRIANGLE` | `full` | Fixa/desafixa a OSD na tela (`info pinned/unpinned`). |
| `NOTE + START` | `full`, `lite` | Alterna entre os modos listados em `remapmodes`. |
| `NOTE + SELECT` | `full` | Liga/desliga o ajuste (`enable`). |
| `NOTE + RTRIGGER` / `LTRIGGER` | `full` | Aumenta/diminui `Sensitivity` (`10%` a `400%`). |
| `NOTE + RIGHT` / `LEFT` | `full` | Aumenta/diminui `Smooth` (`10%` a `400%`). |
| `NOTE + UP` / `DOWN` | `full` | Aumenta/diminui `Adjust` (`0.0` a `32.0`). |
| `NOTE + SQUARE` (segurar girando/solto) | `full` | Ajusta automaticamente o `Center`. |
| `NOTE + SCREEN` | `full` | Liga/desliga calibração de `Min`/`Max` (gire o stick ao máximo). |
| `NOTE + CROSS` | `full` | Restaura os valores padrão. |
| `NOTE + CIRCLE` | `full` | Salva atomicamente os ajustes da seção ativa e de `[SETTINGS]` em `joysens.ini`. |

`forcebtn`, `thresholdupbtn` e `thresholddownbtn` vêm vazios por padrão e podem ser configurados em `[BUTTONS]`.

---

## 6. Diagnóstico rápido

| Sintoma | Ajuste recomendado |
| :--- | :--- |
| Analógico anda sozinho (drift) | Segure `NOTE + SQUARE` com o stick solto, ou aumente `Adjust` (`3.0` → `4.0`). |
| Stick gasto não corre/vira no máximo | Use `NOTE + SCREEN` para calibrar `Min`/`Max`, ou aumente `Sensitivity` (`120%`–`150%`). |
| Movimento trêmulo / com ruído | Reduza `Smooth` (`100%` → `50%`–`70%`). |
| Sensível demais perto do centro | Aumente `Adjust` (`1.0` → `2.5`–`3.5`) ou reduza `Sensitivity`. |
| Tela preta por ~3s ao apertar `NOTE` no PS1 (`POPS`) | Conflito com `cwcheatpops.ini`: altere `SCREENSHT BTN= 0x800000` para `0x0`, ou mude `primarybtn` em `joysens.ini`. |

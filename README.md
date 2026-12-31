# ShadowSens

Fork de [JoySens](https://github.com/albe/joysens) (criado por Alexander "Raphael" Berl), focado em estabilidade, validação automatizada e compatibilidade com CFW atual (**PSP-3000 / `6.61 ARK-4 cIPL`**). A licença original está em [LICENSE](./LICENSE).

Plugin de kernel para PSP que ajusta a sensibilidade, curva de resposta, suavização e calibração do analógico (corrigindo *drift* e desgaste), além de permitir remapeamento entre analógico, D-Pad e botões (como usar o analógico no XMB).

[![Control XMB with analog stick](https://j.gifs.com/qQj2YG.gif)](https://www.youtube.com/watch?v=X91x3rOrow0)

---

## Variantes

| Arquivo | Tamanho | Recursos |
| :--- | :---: | :--- |
| `release/SEPLUGINS/joysens.prx` (`full`) | `39746` bytes | Ajuste completo, OSD na tela, atalhos de edição em tempo real e salvamento atômico em `joysens.ini`. |
| `release/SEPLUGINS/joysens_lite.prx` (`lite`) | `21886` bytes | Mais leve; lê `joysens.ini` e permite alternar `remapmodes` com `NOTE + START`, sem OSD e sem salvamento. |

---

## Instalação no ARK-4

Copie `release/SEPLUGINS/joysens.prx` (ou `joysens_lite.prx`) e `release/SEPLUGINS/joysens.ini` para `ms0:/SEPLUGINS/` e habilite **apenas uma variante por vez** em `ms0:/SEPLUGINS/PLUGINS.TXT`:

```text
vsh, ms0:/seplugins/joysens.prx, on
game, ms0:/seplugins/joysens.prx, on
pops, ms0:/seplugins/joysens.prx, on
```

> **Nota sobre `POPS` (PS1) e CWCheat:** o `cwcheatpops.ini` costuma usar `SCREENSHT BTN= 0x800000` (`PSP_CTRL_NOTE`), que conflita com `primarybtn = NOTE` do ShadowSens (causando tela preta por ~3s ao segurar `NOTE`). Defina `SCREENSHT BTN= 0x0` no `cwcheatpops.ini` ou troque `primarybtn` no `joysens.ini`. Além disso, como o `POPS` usa buffer único em `0x041BC000` / `0x09410000`, o próprio jogo/HOME pode ocasionalmente sobrepor faixas de cor sobre parte da OSD (`VSH` e jogos PSP de buffer duplo ficam 100% limpos).

---

## O que aparece na OSD

Ao segurar **`NOTE` (♪)** (ou fixar com **`NOTE + TRIANGLE`**) na variante `full`, o plugin exibe 7 linhas:

![OSD do ShadowSens explicada](./docs/assets/osd-explicada.svg)

| Linha | Exemplo | Significado |
| :---: | :--- | :--- |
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

## Efeito de cada valor no analógico

O processamento de cada eixo em `joyMapAxis()` ([src/joy_core.c](./src/joy_core.c)) segue esta ordem fixa:

1. **`Adjust == 0.0`** → trava o eixo no centro (`0` / `128`).
2. **`Min` / `Max`** → re-escala o curso físico para `-128..127`.
3. **`Center`** → desloca o ponto de repouso do stick para `0`.
4. **`Adjust`** → aplica a curva de potência `val1 * |val|^(adjust - 1)` (no código, `settings->adjust` é guardado ×10: `val1 * powf(|val|, (settings->adjust - 10) / 10.f)`, então `Adjust: 3.0` resulta em `x * |x|^2`).
5. **`Smooth`** → interpola entre o valor anterior e o novo.
6. **`Sensitivity`** → multiplica o resultado final e limita em `-128..127`.

### `Adjust` (`0.0` a `32.0`, padrão `3.0`)

Controla o formato da curva de resposta entre o centro e a borda do analógico:

![Curvas de resposta do Adjust](./docs/assets/adjust-curvas.svg)

- **`0.0`**: desativa o movimento do eixo (retorna sempre `0`).
- **`0.1` – `0.9`**: resposta mais agressiva perto do centro (útil quando o stick mal reage).
- **`1.0`**: curva linear (`1:1`, sem alteração).
- **`2.0` – `5.0`** (padrão `3.0`): suaviza bastante pequenos desvios no centro (ótimo para *drift* leve e mira precisa) e ainda atinge `100%` ao encostar na borda.

### `Sensitivity` (`10%` a `400%`, padrão `100%`)

Multiplicador final do eixo após `Adjust` e `Smooth`:

![Curvas de ganho e saturação do Sensitivity](./docs/assets/sensitivity-curvas.svg)

- **`< 100%`** (ex.: `50%`): reduz a velocidade/amplitude máxima (útil para mira ou jogos sensíveis demais).
- **`100%`**: escala padrão (`1:1`).
- **`> 100%`** (ex.: `200%`): atinge o máximo (`127` / `-128`) antes da borda física (útil se o analógico gasto não chega mais ao fim do curso).

### `Smooth` (`10%` a `400%`, padrão `100%`)

Suaviza mudanças bruscas entre uma leitura de controle e a próxima:

![Resposta temporal do Smooth](./docs/assets/smooth-resposta.svg)

- **`100%`**: resposta instantânea (padrão).
- **`< 100%`** (ex.: `25%` ou `50%`): amortece saltos e trepidações de um potenciômetro com mau contato. O passo mínimo é sempre `±1` para que o valor eventualmente chegue ao destino.
- **`> 100%`**: acelera a transição (ultrapassa o alvo antes de estabilizar).

### `Center`, `Min`/`Max` e `Threshold`

![Geometria de Center, Min/Max e Threshold](./docs/assets/center-minmax-threshold.svg)

- **`center = <x,y>`** (faixa `-64..64`, padrão `<0,0>`): compensa *drift* deslocando o ponto de repouso do stick para `0`.
- **`min = <x,y>` / `max = <x,y>`** (faixa `-128..127`, padrão `<-128,-128>` e `<127,127>`): define o alcance físico máximo alcançado pelo stick. Se o stick só chega até `±95`, o plugin re-escala automaticamente para `±127`.
- **`threshold`** (faixa `0..126`, padrão `112`): define o ponto em que o analógico aciona botões digitais nos modos `2`, `3`, `5` e `6` (abaixo de `-threshold` ou acima de `+threshold`).

---

## Modos de remapeamento (`remap` / `remapmodes`)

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

## Demais chaves de `joysens.ini`

| Chave | Seções | Padrão | Função |
| :--- | :--- | :---: | :--- |
| `enable` | `[SETTINGS]`, `[VSH]`, `[POPS]`, `[UMD-ID]` | `1` | Liga (`1`) ou desliga (`0`) o ajuste do analógico. |
| `forceanalog` | `[SETTINGS]`, `[VSH]`, `[POPS]`, `[UMD-ID]` | `1` | Força `PSP_CTRL_MODE_ANALOG` a cada leitura de controle (necessário para o analógico funcionar no XMB e em alguns jogos). |
| `idlestop` / `idleback` | `[SETTINGS]` | `32` / `32` | Limites passados a `sceCtrlSetIdleCancelThreshold` para evitar que o PSP entre em repouso ou fique ligado por *drift*. |

Precedência na leitura: **`[seção ativa]` (`VSH`, `POPS` ou `UMD-ID`) → `[SETTINGS]` → valor padrão** para `enable`, `remap`, `forceanalog`, `sensitivity`, `smooth`, `adjust` e `remapmodes`. Já `center`, `min`, `max`, `threshold`, `idlestop` e `idleback` são lidos de `[SETTINGS]`.

---

## Atalhos padrão (`[BUTTONS]`)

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

## Diagnóstico rápido

| Sintoma | Ajuste recomendado |
| :--- | :--- |
| Analógico anda sozinho (*drift*) | Segure `NOTE + SQUARE` com o stick solto, ou aumente `Adjust` (`3.0` → `4.0`). |
| Stick gasto não corre/vira no máximo | Use `NOTE + SCREEN` para calibrar `Min`/`Max`, ou aumente `Sensitivity` (`120%`–`150%`). |
| Movimento trêmulo / com ruído | Reduza `Smooth` (`100%` → `50%`–`70%`). |
| Sensível demais perto do centro | Aumente `Adjust` (`1.0` → `2.5`–`3.5`) ou reduza `Sensitivity`. |
| Tela preta por ~3s ao apertar `NOTE` no PS1 (`POPS`) | Conflito com `cwcheatpops.ini`: altere `SCREENSHT BTN= 0x800000` para `0x0`, ou mude `primarybtn` em `joysens.ini`. |

---

## Principais melhorias deste fork

- **Leitura e parsing seguros do INI:** limites de nome/linha/vetor, tratamento de erros de I/O, validação estrita de inteiros e decimais e correção de colisão de prefixo em `strcasecmp` (`ERR-002` a `ERR-008`).
- **Salvamento atômico multi-campo:** `cfgSetEntries` grava todos os 13 campos em cópia temporária `.tmp` antes da troca com backup `.bak`, autorrecupera `.bak` de `0` bytes e exibe `(S<etapa>:<codigo_hex>)` em caso de erro (`DEC-TEC-003`, `ERR-013`).
- **Painel OSD e validação de framebuffer:** suporte à RAM estendida de 64 MB, validação de largura/`psm`, índice `unsigned char` na fonte, snapshot sob interrupções, TTL de `12` frames e espelho sem cache (`0x40000000`) evitando borrões de D-cache (`ERR-009`, `ERR-012`, `ERR-014`, `DEC-TEC-006`).
- **Instalação segura de hooks:** validação de opcode `J`, limite de varredura (`HOOK_SCAN_LIMIT = 64`), instalação em duas fases exigindo destino comum e reversão em falha/encerramento (`DEC-TEC-004`, `ERR-010`).
- **Detecção correta de seções:** `POPS` reconhecido em `0x143`/`0x144`/`0x155` e jogos PSP ISO (`0x123..0x126`) identificados pelo UMD ID via `disc0:/UMD_DATA.BIN` (`ERR-012`).
- **Núcleo desacoplado e testado:** `src/joy_core.c` testado no host nas variantes `full` e `lite`, corrigindo `remap` fora de `0..6`, debounces ausentes e visibilidade da OSD sob lógica negativa (`ERR-011`).

---

## Validação e limites conhecidos

### Validado em hardware real — PSP-3000 (`6.61 ARK-4 cIPL`)

- Binários promovidos em `release/SEPLUGINS/`:
  - `joysens.prx` (`39746` bytes, SHA-256 `4b0fbe9f20b34cb1bbe79041045d823189685bc3115ef1ecb5a0e733bb7bb22d`)
  - `joysens_lite.prx` (`21886` bytes, SHA-256 `f2eea8955c3cf8d5c1842b25313cf360dd64f3ce64ebeb3aa26a265cdca0d94e`)
- `VSH` (XMB), jogo PSP ISO (`ULJM-05479` via `disc0:/UMD_DATA.BIN`) e modo `POPS` (`apitype = 0x144` salvando em `[POPS]`).
- Autorrecuperação de `joysens.ini.bak` de `0` bytes (`ERR-013`).
- OSD limpa em `VSH` e ISO; OSD em tempo real sem tela preta/travamento no `POPS` (após remover `SCREENSHT BTN= 0x800000` em `cwcheatpops.ini`, `DEC-TEC-006`).
- **Limitação visual conhecida no `POPS`:** corrida de desenho em buffer único (`0x041BC000` / `0x09410000`) pode sobrepor faixas coloridas/fundo sobre parte da OSD.

### Fora da matriz testada em hardware

- Outros modelos de PSP (`1000`, `2000`, `Go`, `Street`) e outros firmwares.
- Falhas físicas de I/O, perda de energia durante gravação e falha parcial real de hooks (cobertas nos testes de host).
- Paridade numérica exata entre `src/minimath.c` (PSP `-DNOLIBM`) e `powf` de `<math.h>` (host).
- Emulação no PPSSPP 2.0.2 (não suporta plugins CFW/kernel tradicionais; ver `APR-001`).

---

## Compilação e testes

```bash
# Suíte de testes no computador (configuração, salvamento atômico, painel, hooks, entrada FULL/LITE)
python tests/host/run_all.py

# Compilação das duas variantes com PSPSDK (imagem oficial Docker, 0 avisos C)
docker run --rm -v "${PWD}:/work" -w /work pspdev/pspdev:latest make -C src lite full

# Verificação de integridade da documentação em docs/
python scripts/sync_docs.py --check
```

---

## Documentação e referências

- Versão dedicada do guia visual: **[docs/GUIA-VALORES-E-OSD.md](./docs/GUIA-VALORES-E-OSD.md)**
- Sugestões e próximas melhorias: **[docs/ROADMAP.md](./docs/ROADMAP.md)**
- Catálogo completo de decisões, erros resolvidos e validações: **[docs/INDEX.md](./docs/INDEX.md)**
- Arquitetura real dos módulos: **[docs/CODE-STRUCTURE.md](./docs/CODE-STRUCTURE.md)**
- Validação final no **PSP-3000 (`6.61 ARK-4 cIPL`)**: **[APR-003](./docs/aprendizados/APR-003-validacao-final-psp-3000-pops-iso.md)**
- Limites do PPSSPP para plugins de kernel: **[APR-001](./docs/aprendizados/APR-001-validacao-emulador-psp.md)**

### Referências originais

- Readme original: https://github.com/albe/joysens/blob/master/release/Readme.txt
- FAQ original: https://github.com/albe/joysens/blob/master/release/FAQ.txt
- How-To: https://web.archive.org/web/20111223021245/http://www.fx-world.org:80/wordpress/?page_id=65
- Mathematical background: https://web.archive.org/web/20090122155831/http://www.fx-world.org:80/wordpress/?page_id=35

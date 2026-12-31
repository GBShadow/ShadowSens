# ShadowSens

Fork de [JoySens](https://github.com/albe/joysens) (criado por Alexander "Raphael" Berl), focado em estabilidade, validação automatizada e compatibilidade com CFW atual (**PSP-3000 / `6.61 ARK-4 cIPL`**). A licença original está em [LICENSE](./LICENSE).

Plugin de kernel para PSP que ajusta a sensibilidade, curva de resposta, suavização e calibração do analógico (corrigindo *drift* e desgaste), além de permitir remapeamento entre analógico, D-Pad e botões (como usar o analógico no XMB).

[![Control XMB with analog stick](https://j.gifs.com/qQj2YG.gif)](https://www.youtube.com/watch?v=X91x3rOrow0)

---

## Guia visual dos valores e da OSD

Consulte o guia completo em **[docs/GUIA-VALORES-E-OSD.md](./docs/GUIA-VALORES-E-OSD.md)**.

![OSD do ShadowSens explicada](./docs/assets/osd-explicada.svg)

| Adjust (curva de resposta) | Sensitivity (ganho e corte) |
| :---: | :---: |
| ![Curvas de Adjust](./docs/assets/adjust-curvas.svg) | ![Curvas de Sensitivity](./docs/assets/sensitivity-curvas.svg) |

---

## Variantes

| Arquivo | Recursos |
| :--- | :--- |
| `release/SEPLUGINS/joysens.prx` (`full`) | Ajuste completo, OSD na tela, atalhos de edição em tempo real e salvamento atômico em `joysens.ini`. |
| `release/SEPLUGINS/joysens_lite.prx` (`lite`) | Mais leve; lê `joysens.ini` e permite alternar `remapmodes` com `NOTE + START`, sem OSD e sem salvamento. |

---

## Instalação no ARK-4

Copie `release/SEPLUGINS/joysens.prx` (ou `joysens_lite.prx`) e `release/SEPLUGINS/joysens.ini` para `ms0:/SEPLUGINS/` e habilite **apenas uma variante por vez** em `ms0:/SEPLUGINS/PLUGINS.TXT`:

```text
vsh, ms0:/seplugins/joysens.prx, on
game, ms0:/seplugins/joysens.prx, on
pops, ms0:/seplugins/joysens.prx, on
```

> **Nota sobre `POPS` (PS1) e CWCheat:** o `cwcheatpops.ini` costuma usar `SCREENSHT BTN= 0x800000` (`PSP_CTRL_NOTE`), que conflita com `primarybtn = NOTE` do ShadowSens. Defina `SCREENSHT BTN= 0x0` no `cwcheatpops.ini` ou troque `primarybtn` no `joysens.ini`. Além disso, como o `POPS` usa buffer único em `0x041BC000`/`0x09410000`, o próprio jogo/HOME pode ocasionalmente sobrepor faixas de cor sobre parte da OSD (`VSH` e jogos PSP de buffer duplo ficam 100% limpos).

---

## Principais melhorias deste fork

- **Leitura e parsing seguros do INI:** limites de nome/linha/vetor, tratamento de erros de I/O, validação estrita de inteiros e decimais e correção de colisão de prefixo em `strcasecmp` (`ERR-002` a `ERR-008`).
- **Salvamento atômico multi-campo:** `cfgSetEntries` grava todos os 13 campos em cópia temporária `.tmp` antes da troca com backup `.bak`, autorrecupera `.bak` de `0` bytes e exibe `(S<etapa>:<codigo_hex>)` em caso de erro (`DEC-TEC-003`, `ERR-013`).
- **Painel OSD e validação de framebuffer:** suporte à RAM estendida de 64 MB, validação de largura/`psm`, índice `unsigned char` na fonte, snapshot sob interrupções, TTL de `12` frames e espelho sem cache (`0x40000000`) evitando borrões de D-cache (`ERR-009`, `ERR-012`, `ERR-014`, `DEC-TEC-006`).
- **Instalação segura de hooks:** validação de opcode `J`, limite de varredura (`HOOK_SCAN_LIMIT = 64`), instalação em duas fases exigindo destino comum e reversão em falha/encerramento (`DEC-TEC-004`, `ERR-010`).
- **Detecção correta de seções:** `POPS` reconhecido em `0x143`/`0x144`/`0x155` e jogos PSP ISO (`0x123..0x126`) identificados pelo UMD ID via `disc0:/UMD_DATA.BIN` (`ERR-012`).
- **Núcleo desacoplado e testado:** `src/joy_core.c` testado no host nas variantes `full` e `lite`, corrigindo `remap` fora de `0..6`, debounces ausentes e visibilidade da OSD sob lógica negativa (`ERR-011`).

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

## Validação e documentação

- Catálogo completo de decisões, erros resolvidos e validações: **[docs/INDEX.md](./docs/INDEX.md)**
- Arquitetura real dos módulos: **[docs/CODE-STRUCTURE.md](./docs/CODE-STRUCTURE.md)**
- Validação em hardware real **PSP-3000 (`6.61 ARK-4 cIPL`)**: **[APR-003](./docs/aprendizados/APR-003-validacao-final-psp-3000-pops-iso.md)**
- Limites do PPSSPP para plugins de kernel: **[APR-001](./docs/aprendizados/APR-001-validacao-emulador-psp.md)**

## Referências originais

- Readme original: https://github.com/albe/joysens/blob/master/release/Readme.txt
- FAQ original: https://github.com/albe/joysens/blob/master/release/FAQ.txt
- How-To: https://web.archive.org/web/20111223021245/http://www.fx-world.org:80/wordpress/?page_id=65
- Mathematical background: https://web.archive.org/web/20090122155831/http://www.fx-world.org:80/wordpress/?page_id=35

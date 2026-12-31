# Roadmap e Sugestões de Melhorias — ShadowSens

Lista de funções e melhorias planejadas para futuras iterações, organizadas por esforço e impacto. Os débitos técnicos verificados diretamente no código também estão catalogados em [`docs/INDEX.md`](./INDEX.md).

---

## 1. Melhorias rápidas de alto impacto (baixo risco)

- [ ] **Feedback positivo ao salvar + seção ativa na OSD**
  - **Onde:** `src/joy_core.c` (`joyFormatPanel`), `src/main.c`
  - **Descrição:** Hoje `joyFormatPanel()` exibe `ERRO AO SALVAR (S<etapa>:<hex>)` em caso de falha, mas não confirma sucesso ao pressionar `NOTE + CIRCLE` nem mostra qual seção (`[VSH]`, `[POPS]`, `[ULJM-05479]` ou `[SETTINGS]`) está ativa.
  - **Proposta:** exibir `Secao: [<ativa>]` e, por ~1,5 s após salvar com sucesso, exibir `SALVO em [<ativa>]!`.
- [ ] **Ler `savebtn` de `[BUTTONS]` no `joysens.ini`** (`DEB-TEC-001`)
  - **Onde:** `src/joy_core.c` (`joyLoadConfig`)
  - **Descrição:** Quase todos os atalhos são lidos do INI, exceto `savebtn` (fixo em `CIRCLE`). Permitir personalizar ou deixar vazio para bloquear salvamentos acidentais.
- [ ] **Indicador `[CALIBRANDO]` na OSD**
  - **Onde:** `src/joy_core.c` (`joyFormatPanel`)
  - **Descrição:** Exibir claramente quando `runtime->calibrate` está ligado via `NOTE + SCREEN` para evitar deixar o modo ativo sem perceber.
- [ ] **Remover aviso de sobrescrita do alvo `clean` no `src/Makefile`**
  - **Onde:** `src/Makefile`
  - **Descrição:** Eliminar o único aviso restante durante o build Docker (`make -C src lite full`).

---

## 2. Novas funções para o analógico

- [ ] **Deadzone real (radial ou por eixo) com re-escala suave**
  - **Onde:** `src/joy_core.c` (`joyMapAxis`), `src/joy_core.h`, `src/save_config.c`
  - **Descrição:** Atualmente só existe a curva de potência `Adjust`. Em sticks com *drift* mais forte, `Adjust` alto ainda pode deixar passar deslocamento residual. Adicionar `deadzone` (ex.: `0` a `40`) que zera abaixo do limite e re-escala o curso restante até `±127`.
- [ ] **Inversão e troca de eixos (`invert_x`, `invert_y`, `swap_xy`)**
  - **Onde:** `src/joy_core.c` (`joyProcessPad`, `joyLoadConfig`), `src/save_config.c`
  - **Descrição:** Opção simples e útil para jogos PSP com câmera invertida sem opção nativa.
- [ ] **`threshold` por seção (além de `[SETTINGS]`)**
  - **Onde:** `src/joy_core.c` (`joyLoadConfig`), `src/save_config.c`
  - **Descrição:** Hoje `threshold` é sempre global em `[SETTINGS]`. Permitir sobrescrita em `[VSH]`, `[POPS]` e `[UMD-ID]` ajuda quem usa `Analog->DPad` (`remap=2`) ou `Analog->Buttons` (`remap=5`) em jogos diferentes.
- [ ] **Presets rápidos de curva/sensibilidade**
  - **Onde:** `src/joy_core.c`
  - **Descrição:** Atalho ou perfil rápido para alternar entre *Padrão*, *Drift leve* e *Precisão* sem ajustar `Sensitivity`, `Smooth` e `Adjust` um a um.
- [ ] **Facilitar troca de `primarybtn` para evitar conflito com `cwcheatpops`**
  - **Onde:** `release/SEPLUGINS/joysens.ini`, `docs/GUIA-VALORES-E-OSD.md`, `README.md`
  - **Descrição:** Documentar e testar opções práticas de `primarybtn` (ex.: `VOLUP` / `SCREEN`) para quem prefere manter o screenshot do CWCheat ativo no `NOTE`.

---

## 3. Confiabilidade técnica e automação

- [ ] **Teste de paridade numérica `src/minimath.c` vs `<math.h>` `powf`** (`DEB-TEC-002`)
  - **Onde:** `tests/host/`, `src/minimath.c`
  - **Descrição:** Garantir que a curva `Adjust` executada no PSP (`-DNOLIBM`) corresponde às curvas calculadas nos testes de host e exibidas nos diagramas SVG.
- [ ] **`Smooth` independente da taxa de leitura (opcional)**
  - **Onde:** `src/joy_core.c` (`joyMapAxis`)
  - **Descrição:** Hoje `Smooth` é aplicado por *sample* (jogos a 60 Hz e 30 Hz suavizam em velocidades diferentes). Escalar opcionalmente pelo intervalo entre leituras (`this_tick`) deixa a resposta mais uniforme.
- [ ] **Workflow de CI no GitHub Actions** (`DEB-TEC-003`)
  - **Onde:** `.github/workflows/`
  - **Descrição:** Rodar automaticamente `python tests/host/run_all.py`, `python scripts/sync_docs.py --check` e `make -C src lite full` na imagem `pspdev/pspdev:latest` a cada push/PR, podendo publicar artefatos `.prx`.
- [ ] **Tags SemVer e Releases no GitHub**
  - **Onde:** GitHub Releases / `CHANGELOG.md`
  - **Descrição:** Publicar versões marcadas (ex.: `v1.6.0`) com `joysens.prx`, `joysens_lite.prx` e `joysens.ini` prontos para instalação.
- [ ] **Validação em outros modelos e CFWs**
  - **Onde:** `docs/aprendizados/`
  - **Descrição:** Expandir a matriz validada além do `PSP-3000 (6.61 ARK-4 cIPL)` para outros modelos (`1000`, `2000`, `Go`, `Street`) e firmwares (`PRO`, `ME`).

# Estado atual

- Objetivo: estabilidade e compatibilidade preservando os recursos atuais das variantes `lite` e `full`.
- Decisões: validar primeiro no PPSSPP (bloqueio documentado em `APR-001`) e depois em PSP real (`APR-002`, `APR-003`).
- Build Docker com PSPSDK (`pspdev/pspdev:latest`): `make -C src lite full` concluiu com código 0 e **zero avisos de compilador C** em ambas as variantes (permanece apenas o aviso pré-existente do `Makefile` sobre sobrescrita do alvo `clean`).
- Testes no host: `python tests/host/run_all.py` concluiu com código 0 (`config_read`, `save_config`, `panel`, `hook`, `input` FULL e LITE — todos `PASS`).
- PPSSPP 2.0.2 instalado: documentação oficial informa que plugins CFW tradicionais (`SEPLUGINS`) e funções de kernel não são suportados (`EST-03` bloqueado com evidência).
- **Release promovido (`6494ce0`) e validado no PSP-3000 (`6.61 ARK-4 cIPL`) (`APR-003`):**
  - `release/SEPLUGINS/joysens.prx` (`39746` bytes, SHA-256 `4b0fbe9f20b34cb1bbe79041045d823189685bc3115ef1ecb5a0e733bb7bb22d`)
  - `release/SEPLUGINS/joysens_lite.prx` (`21886` bytes, SHA-256 `f2eea8955c3cf8d5c1842b25313cf360dd64f3ce64ebeb3aa26a265cdca0d94e`)
  - Verificados em hardware: `VSH` (XMB), jogo PSP ISO (`ULJM-05479` via `disc0:/UMD_DATA.BIN`), modo `POPS` (`apitype = 0x144` salvando em `[POPS]`), autorrecuperação de `joysens.ini.bak` de `0` bytes (`ERR-013`), OSD limpa em `VSH` e ISO, OSD em tempo real sem tela preta/travamento no `POPS` (após remover conflito `SCREENSHT BTN= 0x800000` em `cwcheatpops.ini`, `DEC-TEC-006`).
  - Limitação visual conhecida no `POPS`: corrida de desenho em buffer único (`0x041BC000` / `0x09410000`) pode sobrepor faixas coloridas/fundo sobre parte da OSD (`VSH` e jogos PSP não sofrem esse efeito).
- Ainda fora da matriz verificada em hardware:
  - Outros modelos de PSP (`1000`/`2000`/`Go`/`Street`) e outros firmwares.
  - Falhas físicas de I/O, perda de energia durante gravação e falha parcial real de hooks (validadas apenas em testes de host).
  - Paridade numérica exata entre `src/minimath.c` (PSP `-DNOLIBM`) e `powf` de `<math.h>` (host).

# 🗺️ Estrutura de Código e Arquitetura — ShadowSens

Plugin PSP de kernel em C compilado com PSPSDK nas variantes `lite` (`joysens_lite.prx`) e `full` (`joysens.prx`).

> Mantenha este documento atualizado sempre que novos módulos forem adicionados ou suas responsabilidades mudarem.

---

## 📂 Mapa Real de Diretórios e Módulos

```text
ShadowSens/
├── src/
│   ├── main.c              # Ciclo de vida do módulo PSP, threads, RTC, hooks e loop de salvamento
│   ├── joy_core.h/.c       # Mapeamento de eixos, modos 0..6, combinações, carga do INI e painel
│   ├── config.h/.c         # Leitura/escrita de INI com cópia temporária, backup e troca atômica
│   ├── save_config.h/.c    # Serialização validada dos 13 campos e mensagem de erro (full)
│   ├── panel.h/.c          # Validação de framebuffer, renderização limitada e nomes de modo (full)
│   ├── hook.h/.c           # Decodificação MIPS, varredura limitada, instalação em duas fases e reversão
│   ├── kernelLibcEx.h/.c   # Funções de string e conversão para ambiente sem libc completa
│   ├── minimath.h/.c       # Aproximações matemáticas (log2/pow2/powf) usadas com -DNOLIBM no PSP
│   ├── debug.h/.c          # Logging em arquivo (ativo apenas fora de -DRELEASE)
│   ├── exports.exp         # Exportações PRX (module_start, module_stop, module_reboot_before)
│   └── Makefile            # Regras de build das variantes lite e full com PSPSDK
├── tests/
│   └── host/
│       ├── pspiofilemgr.h  # Stub de I/O PSP para compilação e testes no host Windows
│       ├── config_read_test.c / run_config_read.py
│       ├── save_config_test.c / run_save_config.py
│       ├── panel_test.c / run_panel.py
│       ├── hook_test.c / run_hook.py
│       ├── input_test.c / run_input.py
│       └── run_all.py      # Executa todas as 5 suítes de host em sequência
├── release/
│   └── SEPLUGINS/          # Arquivos distribuídos (joysens.ini, game.txt, vsh.txt, pops.txt)
├── scripts/
│   └── sync_docs.py        # Sincronizador/validador anti-drift de docs/INDEX.md
└── docs/                   # Governança, decisões (ADRs), erros (postmortems) e aprendizados
```

---

## 🧭 Responsabilidades e Fronteiras

| Módulo | Variante | Responsabilidade |
| :--- | :--- | :--- |
| `src/main.c` | `lite`, `full` | Integração com APIs de kernel do PSP, interrupções, `sceRtcGetCurrentTick`, instalação/reversão de hooks e loop de salvamento com snapshot de `g_settings`. |
| `src/joy_core.h/.c` | `lite`, `full` | Lógica pura testável no host: padrões, `joyMapAxis`, `joyProcessPad`, `joyLoadConfig`, `joyMapButton`/`joyButtonName` e (em `full`) `joyShouldShowPanel` e `joyFormatPanel`. |
| `src/config.h/.c` | `lite`, `full` (sem save em `lite`) | Parsing seguro de INI e persistência atômica em lote (`cfgSetEntries`) usando buffer estático compartilhado para poupar a pilha de 4 KB da thread. |
| `src/save_config.h/.c` | `full` | Validação de faixas e gravação atômica dos 13 campos via `cfgSetEntries`; mensagem ASCII de preservação em falha. |
| `src/panel.h/.c` | `full` | Validação de endereço/largura/`psm` (VRAM e RAM 64 MB), desenho com `unsigned char` na fonte `msx`, alcance máximo de flush de cache e append limitado sem novos imports de kernel. |
| `src/hook.h/.c` | `lite`, `full` | Validação de opcode `J`, busca limitada de `JAL` (`HOOK_SCAN_LIMIT = 64`), checagem de destino comum entre os 4 hooks de controle, publicação de `g_ctrl_common` antes do patch e reversão no encerramento. |
| `src/kernelLibcEx.h/.c` | `lite`, `full` | Implementações locais de `strcasecmp`, `strncasecmp`, `stristr`, `sscanf` e conversores numéricos para kernel PSP. |
| `src/minimath.h/.c` | `lite`, `full` (quando `-DNOLIBM`) | Implementação de `log2`, `pow2` e `powf` para builds PSP sem `libm`. |

---

## 🔒 Invariantes Técnicas

1. **Sem novos imports de kernel:** evitar funções ausentes em firmwares PSP antigos (ex.: `snprintf`); usar `sprintf` em buffers locais estritamente dimensionados e `strlen`/`memcpy`.
2. **Isolamento host-testável:** `joy_core.c`, `panel.c`, `hook.c` (fora de `#ifdef BUILD_PLUGIN`), `config.c` e `save_config.c` devem compilar e passar em `tests/host/run_all.py` sem depender de hardware PSP.
3. **Variante `lite` enxuta:** `panel.o` e `save_config.o` não são compilados nem linkados quando `LITE=1`.

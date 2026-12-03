# Status (handoff)

> Ponto de partida para a próxima sessão. **Sobrescreva este arquivo inteiro** ao fim de cada rodada, sem manter histórico: o histórico fica no git.

**Fase atual:** 0 concluída. Próxima: **Fase 1, Coletores** (`ROADMAP.md` §4)

## Feito nesta rodada
- Fase 0: `src/main.c` (janela vazia, DPI PerMonitorV2), `src/version.h`, `res/` (manifest, `.rc` com VERSIONINFO, ícone), `build.bat`
- Toolchain: LLVM-MinGW (clang), porque o MSVC não está instalado. Build release e debug ok
- Medido: `.exe` de 28 KB, private bytes de 1,6 MB, working set de 11,7 MB (referência); só DLLs do sistema/UCRT
- Meta de RAM redefinida: private bytes ≤ 2 MB + acréscimo de working set ≤ +1,5 MB sobre 11,7 MB

## Próximo passo
1. Fase 1: `src/collect/` com `cpu.c`, `mem.c`, `net.c` e `pdh.c` (disco + GPU com `PdhAddEnglishCounterW`), interface `sample_all()`
2. Modo `--console` no build debug para comparar com o Task Manager; medir o custo por amostra (< 1 ms)
3. **Medir private bytes logo após o PDH entrar**: a folga é de apenas 400 KB; se estourar, a GPU passa a usar `D3DKMTQueryStatistics`

## Pendências / bloqueios
- Nenhuma

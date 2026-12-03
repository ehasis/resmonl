# Status (handoff)

> Ponto de partida para a próxima sessão. **Sobrescreva este arquivo inteiro** ao fim de cada rodada, sem manter histórico: o histórico fica no git.

**Fase atual:** 1 concluída (falta só a conferência visual). Próxima: **Fase 2, Janela e gráficos** (`ROADMAP.md` §4)

## Feito nesta rodada
- `src/collect/`: `cpu.c` (GetSystemTimes), `mem.c`, `net.c` (GetIfTable2/GetIfEntry2, delta por NIC), `pdh.c` (disco + GPU + VRAM), `collect.c` (`collect_init/sample/shutdown`)
- `src/probe.c` + `build.bat probe` → `build\rexmon-probe.exe` para validar os coletores
- Medido: amostra de 1,46 ms em média; PDH com custo fixo de ≈ 9 MB e init de 1,6 a 2,9 s, para qualquer contador
- Metas revistas com aval do usuário ("manter simples"): private bytes ≤ 12 MB, CPU ≤ 0,2 %, amostra ≤ 2 ms

## Próximo passo
1. Fase 2: `render.c` + `ring.c`; 5 painéis; timer chamando `collect_sample()`
2. **Abrir a janela antes do `pdh_init`** (que demora cerca de 2 s): disco/GPU mostram "…" até ficarem prontos
3. Medir private bytes e working set do app real (não só do probe)

## Pendências / bloqueios
- Conferir os valores contra o Task Manager (±5 %), visualmente, quando a Fase 2 estiver de pé

# Status (handoff)

> Ponto de partida para a próxima sessão. **Sobrescreva este arquivo inteiro** ao fim de cada rodada, sem manter histórico: o histórico fica no git.

**Fase atual:** 2 concluída (aguarda a conferência visual do usuário). Próxima: **Fase 3, Configurações básicas** (`ROADMAP.md` §4)

## Feito nesta rodada
- `src/ring.h` (histórico de 120 amostras), `src/render.c/.h` (5 painéis GDI, backbuffer, DPI), `src/main.c` (timer de 1 s, arrastar por qualquer ponto, sem pintura quando minimizada)
- PDH iniciado numa thread de init (`WM_APP_PDH_READY`); a API `collect_sample(s, with_pdh)` foi ajustada
- Cores **das séries** iguais às do Task Manager do Windows 11 (pedido do usuário: só os indicadores; fundo, grade e texto continuam como antes)
- Medido: exe de 39 KB, private bytes de 11,6 MB, working set de 23,0 MB, CPU de ≈ 0,21 % visível / 0,16 % minimizado

## Próximo passo
1. Fase 3: `config.c` (`rexmon.ini`), menu de contexto (intervalo, sempre no topo, transparência, sem bordas, sair)
2. Atenção: o `WM_NCHITTEST` → `HTCAPTION` faz o botão direito abrir o menu de sistema. Tratar `WM_NCRBUTTONUP`/`WM_CONTEXTMENU` para mostrar o menu próprio
3. Duplo clique na área cliente maximiza a janela (efeito do HTCAPTION): **decidido manter como está**

## Pendências / bloqueios
- Usuário: rodar `build\rexmon.exe` e conferir os valores contra o Task Manager (±5 %)
- CPU visível (0,21 %) está no limite da meta de 0,2 %: reavaliar com a medição de 10 min (Fase 4)

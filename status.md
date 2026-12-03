# Status (handoff)

> Ponto de partida para a próxima sessão. **Sobrescreva este arquivo inteiro** ao fim de cada rodada, sem manter histórico: o histórico fica no git.

**Fase atual:** 4, Endurecimento e otimização (`ROADMAP.md` §4), em andamento

## Feito nesta rodada
- `ImmDisableIME(-1)` no início do `wWinMain` (+ `-limm32`): o TSF deixa de carregar (31 → 23 DLLs). Working set −4,3 MB (12,4 → 8,1 MB sem PDH; 21,6 → 17,8 MB com PDH) e private bytes 2,0 → 1,5 MB sem PDH. Os 5 gráficos foram conferidos via `PrintWindow`
- Build sem CRT reavaliado: o ganho de RAM é ≈ 0 (o `ucrtbase` já vem pela `gdi32full`); segue no backlog com a estimativa corrigida
- `.exe` com 46 KB

## Próximo passo
1. Conferir o menu do botão direito, o arrastar e o redimensionar com o IME desligado (não deve mudar nada)
2. Fase 4: teste de 24 h (handles/GDI/RAM), medição de CPU por 10 min (com e sem PDH), casos de borda (suspensão, NIC/disco USB entrando/saindo, sem GPU)
3. Testar com DPI ≠ 100 % e com mudança de monitor

## Pendências / bloqueios
- Usuário: conferir os valores contra o Task Manager (±5 %)
- Filtro de discos testado só com um NVMe interno: conectar um USB e rodar `build\rexmon-probe.exe 2` (deve aparecer "fora")
- CPU visível (0,21 %) no limite da meta de 0,2 %: confirmar na medição longa

# Status (handoff)

> Ponto de partida para a próxima sessão. **Sobrescreva este arquivo inteiro** ao fim de cada rodada, sem manter histórico: o histórico fica no git.

**Fase atual:** 4, Endurecimento e otimização (`ROADMAP.md` §4), em andamento

## Feito nesta rodada
- Painel de memória mostra o commit (`commit 18.9 / 31.8 GB`, de `GlobalMemoryStatusEx`) e tem alerta: borda amarela (atenção) ou vermelha (crítico), com o trecho que disparou em vermelho. Pior de dois sinais: commit/limite 80/90 % e RAM em uso 90/95 %, com histerese de 5 pontos
- Chaves novas no `.ini`: `CommitWarn`, `CommitCrit`, `RamWarn`, `RamCrit`, `MemHysteresis`, gravadas com os padrões ao salvar
- Testado com limites forçados no `.ini`: normal, atenção, crítico pelo commit, crítico pela RAM e janela estreita (o commit some). A descida com histerese não foi exercitada ao vivo
- `ImmDisableIME(-1)` (rodada anterior, validado pelo usuário): working set 12,4 → 8,1 MB sem PDH
- `.exe` com 48 KB (+2,5 KB)

## Próximo passo
1. Fase 4: teste de 24 h (handles/GDI/RAM), medição de CPU por 10 min (com e sem PDH), casos de borda (suspensão, NIC/disco USB entrando/saindo, sem GPU)
2. Testar com DPI ≠ 100 % e com mudança de monitor (inclui a espessura da borda de alerta)

## Pendências / bloqueios
- Usuário: conferir os valores contra o Task Manager (±5 %), incluindo o commit ("Confirmada" na aba Memória)
- Filtro de discos testado só com um NVMe interno: conectar um USB e rodar `build\rexmon-probe.exe 2` (deve aparecer "fora")
- CPU visível (0,21 %) no limite da meta de 0,2 %: confirmar na medição longa

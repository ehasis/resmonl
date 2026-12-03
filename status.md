# Status (handoff)

> Ponto de partida para a próxima sessão. **Sobrescreva este arquivo inteiro** ao fim de cada rodada, sem manter histórico: o histórico fica no git.

**Fase atual:** 3 concluída (+ opção `UsePdh`). Próxima: **Fase 4, Endurecimento e otimização** (`ROADMAP.md` §4)

## Feito nesta rodada
- Opção `UsePdh` (`.ini` + menu "Disco e GPU (PDH)"): desligada, disco e GPU mostram "desativado" e o app cai para 2,0 MB de private bytes (contra 11,6 MB). Liga/desliga em tempo real, inclusive durante o carregamento (testado)
- Duplo clique maximiza/restaura também sem bordas (limitado à área de trabalho)
- Build sem CRT movido para o backlog
- Docs: corrigido um `\r` corrompido no `CLAUDE.md`; a nota do duplo clique entrou no `ROADMAP.md`

## Próximo passo
1. Fase 4: teste de 24 h (handles/GDI/RAM), medição de CPU por 10 min (com e sem PDH), casos de borda (suspensão, NIC entrando/saindo, sem GPU)
2. Testar com DPI ≠ 100 % e com mudança de monitor

## Pendências / bloqueios
- Usuário: conferir os valores contra o Task Manager (±5 %)
- CPU visível (0,21 %) no limite da meta de 0,2 %: confirmar na medição longa

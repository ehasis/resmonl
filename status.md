# Status (handoff)

> Ponto de partida para a próxima sessão. **Sobrescreva este arquivo inteiro** ao fim de cada rodada, sem manter histórico: o histórico fica no git.

**Fase atual:** 3 concluída. Próxima: **Fase 4, Endurecimento e otimização** (`ROADMAP.md` §4)

## Feito nesta rodada
- `src/config.c/.h`: `rexmon.ini` ao lado do exe (fallback para `%APPDATA%\rexmon`), com leitura que aceita X/Y negativos
- `src/main.c`: menu do botão direito (intervalo, transparência, sempre no topo, sem bordas, sair); modo sem bordas redimensionável pelas beiradas; posição salva em `WM_EXITSIZEMOVE` e ao sair; posição validada com `MonitorFromRect`
- Testado com mouse e teclado reais (ver `ROADMAP.md` Fase 3); `.exe` com 44 KB
- Decisão: o duplo clique na área cliente continua maximizando (efeito do HTCAPTION)

## Próximo passo
1. Fase 4: teste de 24 h (handles/GDI/RAM), medição de CPU por 10 min, casos de borda (suspensão, NIC entrando/saindo, sem GPU)
2. Testar com DPI ≠ 100 % e com mudança de monitor

## Pendências / bloqueios
- Usuário: conferir os valores contra o Task Manager (±5 %)
- CPU visível (0,21 %) no limite da meta de 0,2 %: confirmar na medição longa

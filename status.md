# Status (handoff)

> Ponto de partida para a próxima sessão. **Sobrescreva este arquivo inteiro** ao fim de cada rodada, sem manter histórico: o histórico fica no git.

**Fase atual:** 4, Endurecimento e otimização (`ROADMAP.md` §4), em andamento

## Feito nesta rodada
- Padrões novos: `UsePdh=0`, `Borderless=1`, janela de 300×420 px lógicos (era 240×330)
- `.ini`: só usa o da pasta do `.exe` se ele já existir (mesmo vazio); senão, `%APPDATA%\rexmon\rexmon.ini`. O app nunca cria o `.ini` na pasta do `.exe`
- Menu: "Restaurar padrões..." (com confirmação) volta opções, limites do alerta e tamanho; mantém a posição
- Memória: GB inteiros e sem a palavra "commit" (`95%  ·  14 / 15 GB  ·  25 / 32 GB`)
- Testado: sem `.ini` no exe (criou no `%APPDATA%`), `.ini` vazio no exe (usado, `%APPDATA%` intocado), restaurar padrões via teclado e alerta crítico real de RAM (95 %)
- `.exe` com 49 KB

## Próximo passo
1. Fase 4: teste de 24 h (handles/GDI/RAM), medição de CPU por 10 min (com e sem PDH), casos de borda (suspensão, NIC/disco USB entrando/saindo, sem GPU)
2. Testar com DPI ≠ 100 % e com mudança de monitor (inclui a espessura da borda de alerta)

## Pendências / bloqueios
- Usuário: conferir os valores contra o Task Manager (±5 %), incluindo o commit ("Confirmada" na aba Memória)
- Filtro de discos testado só com um NVMe interno: conectar um USB e rodar `build\rexmon-probe.exe 2` (deve aparecer "fora")
- CPU visível (0,21 %) no limite da meta de 0,2 %: confirmar na medição longa

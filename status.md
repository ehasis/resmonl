# Status (handoff)

> Ponto de partida para a próxima sessão. **Sobrescreva este arquivo inteiro** ao fim de cada rodada, sem manter histórico: o histórico fica no git.

**Fase atual:** 4, Endurecimento e otimização (`ROADMAP.md` §4), em andamento

## Feito nesta rodada
- GPU desativada (`UsePdh=0`): o card some (`render_panels` conta 4) e os outros dividem a altura. O tamanho da janela nunca muda ao alternar a GPU (decisão do usuário, que desistiu do redimensionamento proporcional)
- Tamanho padrão fixo: 300×420, com ou sem GPU
- Testado: 250×486 nos três estados (sem GPU → com GPU → sem GPU); capturas conferidas
- Rodada anterior: janela fora da tela volta ao monitor mais próximo (ao abrir e no `WM_DISPLAYCHANGE`). `.exe` com 51 KB

## Próximo passo
1. Fase 4: teste de 24 h (handles/GDI/RAM), medição de CPU por 10 min (com e sem PDH), casos de borda (suspensão, NIC/disco USB entrando/saindo, sem GPU)
2. Testar com DPI ≠ 100 % e com mudança de monitor real (reconectar o segundo monitor; sessão remota abrindo e fechando)
3. Confirmar num logon real que o rexmon abre sozinho com "Iniciar com o Windows" marcado

## Pendências / bloqueios
- Usuário: conferir os valores contra o Task Manager (±5 %), incluindo o commit ("Confirmada" na aba Memória)
- Filtro de discos testado só com um NVMe interno: conectar um USB e rodar `build\rexmon-probe.exe 2` (deve aparecer "fora")
- CPU visível (0,21 %) no limite da meta de 0,2 %: confirmar na medição longa

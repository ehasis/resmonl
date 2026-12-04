# Status (handoff)

> Ponto de partida para a próxima sessão. **Sobrescreva este arquivo inteiro** ao fim de cada rodada, sem manter histórico: o histórico fica no git.

**Fase atual:** 4, Endurecimento e otimização (`ROADMAP.md` §4), em andamento

## Feito nesta rodada
- Menu: "Iniciar com o Windows" (`src/autostart.c`): valor `rexmon` em `HKCU\...\CurrentVersion\Run`, sem admin. Marcado só se apontar para este `.exe` e não estiver "Desabilitado" no Gerenciador de Tarefas (`StartupApproved\Run`); ao marcar, limpa esse "Desabilitado"
- Testado pelo menu: ligar, desligar e religar depois de desabilitado no Task Manager (registro conferido a cada passo; estado final: desligado)
- `-ladvapi32` (a DLL já era carregada pelo processo: sem custo de RAM). `.exe` com 50 KB
- README e ROADMAP (decisão 7) atualizados

## Próximo passo
1. Fase 4: teste de 24 h (handles/GDI/RAM), medição de CPU por 10 min (com e sem PDH), casos de borda (suspensão, NIC/disco USB entrando/saindo, sem GPU)
2. Testar com DPI ≠ 100 % e com mudança de monitor (inclui a espessura da borda de alerta)
3. Confirmar num logon real que o rexmon abre sozinho com o item marcado

## Pendências / bloqueios
- Usuário: conferir os valores contra o Task Manager (±5 %), incluindo o commit ("Confirmada" na aba Memória)
- Filtro de discos testado só com um NVMe interno: conectar um USB e rodar `build\rexmon-probe.exe 2` (deve aparecer "fora")
- CPU visível (0,21 %) no limite da meta de 0,2 %: confirmar na medição longa

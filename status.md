# Status (handoff)

> Ponto de partida para a próxima sessão. **Sobrescreva este arquivo inteiro** ao fim de cada rodada, sem manter histórico: o histórico fica no git.

**Fase atual:** 4, Endurecimento e otimização (`ROADMAP.md` §4), em andamento

## Feito nesta rodada
- Bug: a janela abriu invisível numa sessão remota (posição salva em X=-435, W=436, de um monitor desligado; o `MonitorFromRect` aceitava 1 px visível)
- Correção (`fit_to_monitor` em `main.c`): se menos da metade da largura ou da altura cair na área de trabalho do monitor mais próximo, a janela é trazida para dentro dele (encolhe se não couber). Vale ao abrir e no `WM_DISPLAYCHANGE`, com o app aberto
- Testado: posição real problemática → abriu em 0,0; janela jogada para fora + `WM_DISPLAYCHANGE` → voltou; mais da metade visível → não mexe
- `.ini` do usuário (`%APPDATA%`) ficou com X=0, Y=0 (backup da posição antiga no scratchpad da sessão)
- Na rodada anterior: menu "Iniciar com o Windows" (registro `Run`). `.exe` com 51 KB

## Próximo passo
1. Fase 4: teste de 24 h (handles/GDI/RAM), medição de CPU por 10 min (com e sem PDH), casos de borda (suspensão, NIC/disco USB entrando/saindo, sem GPU)
2. Testar com DPI ≠ 100 % e com mudança de monitor real (reconectar o segundo monitor; sessão remota abrindo e fechando)
3. Confirmar num logon real que o rexmon abre sozinho com "Iniciar com o Windows" marcado

## Pendências / bloqueios
- Usuário: conferir os valores contra o Task Manager (±5 %), incluindo o commit ("Confirmada" na aba Memória)
- Filtro de discos testado só com um NVMe interno: conectar um USB e rodar `build\rexmon-probe.exe 2` (deve aparecer "fora")
- CPU visível (0,21 %) no limite da meta de 0,2 %: confirmar na medição longa

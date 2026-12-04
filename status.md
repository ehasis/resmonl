# Status (handoff)

> Ponto de partida para a próxima sessão. **Sobrescreva este arquivo inteiro** ao fim de cada rodada, sem manter histórico: o histórico fica no git.

**Fase atual:** 4, Endurecimento e otimização (`ROADMAP.md` §4), em andamento

## Feito nesta rodada
- Ícone na bandeja (`src/tray.c`, decisão 8): três barras, CPU, memória e disco (% de tempo ativo), uma faixa por pixel de altura, com histerese; a barra da memória fica amarela/vermelha com o alerta. Clique mostra/oculta a janela, botão direito abre o menu, dica com os valores (atualizada só com o mouse por perto). `Tray=1` no `.ini` e item de menu; volta sozinho no `TaskbarCreated`
- Cor da CPU trocada de ciano `#39B8E3` para turquesa `#2EC9B0` (janela e bandeja): ficava perto demais do azul da memória (ΔE2000 15,5 → 35,4)
- Regra dos objetos GDI revista (`CLAUDE.md`, `ROADMAP.md` §3): o HICON é criado e destruído na mesma chamada, só quando a imagem muda
- Medido: `.exe` com 54,3 KB (+4,3 KB com a bandeja); com o ícone, +0,3 MB de private bytes (1,9 MB), +1,5 MB de working set (10,4 MB) e +2 objetos GDI (31). Handles constantes após 20 `TaskbarCreated` e 40 s de carga oscilante
- Testado: barras (disco sob carga de gravação paralela), cores de atenção e crítico, dica, clique (oculta/mostra) e menu pela bandeja

## Próximo passo
1. Fase 4: teste de 24 h (handles/GDI/RAM, agora com a bandeja), medição de CPU por 10 min (com e sem PDH), casos de borda (suspensão, NIC/disco USB entrando/saindo, sem GPU)
2. Testar com DPI ≠ 100 % (ícone de 20/24/32 px) e com mudança de monitor real
3. Confirmar num logon real que o rexmon abre sozinho e que o ícone aparece mesmo se o Explorer subir depois

## Pendências / bloqueios
- Usuário: conferir os valores contra o Task Manager (±5 %), incluindo o commit
- Filtro de discos testado só com um NVMe interno: conectar um USB e rodar `build\rexmon-probe.exe 2`
- CPU visível (0,21 %) no limite da meta de 0,2 %: confirmar na medição longa

# Status (handoff)

> Ponto de partida para a próxima sessão. **Sobrescreva este arquivo inteiro** ao fim de cada rodada, sem manter histórico: o histórico fica no git.

**Fase atual:** 3 concluída (+ `UsePdh` + disco sem PDH). Próxima: **Fase 4, Endurecimento e otimização** (`ROADMAP.md` §4)

## Feito nesta rodada
- Disco saiu do PDH: `src/collect/disk.c` (`IOCTL_DISK_PERFORMANCE`, só discos internos, sem admin), validado contra o PDH (valores idênticos, ≈ 9 µs/amostra)
- PDH agora é só GPU/VRAM; o item de menu virou "GPU (PDH)". Com `UsePdh=0`: 4 de 5 gráficos funcionando, com 2,0 MB de private bytes
- `rexmon-probe` lista os `PhysicalDrive` e diz quais entram; aceita `nopdh`
- `.exe` com 46 KB

## Próximo passo
1. Fase 4: teste de 24 h (handles/GDI/RAM), medição de CPU por 10 min (com e sem PDH), casos de borda (suspensão, NIC/disco USB entrando/saindo, sem GPU)
2. Testar com DPI ≠ 100 % e com mudança de monitor

## Pendências / bloqueios
- Usuário: conferir os valores contra o Task Manager (±5 %)
- Filtro de discos testado só com um NVMe interno: conectar um USB e rodar `build\rexmon-probe.exe 2` (deve aparecer "fora")
- CPU visível (0,21 %) no limite da meta de 0,2 %: confirmar na medição longa

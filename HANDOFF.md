# Handoff

> Ponto de partida para a próxima sessão. **Sobrescreva este arquivo inteiro** ao fim de cada rodada, sem manter histórico: o histórico fica no git.

**Fase atual:** 4, Endurecimento e otimização (`ROADMAP.md` §4), em andamento

## Feito nesta rodada
- App renomeado para **resmonl** (Resource Monitor Lite); `CLAUDE.md` → `AGENTS.md`, `status.md` → `HANDOFF.md`; licença MIT
- Interface em português e inglês, embutida (decisão 9): `src/lang.c` com `tr(id)`, padrão automático pelo idioma do Windows, submenu "Idioma / Language", `Language` no `.ini`. Testado: painéis em auto/pt/en (`PrintWindow`), menu em inglês e troca ao vivo para português pelo menu (gravou `Language=1`)
- `.exe` com 56,3 KB (+2 KB)

## Próximo passo
1. Fase 4: teste de 24 h (handles/GDI/RAM, agora com a bandeja), medição de CPU por 10 min (com e sem PDH), casos de borda (suspensão, NIC/disco USB entrando/saindo, sem GPU)
2. Testar com DPI ≠ 100 % (ícone de 20/24/32 px) e com mudança de monitor real
3. Confirmar num logon real que o resmonl abre sozinho e que o ícone aparece mesmo se o Explorer subir depois

## Pendências / bloqueios
- Usuário: conferir os valores contra o Task Manager (±5 %), incluindo o commit
- Filtro de discos testado só com um NVMe interno: conectar um USB e rodar `build\resmonl-probe.exe 2`
- CPU visível (0,21 %) no limite da meta de 0,2 %: confirmar na medição longa
- Idioma: não testado num Windows em inglês (o automático foi validado só em pt-BR)

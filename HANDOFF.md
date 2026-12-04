# Handoff

> Ponto de partida para a próxima sessão. **Sobrescreva este arquivo inteiro** ao fim de cada rodada, sem manter histórico: o histórico fica no git.

**Fase atual:** 4, Endurecimento e otimização (`ROADMAP.md` §4), em andamento

## Feito nesta rodada
- App renomeado para **resmonl** (Resource Monitor Lite); `CLAUDE.md` → `AGENTS.md`, `status.md` → `HANDOFF.md`; licença MIT
- Interface em 6 idiomas embutidos (decisão 9): pt, en, es, de, fr, it em `src/lang.c` (`tr(id)`, uma tabela por idioma), automático pelo idioma do Windows, submenu "Idioma", `Language` no `.ini` com o código (`auto`, `pt`, `en`...). Testado: painéis em todos os idiomas (`PrintWindow`, 300 e 160 px), menu em inglês e troca ao vivo pelo menu
- `render.c`: o valor do painel tem prioridade e o rótulo que não cabe é cortado com "…" (antes, "Datenträger"/"Netzwerk" sobrepunham o valor a 160 px)
- Item de menu "Sobre..." (grupo app): nome, versão, autor, licença e data da compilação; autor e licença em `version.h`
- `Language` no `.ini` pelo código; submenu Idioma em ordem alfabética; menu reorganizado em grupos; "GPU (PDH)" → "Mostrar GPU"; corrigido o Sair (ID colidia com o de Português)
- `.exe` com 63,0 KB (+8,7 KB desde 54,3 KB)

## Próximo passo
1. Fase 4: teste de 24 h (handles/GDI/RAM, agora com a bandeja), medição de CPU por 10 min (com e sem PDH), casos de borda (suspensão, NIC/disco USB entrando/saindo, sem GPU)
2. Testar com DPI ≠ 100 % (ícone de 20/24/32 px) e com mudança de monitor real
3. Confirmar num logon real que o resmonl abre sozinho e que o ícone aparece mesmo se o Explorer subir depois

## Pendências / bloqueios
- Usuário: conferir os valores contra o Task Manager (±5 %), incluindo o commit
- Filtro de discos testado só com um NVMe interno: conectar um USB e rodar `build\resmonl-probe.exe 2`
- CPU visível (0,21 %) no limite da meta de 0,2 %: confirmar na medição longa
- Idiomas: traduções de es/de/fr/it sem revisão de nativo; o automático só foi validado em pt-BR

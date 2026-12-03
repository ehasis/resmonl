# rexmon

Monitor de recursos ultraleve para Windows: uma janela compacta com 5 gráficos ao vivo (CPU, memória, disco, rede e GPU), em C Win32 puro + GDI.

## Comece por aqui
1. Leia `status.md`: o handoff da última rodada (o que foi feito e o próximo passo).
2. Consulte `ROADMAP.md` para escopo, arquitetura, fases, metas e riscos. Ele é a fonte da verdade do escopo.

## Ao encerrar uma rodada
- **Reescreva `status.md` por inteiro**: fase atual, o que foi feito nesta rodada, o próximo passo e as pendências. Sem histórico e curto (≤ 20 linhas).
- Marque os checkboxes concluídos em `ROADMAP.md`.
- Se uma decisão de escopo mudar, atualize `ROADMAP.md` §1 (decisões) ou §8 (backlog).

## Regras do projeto
- **Leveza acima de tudo.** Respeite as metas de `ROADMAP.md` §2 (exe ≤ 150 KB, RAM ≤ 4 MB, CPU ≤ 0,1 %). Antes de adicionar qualquer dependência, feature ou alocação, pergunte quanto ela custa.
- Só Windows 10 1809+ / 11. Nada de frameworks (Qt, wxWidgets, ImGui, .NET): apenas Win32 + GDI + PDH + iphlpapi.
- C (ou C++ "C-like": sem exceções, sem RTTI, sem STL).
- Uma thread; zero alocação dinâmica após a inicialização; objetos GDI criados uma vez.
- PDH: use sempre `PdhAddEnglishCounterW`, porque os nomes de contadores são localizados (pt-BR).
- Escopo v1 = só totais agregados + configurações básicas. Itens do backlog (bandeja, alertas, CSV, métricas por processo...) **não** entram sem decisão explícita do usuário.

## Build
- Toolchain MSVC (`cl`), a partir do Developer Command Prompt / `vcvars64.bat`.
- `build.bat` (será criado na Fase 0). Flags de release: `/O1 /GL /Gy /MT` + `/LTCG /OPT:REF /OPT:ICF`.
- Depois de cada build relevante, meça o tamanho do `.exe` e anote no `status.md` se ele mudar significativamente.

## Convenções
- Documentação e comentários de alto nível em português; identificadores no código em inglês.
- Commits pequenos, por fase ou entregável.

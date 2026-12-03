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
- **Leveza acima de tudo.** Respeite as metas de `ROADMAP.md` §2 (exe ≤ 150 KB, private bytes ≤ 2 MB, working set ≤ +1,5 MB sobre a janela vazia, CPU ≤ 0,1 %). Antes de adicionar qualquer dependência, feature ou alocação, pergunte quanto ela custa.
- Só Windows 10 1809+ / 11. Nada de frameworks (Qt, wxWidgets, ImGui, .NET): apenas Win32 + GDI + PDH + iphlpapi.
- C (ou C++ "C-like": sem exceções, sem RTTI, sem STL).
- Uma thread; zero alocação dinâmica após a inicialização; objetos GDI criados uma vez.
- PDH: use sempre `PdhAddEnglishCounterW`, porque os nomes de contadores são localizados (pt-BR).
- Escopo v1 = só totais agregados + configurações básicas. Itens do backlog (bandeja, alertas, CSV, métricas por processo...) **não** entram sem decisão explícita do usuário.

## Build
- Toolchain: **LLVM-MinGW** (clang + lld + windres, UCRT), instalado via winget e presente no PATH. O MSVC não está instalado.
- `build.bat [release|debug]` gera `build\rexmon.exe`. Pelo PowerShell, chame com o caminho absoluto: `cmd /c C:\IA\rexmon\build.bat`.
- `_WIN32_WINNT=0x0A00` é definido no `build.bat`; sem ele, as APIs de DPI (`GetDpiForSystem` etc.) não ficam declaradas.
- Para conferir as dependências: `llvm-objdump -p build\rexmon.exe | Select-String "DLL Name"`. Só podem aparecer DLLs do sistema e `api-ms-win-crt-*`.
- Depois de cada build relevante, meça o tamanho do `.exe` e anote no `status.md` se ele mudar significativamente.
- Medição de RAM: `Get-Process rexmon` (WorkingSet64 / PrivateMemorySize64). Os nomes dos contadores PDH estão em pt-BR nesta máquina.

## Convenções
- Documentação e comentários de alto nível em português; identificadores no código em inglês.
- Commits pequenos, por fase ou entregável.

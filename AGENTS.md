# Resource Monitor Lite (resmonl)

Monitor de recursos ultraleve para Windows: uma janela compacta com 5 gráficos ao vivo (CPU, memória, disco, rede e GPU), em C Win32 puro + GDI.

## Comece por aqui
1. Leia `HANDOFF.md`: o handoff da última rodada (o que foi feito e o próximo passo).
2. Consulte `ROADMAP.md` para escopo, arquitetura, fases, metas e riscos. Ele é a fonte da verdade do escopo.

## Ao encerrar uma rodada
- **Reescreva `HANDOFF.md` por inteiro**: fase atual, o que foi feito nesta rodada, o próximo passo e as pendências. Sem histórico e curto (≤ 20 linhas).
- Marque os checkboxes concluídos em `ROADMAP.md`.
- Se uma decisão de escopo mudar, atualize `ROADMAP.md` §1 (decisões) ou §8 (backlog).

## Regras do projeto
- **Leveza acima de tudo.** Respeite as metas de `ROADMAP.md` §2 (exe ≤ 150 KB, private bytes ≤ 12 MB, working set ≤ +12 MB sobre a janela vazia, CPU ≤ 0,2 %, amostra ≤ 2 ms). Antes de adicionar qualquer dependência, feature ou alocação, pergunte quanto ela custa.
- Só Windows 10 1809+ / 11. Nada de frameworks (Qt, wxWidgets, ImGui, .NET): apenas Win32 + GDI + PDH + iphlpapi.
- C (ou C++ "C-like": sem exceções, sem RTTI, sem STL).
- Uma thread de UI (mais a thread de init do PDH, que termina sozinha); zero alocação dinâmica após a inicialização (exceção: o buffer de arrays do PDH, que só cresce); objetos GDI persistentes criados uma vez (recriados só quando o DPI muda). Exceção: o HICON da bandeja (`tray.c`), criado e destruído na mesma chamada e só quando a imagem muda; a contagem de handles GDI/USER deve ficar constante em execução contínua.
- Para inspecionar a janela: `PrintWindow(hwnd, dc, 2)` via PowerShell/Add-Type (o `SetForegroundWindow` + `CopyFromScreen` captura a janela errada).
- Para testar a UI: `mouse_event`/`keybd_event`/`SetCursorPos` via Add-Type. Menus popup não aparecem no `PrintWindow`: use `CopyFromScreen` com a janela em `TopMost=1`. O ícone da bandeja nasce oculto na seta "^" do Windows 11, e o flyout fecha entre comandos: para testar, crie `IsPromoted=1` (DWORD) na entrada do resmonl em `HKCU\Control Panel\NotifyIconSettings` e remova o valor no fim. Durante testes, o `.ini` é sobrescrito: é o `build\resmonl.ini` se ele existir, senão o `%APPDATA%\resmonl\resmonl.ini`. Faça backup antes e restaure o estado original no fim (inclusive apagando o do `%APPDATA%`, se ele não existia).
- PDH: use sempre `PdhAddEnglishCounterW`, porque os nomes de contadores são localizados (pt-BR). O PDH custa ≈ 9 MB e cerca de 2 s no init, de forma fixa (medido); foi aceito para manter o código simples.
- O PDH só é usado para GPU/VRAM; o disco vem de `IOCTL_DISK_PERFORMANCE` (`disk.c`), sempre ativo. `UsePdh=0` no `.ini` (ou o item de menu "Mostrar GPU") desliga o PDH. A `pdh.dll` continua importada estaticamente (é barata); o custo está no catálogo, carregado no primeiro `PdhAdd*Counter`.
- Mantenha as coisas simples: entre otimização complexa e subir a meta, o usuário prefere subir a meta.
- Escopo v1 = só totais agregados + configurações básicas + ícone na bandeja (barras de CPU, memória e disco). Itens do backlog (minimizar para a bandeja, alertas, CSV, métricas por processo...) **não** entram sem decisão explícita do usuário.

## Build
- Toolchain: **LLVM-MinGW** (clang + lld + windres, UCRT), instalado via winget e presente no PATH. O MSVC não está instalado.
- `build.bat [release|debug]` gera `build\resmonl.exe`. Pelo PowerShell, chame com o caminho absoluto: `cmd /c C:\IA\resmonl\build.bat`.
- `build.bat probe` gera `build\resmonl-probe.exe [amostras] [intervalo_ms]`, uma ferramenta de console que imprime as amostras, o custo por coletor e os private bytes.
- `_WIN32_WINNT=0x0A00`, `UNICODE` e `WIN32_LEAN_AND_MEAN` são definidos no `build.bat`, não nos fontes.
- `resmonl-probe [n] [ms] [nopdh]` também lista os `PhysicalDrive` e diz quais entram no total de disco.
- iphlpapi no MinGW: inclua `<winsock2.h>` e `<ws2ipdef.h>` **antes** de `<iphlpapi.h>`; sem isso, `MIB_IF_ROW2`/`GetIfTable2` não aparecem.
- Para conferir as dependências: `llvm-objdump -p build\resmonl.exe | Select-String "DLL Name"`. Só podem aparecer DLLs do sistema e `api-ms-win-crt-*`.
- Depois de cada build relevante, meça o tamanho do `.exe` e anote no `HANDOFF.md` se ele mudar significativamente.
- Para editar docs, prefira a ferramenta Edit. Em scripts Python, `\r` dentro de strings vira um retorno de carro (já corrompeu `build\resmonl.ini`). No Bash, `cmd //c build.bat` não acha o `.bat`: compile pelo PowerShell e não encadeie edições depois de um build que pode falhar.
- Medição de RAM: `Get-Process resmonl` (WorkingSet64 / PrivateMemorySize64). Os nomes dos contadores PDH estão em pt-BR nesta máquina.

## Convenções
- Documentação e comentários de alto nível em português; identificadores no código em inglês.
- Textos da interface nunca ficam soltos no código: todo texto visível vai para `src/lang.c` (um `StrId` em `lang.h` e a tradução em todas as tabelas: pt, en, es, de, fr e it) e é lido com `tr(id)`. Nomes próprios (CPU, GPU, "Resource Monitor Lite") e os nomes dos idiomas no submenu não são traduzidos.
- Commits pequenos, por fase ou entregável.

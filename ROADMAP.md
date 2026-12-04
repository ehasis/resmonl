# Resource Monitor Lite (resmonl) — Roadmap

Monitor de recursos **ultraleve** para Windows: uma janela compacta com 5 gráficos ao vivo (CPU, memória, disco, rede e GPU).

## 1. Decisões da entrevista

| # | Tema | Decisão |
|---|------|---------|
| 1 | Plataforma | **Somente Windows** (10 1809+ / 11) |
| 2 | Interface | **Janela compacta + ícone na bandeja** (bandeja incluída pela decisão 8), sem overlay |
| 3 | Stack | **C/C++ Win32 puro**: GDI, sem frameworks |
| 4 | Granularidade | **Só totais agregados**, uma série por recurso |
| 5 | Extras | **Configurações básicas**: intervalo, sempre no topo, transparência e posição, persistidos em `.ini` |
| 6 | Alerta de memória | **Commit no painel de memória + borda de alerta** (decisão do usuário, 2026-12-03): mostra `commit usado / limite` (em GB inteiros, sem a palavra "commit": `69%  ·  10 / 15 GB  ·  19 / 32 GB`); borda amarela em atenção e vermelha em crítico, com o trecho que disparou em vermelho. Limites no `.ini`. A taxa de leitura do pagefile (hard faults/s) fica no backlog |
| 7 | Iniciar com o Windows | **Item de menu marcável** (decisão do usuário, 2026-12-04): valor `resmonl` em `HKCU\...\CurrentVersion\Run` (por usuário, sem admin). O estado fica no registro, não no `.ini`, e respeita o "Desabilitado" do Gerenciador de Tarefas (`StartupApproved\Run`) |
| 8 | Ícone na bandeja | **Três barras, como a do Gerenciador de Tarefas** (decisão do usuário, 2026-12-04; o disco entrou na mesma data): CPU (turquesa), memória (RAM %, azul) e disco (% de tempo ativo, verde-limão), da esquerda para a direita (4 + 2 + 4 + 2 + 4 px a 16 px), uma faixa por pixel de altura do ícone (16 a 100 % de DPI), com histerese de ¼ de faixa. A barra da memória segue o alerta da decisão 6 (amarela/vermelha, o pior entre RAM e commit). O ícone só é reenviado ao Explorer quando a imagem muda, e o HICON é criado e destruído na mesma chamada (exceção à regra dos objetos GDI, ver §3; o cache de ícones foi descartado porque triplicaria os objetos GDI). Clique mostra/oculta a janela; botão direito abre o menu; a dica mostra os valores em texto (atualizada só com o mouse por perto). `Tray=1` no `.ini` (padrão) e item de menu "Ícone na bandeja". Custo medido: +0,3 MB de private bytes, +1,5 MB de working set, +2 objetos GDI, +3,7 KB no `.exe`; `NIM_MODIFY` ≈ 0,2 a 0,3 ms por mudança |
| 9 | Idiomas | **Português (pt-BR), inglês, espanhol, alemão, francês e italiano, embutidos no `.exe`** (decisão do usuário, 2026-12-04; os quatro últimos entraram na mesma data): sem arquivo externo; uma tabela estática por idioma em `src/lang.c` (`tr(id)`, texto faltante cai para o inglês), sem alocação. Padrão automático: o idioma da interface do Windows, se for um dos seis; senão, inglês. Submenu "Idioma" com os nomes nativos e troca ao vivo; `Language` no `.ini` com o código do idioma (`auto`, `pt`, `en`, `es`, `de`, `fr`, `it`; maiúsculas indiferentes, valor desconhecido = `auto`). Rótulo de painel que não cabe (ex.: "Datenträger" a 160 px) é cortado com reticências; o valor tem prioridade. Os números continuam com ponto decimal; o `resmonl-probe` (ferramenta de diagnóstico) fica só em português. Custo: +6,6 KB no `.exe` (54,3 → 60,9 KB) |

**Fora do escopo da v1:** minimizar para a bandeja, alertas (exceto o de memória, decisão 6), log CSV, escolha de disco/NIC, métricas por núcleo, por dispositivo ou por processo, Linux e macOS (ver o [Backlog](#8-backlog-pós-v1)).

## 2. Metas de leveza (critérios de aceite)

| Métrica | Meta | Como medir |
|---|---|---|
| Tamanho do `.exe` | ≤ 150 KB | tamanho do arquivo |
| **Private bytes (métrica principal)** | ≤ 12 MB | `(Get-Process resmonl).PrivateMemorySize64` |
| Acréscimo de working set | ≤ +12 MB sobre a janela vazia (referência: 11,7 MB) | `(Get-Process resmonl).WorkingSet64` menos a referência |
| Working set total | só informativo, não é meta | idem |
| CPU média @ 1 s | ≤ 0,2 % de um núcleo (custo por amostra ≤ 2 ms) | `typeperf "\Process(resmonl)\% Processor Time"` por 10 min |
| CPU minimizado | ≈ 0 % (sem pintura) | idem |
| Wakeups/s | 1 por intervalo, sem polling extra | Windows Performance Recorder (opcional) |
| Dependências | nenhuma DLL fora do sistema | `llvm-objdump -p build\resmonl.exe` |
| Handles / GDI objects | estáveis ao longo de 24 h (sem vazamento) | Task Manager (colunas GDI/Handles) |

> **Modo leve (`UsePdh=0`):** só a GPU fica sem valor (o disco não usa PDH desde 2026-12-03); o app fica em ≈ 1,5 MB de private bytes e ≈ 8,1 MB de working set (com `ImmDisableIME`; antes, 2,0 MB e 12,4 MB). Com o PDH: 10,7 MB e 17,8 MB.
>
> **Por que não há meta de working set total:** uma janela Win32 **vazia** já tem cerca de 11,7 MB de working set no Windows 11, quase tudo em páginas compartilhadas de user32, gdi32, DWM e text services, que o app não controla. Por isso, a métrica principal passou a ser private bytes e o working set é medido como acréscimo sobre a referência da Fase 0 (decisão do usuário, 2026-12-03). Boa parte dessa referência era o Text Input Framework (`textinputframework`, `CoreUIComponents`, `CoreMessaging`, `wintypes`, `OLEAUT32`...), que o `ImmDisableIME(-1)` evita: o resmonl com a chamada fica abaixo dos 11,7 MB da janela vazia sem ela.
>
> **Metas revistas na Fase 1 (decisão do usuário: "manter simples; pode subir a meta"):** o PDH tem um custo fixo de **≈ 9 MB de private bytes e 1,6 a 2,9 s** no primeiro `PdhAdd*Counter`, seja qual for o contador (carga do catálogo de contadores). Medido no `resmonl-probe`: private bytes de 10,8 MB e custo médio por amostra de 1,46 ms (máximo de 1,9 ms). A alternativa sem PDH (`IOCTL_DISK_PERFORMANCE` + `D3DKMTQueryStatistics`, sem cabeçalho no MinGW) foi descartada por complexidade e está no backlog.

## 3. Arquitetura

```
┌───────────────────────── resmonl.exe (1 thread) ─────────────────────────┐
│                                                                         │
│  WM_TIMER (intervalo N, SetCoalescableTimer)                            │
│     │                                                                   │
│     ▼                                                                   │
│  sample_all() ──► collectors/                                           │
│     │               cpu.c   GetSystemTimes            (sem PDH)         │
│     │               mem.c   GlobalMemoryStatusEx      (sem PDH)         │
│     │               net.c   GetIfTable2 (iphlpapi)    (sem PDH)         │
│     │               disk.c  IOCTL_DISK_PERFORMANCE   (sem PDH)         │
│     │               pdh.c   1 query PDH: só GPU + VRAM                  │
│     ▼                                                                   │
│  ring buffers (6 × 120 amostras, float) ── memória estática (≈ 3 KB)    │
│     │                                                                   │
│     ▼  (só se a janela estiver visível e não minimizada)                │
│  InvalidateRect ─► WM_PAINT ─► backbuffer GDI ─► Polyline + texto       │
│                                                                         │
│  config.c  GetPrivateProfileString/WritePrivateProfileString (.ini)     │
│  Menu de contexto (botão direito) = UI de configurações                 │
└─────────────────────────────────────────────────────────────────────────┘
```

**Princípios:**
- **Uma thread de UI**: a coleta roda no próprio loop de mensagens. A exceção é uma thread de init que só executa o `pdh_init` (≈ 2 s), avisa com `WM_APP_PDH_READY` e termina.
- **Zero alocação dinâmica depois da inicialização**: buffers estáticos e objetos GDI persistentes criados uma vez. Exceção: o HICON da bandeja, imutável por natureza, é criado e destruído na mesma chamada e só quando a imagem muda; a contagem de handles GDI/USER fica constante (verificada no teste de 24 h).
- **APIs baratas primeiro**: PDH só onde não há alternativa simples (GPU).
- **Não pintar o que ninguém vê**: com a janela minimizada ou ocluída, a coleta continua e a pintura para.

### 3.1 Fontes de dados

| Recurso | Fonte | Valor exibido | Observações |
|---|---|---|---|
| CPU | `GetSystemTimes` (delta idle/kernel/user) | % total | kernel inclui idle, então é preciso descontar |
| Memória | `GlobalMemoryStatusEx` | % em uso + GB usados/total + commit usado/limite | `ullAvailPhys`; commit = `ullTotalPageFile` − `ullAvailPageFile` (o `ullTotalPageFile` é o limite de commit) |
| Disco | `IOCTL_DISK_PERFORMANCE` em cada `\\.\PhysicalDriveN` (aberto com acesso 0, sem admin) | MB/s (soma, gráfico) + % ativo (média de 1 − Δidle/Δquery) | só discos internos: barramento SATA/ATA/NVMe/SAS/SCSI/RAID/UFS/SCM e não removível (fora USB/SD/1394, iSCSI/Fibre, VHD/Spaces/Virtual). Validado contra o PDH: valores idênticos, ≈ 9 µs por amostra |
| Rede | `GetIfTable2`, soma de `InOctets`/`OutOctets` | ↓/↑ em KB/s ou MB/s | por padrão, filtra só `HardwareInterface && OperStatus == Up` para não contar a mesma coisa duas vezes via VPN/Hyper-V/loopback |
| GPU | PDH `\GPU Engine(*)\Utilization Percentage` | % (como o Task Manager) | somar por `engtype_*` e pegar o **máximo** entre os tipos de engine |
| VRAM (opcional, mesma query) | PDH `\GPU Adapter Memory(*)\Dedicated Usage` | GB | somente texto, sem gráfico |

> **Importante:** use `PdhAddEnglishCounterW`, porque os nomes de contadores PDH são localizados e `PdhAddCounterW` quebra no Windows em pt-BR.

## 4. Fases

### Fase 0: Fundação (≈ 0,5 dia)
- [x] Estrutura do repositório: `src/`, `res/`, `build.bat`
- [x] Toolchain: **LLVM-MinGW (clang + lld, UCRT)**, em C11. O MSVC não está instalado; o UCRT faz parte do sistema no Windows 10+, então continua sem DLLs externas
- [x] Flags de release: `-Os -flto -ffunction-sections -fdata-sections -fno-unwind-tables` + link `-s --gc-sections --icf=all`
- [x] Manifest: `PerMonitorV2` DPI-aware, common controls v6, `asInvoker`, UTF-8
- [x] Ícone `.ico` (16/32/48 px) + `VERSIONINFO`
- [x] `git init` + `.gitignore`

**Medido (Fase 0, janela vazia):** `.exe` release com 28 KB (≈ 15 KB são o ícone); private bytes de 1,6 MB; working set de 11,7 MB, dominado por páginas compartilhadas de DLLs do sistema (é a referência do acréscimo de working set; ver §2).

**Entregável:** janela vazia que abre e fecha; `.exe` medido.

### Fase 1: Coletores (≈ 1,5 dia)
- [x] `cpu.c`: `GetSystemTimes`, cálculo por delta
- [x] `mem.c`: `GlobalMemoryStatusEx`
- [x] `net.c`: `GetIfTable2` + filtro de interface física + `FreeMibTable`; tratar o *wrap*/reset dos contadores (NIC reconectada)
- [x] `pdh.c`: uma `PDH_HQUERY` com disco + GPU via `PdhAddEnglishCounterW`; GPU com `PdhGetFormattedCounterArrayW` (as instâncias por processo aparecem e somem). **Atualização (2026-12-03):** o disco saiu do PDH e foi para `disk.c` (IOCTL)
- [x] Interface única: `collect_init()` / `collect_sample(Sample *)` / `collect_shutdown()` (`src/collect/collect.h`)
- [x] Ferramenta de console separada `build.bat probe` → `build
exmon-probe.exe [amostras] [intervalo_ms]` (em vez de um modo `--console`: o app principal fica sem código de diagnóstico)
- [x] Medir o custo de cada coletor (`QueryPerformanceCounter`): cpu ≈ 0,28 ms, mem ≈ 0,01 ms, net ≈ 0,2 ms, pdh ≈ 1 ms
- [ ] Conferir os valores contra o Task Manager (±5 %): **pendente**, fica mais fácil de fazer visualmente na Fase 2

**Entregável:** valores batendo com o Task Manager (±5 %), custo total por amostra ≤ 2 ms (medido: 1,46 ms em média).

### Fase 2: Janela e gráficos (≈ 2 dias)
- [x] Janela compacta (300×420 px lógicos; era 240×330 até 2026-12-03), redimensionável, com mínimo de 160×220
- [x] 5 painéis empilhados: rótulo + valor atual + gráfico de área/linha (120 pontos)
- [x] Backbuffer: `CreateCompatibleBitmap` recriado só quando o tamanho muda; pintura com `Polyline`/`Polygon` + `BitBlt`
- [x] `WM_ERASEBKGND` retornando 1 (sem flicker)
- [x] Escalas: CPU, memória e GPU fixas em 0–100 %; disco e rede com escala automática (máximo do histórico + 10 %, com piso de 1 MB/s e 64 KB/s; sem decaimento suave, para manter simples)
- [x] Rede com duas séries (↓ e ↑) no mesmo painel
- [x] Paleta: tema escuro padrão; cores das séries baseadas nas do Gerenciador de Tarefas do Windows 11: CPU `#2EC9B0` (turquesa; era `#39B8E3`, trocado em 2026-12-04 por ficar perto demais do azul da memória: ΔE2000 15,5 → 35,4, e 7,4 → 23,0 com deuteranopia), memória `#5C9EFA`, disco `#85C022`, rede `#F5628E` (↓) / `#FBB4C9` (↑), GPU `#DE68F2`
- [x] Respeitar o DPI (`WM_DPICHANGED`, fonte via `GetDpiForWindow`); testado só a 100 %
- [x] Suspender a pintura quando minimizada (`IsIconic`); o histórico continua sendo coletado. A detecção de oclusão ficou de fora, por simplicidade
- [x] Arrastar a janela clicando em qualquer ponto (`WM_NCHITTEST` → `HTCAPTION`), útil no modo sem bordas

- [x] Abrir a janela antes do PDH: disco e GPU mostram "…" até o `pdh_init` terminar

**Entregável:** monitor funcional com os 5 gráficos ao vivo.

**Medido (Fase 2, app real, 100 % DPI):** `.exe` de 39 KB; private bytes de 11,6 MB; working set de 23,0 MB (+11,3 MB); CPU de ≈ 0,21 % visível e ≈ 0,16 % minimizado (pintura ≈ 0,5 ms/tick). A resolução do `TotalProcessorTime` é de 15,6 ms; a medição longa fica para a Fase 4.

### Fase 3: Configurações básicas (≈ 1 dia)
- [x] `resmonl.ini`: se já existir um ao lado do `.exe` (mesmo vazio), ele é usado (modo portátil), com fallback para o `%APPDATA%` se a pasta for somente leitura. Senão, usa `%APPDATA%\resmonl\resmonl.ini`: o app nunca cria o `.ini` na pasta do `.exe` (pedido do usuário, 2026-12-03)
- [x] Chaves: `Interval` (500/1000/2000/5000 ms), `TopMost` (0/1), `Opacity` (40–100 %), `X`, `Y`, `W`, `H`, `Borderless` (0/1, padrão 1)
- [x] `UsePdh` (0/1, padrão 0 desde 2026-12-03) + item de menu "Mostrar GPU" (antes "GPU (PDH)"; renomeado em 2026-12-04 porque "PDH" não diz nada ao usuário): com 0, o PDH não é carregado e o card da GPU some (desde 2026-12-04; antes mostrava "desativado"). O tamanho da janela nunca muda: os 4 ou 5 cards dividem a altura disponível (decisão do usuário, 2026-12-04) (o disco continua funcionando via IOCTL). Medido: private bytes de 2,0 MB (contra 11,6 MB) e working set de 13,0 MB. Desligar pelo menu fecha a query, mas o catálogo só sai da memória ao reiniciar (pedido do usuário, 2026-12-03)
- [x] Menu de contexto (botão direito) para alterar tudo, sem diálogo nem resource editor. Ordem por grupos, separados por linhas: janela, dados, integração com o Windows, app e Sair (decisão do usuário, 2026-12-04):
  - ✓ Sempre no topo
  - ✓ Sem bordas
  - Transparência ▸ 100 / 90 / 80 / 70 / 60 %
  - ✓ Mostrar GPU
  - Intervalo ▸ 0,5 s / 1 s / 2 s / 5 s
  - ✓ Ícone na bandeja
  - ✓ Iniciar com o Windows (registro `Run` do usuário; marcado só se apontar para este `.exe` e não estiver desabilitado no Gerenciador de Tarefas; ao marcar, limpa esse "Desabilitado". Não é afetado por "Restaurar padrões")
  - Idioma ▸ Automático / Deutsch / English / Español / Français / Italiano / Português (nomes nativos em ordem alfabética)
  - Restaurar padrões... (com confirmação): volta todas as opções, os limites do alerta e o tamanho da janela ao padrão, mantendo a posição
  - Sobre...: caixa com nome, versão, autor, licença (MIT) e data da compilação (`__DATE__`, em aaaa-mm-dd), nos 6 idiomas (pedido do usuário, 2026-12-04)
  - Sair
- [x] Transparência via `WS_EX_LAYERED` + `SetLayeredWindowAttributes` (o `WS_EX_LAYERED` é removido em 100 %)
- [x] Sem bordas: `WS_POPUP`; as beiradas (6 px lógicos) redimensionam e o resto arrasta; o duplo clique maximiza e restaura (`WS_MAXIMIZEBOX`), limitado à área de trabalho (`WM_GETMINMAXINFO`) para não cobrir a barra de tarefas
- [x] Botão direito: como a área cliente responde `HTCAPTION`, o clique chega como `WM_NCRBUTTONUP` e é tratado ali; na barra de título real, continua abrindo o menu de sistema
- [x] Salvar a posição e o tamanho em `WM_EXITSIZEMOVE` e ao sair, não a cada movimento
- [x] Validar a posição ao iniciar, caso o monitor tenha sido desconectado. Desde 2026-12-04 (`fit_to_monitor`): se menos da metade da largura ou da altura cair na área de trabalho do monitor mais próximo, a janela é trazida para dentro dele (encolhendo se não couber). Antes, o `MonitorFromRect` aceitava 1 px visível: a janela abriu invisível numa sessão remota com um monitor só. O mesmo vale em tempo real, no `WM_DISPLAYCHANGE`

- [x] Alerta de memória (pior dos dois sinais, com histerese de `MemHysteresis` = 5 pontos para não piscar):
  - commit / limite: atenção ≥ `CommitWarn` (80 %), crítico ≥ `CommitCrit` (90 %): risco de faltar memória
  - RAM física em uso: atenção ≥ `RamWarn` (90 %), crítico ≥ `RamCrit` (95 %): risco de lentidão por paginação
  - Valores fora de 1–100 voltam ao padrão; atenção > crítico vira crítico. Em janela estreita, o trecho do commit é omitido

**Entregável:** as preferências persistem entre execuções.

**Testado (Fase 3):** `.ini` criado ao fechar; opções lidas do `.ini` (estilo/topmost/layered conferidos via `GetWindowLongPtr`); clique direito físico → menu → alternância de "Sem bordas"; arraste salva X/Y; posição fora de qualquer monitor → padrão; pasta somente leitura → `%APPDATA%
exmon
exmon.ini`. `.exe` com 44 KB.

### Fase 4: Endurecimento e otimização (≈ 1,5 dia)
- [ ] Teste de 24 h: handles, objetos GDI e working set estáveis
- [ ] Casos de borda: sem GPU ou driver sem contadores (painel mostra "n/d"), PDH indisponível, NIC adicionada ou removida, suspensão e hibernação (descartar o delta da primeira amostra após retomar, via `WM_POWERBROADCAST`)
- [ ] GPU híbrida (iGPU + dGPU): definir a agregação como o máximo entre adaptadores e documentar a escolha
- [ ] Mudança de DPI ou monitor em tempo real
- [x] `ImmDisableIME(-1)` antes de criar a janela (o app não tem campo de texto nem trata teclado): deixa de carregar a cadeia do TSF (31 → 23 DLLs). Medido (média de 3 execuções): working set −4,3 MB (12,4 → 8,1 MB sem PDH; 21,6 → 17,8 MB com PDH) e private bytes −0,5 MB (2,0 → 1,5 MB sem PDH). Custo: `-limm32`, uma DLL que a `user32` já carrega
- [ ] `SetProcessWorkingSetSize(-1,-1)` após a inicialização (opcional, avaliar o efeito real)
- [ ] `SetCoalescableTimer` com tolerância de cerca de 10 % do intervalo
- [ ] Medir e registrar todas as métricas da seção 2 no `README`

**Entregável:** release candidate dentro das metas.

### Fase 5: Release (≈ 0,5 dia)
- [~] `README.md`: uso, configurações, métricas e como compilar (2026-12-03); faltam os prints
- [ ] Versionamento (`VERSIONINFO` no `.rc`)
- [ ] Assinatura de código (opcional) e hash SHA-256 publicado
- [ ] Distribuição: `.exe` portátil único (+ `.zip`)

**Total estimado: ≈ 7 dias de desenvolvimento.**

## 5. Estrutura de diretórios proposta

```
resmonl/
├─ src/
│  ├─ main.c          # WinMain, loop de mensagens, WndProc
│  ├─ render.c/.h     # backbuffer, painéis e gráficos GDI
│  ├─ ring.c/.h       # ring buffers estáticos
│  ├─ config.c/.h     # leitura e escrita do .ini e menu de contexto
│  ├─ lang.c/.h       # textos da interface (pt, en, es, de, fr, it), embutidos
│  └─ collect/
│     ├─ cpu.c  mem.c  net.c  disk.c  pdh.c  collect.c/.h
├─ res/
│  ├─ resmonl.rc  resmonl.ico  resmonl.manifest
├─ build.bat
├─ ROADMAP.md
└─ README.md
```

## 6. Riscos e mitigação

| Risco | Impacto | Mitigação |
|---|---|---|
| PDH: custo fixo de ≈ 9 MB e init de 1,6 a 2,9 s (medido) | RAM e tempo de abertura | metas revistas (§2); na Fase 2, a janela abre antes e o `pdh_init` roda depois (a GPU mostra "…" até ficar pronta) |
| Contador `GPU Engine(*)` caro: centenas de instâncias por processo | CPU | medido: ≈ 0,7 ms dentro do pdh; aceitável com a meta de 2 ms |
| Nomes de contadores PDH localizados (pt-BR) | coletor quebra | `PdhAddEnglishCounterW` |
| Disco sem suporte a `IOCTL_DISK_PERFORMANCE` ou máquina só com discos excluídos pelo filtro | disco "n/d" | `resmonl-probe` lista cada `PhysicalDrive` e diz se entra ou não. Só um NVMe interno foi testado; a exclusão de USB/VHD/Spaces está no código, mas não foi exercitada |
| Dupla contagem de rede (VPN, vSwitch) | valores inflados | filtrar `HardwareInterface` por padrão |
| Driver de GPU sem contadores (VMs, RDP) | GPU "n/d" | degradar de forma graciosa e ocultar o valor |
| Flicker / custo de pintura em DPI alto | CPU e UX | backbuffer único, pintar só o necessário |

## 7. Definição de pronto (v1.0)

- Os 5 gráficos atualizam no intervalo configurado e batem com o Task Manager (±5 %).
- Todas as metas da seção 2 foram atingidas e medidas.
- As configurações persistem; a janela reabre no mesmo lugar, com o mesmo tamanho e as mesmas opções.
- 24 h rodando sem vazamento de handles, GDI ou memória.
- Um único `.exe`, sem instalador e sem dependências externas.

## 8. Backlog (pós-v1)

Itens levantados na entrevista e deixados de fora conscientemente:

- Minimizar para a bandeja (o ícone já existe, decisão 8: o clique nele oculta a janela, mas o botão minimizar continua indo para a barra de tarefas)
- Alertas por limiar (mudança de cor ou piscar) nos outros recursos; o de memória já existe (decisão 6)
- Leituras do pagefile por segundo (hard faults/s, `\Memory\Pages Input/sec`): o sinal direto de paginação atrapalhando. Barato com o PDH ligado (o catálogo já está carregado); sem o PDH, via `NtQuerySystemInformation(SystemPerformanceInformation)` (semi-documentada)
- Log em CSV com rotação
- Escolher quais discos e NICs entram no total
- Métricas por núcleo, por disco, por interface e por GPU
- Top N de processos por recurso
- Modo overlay/HUD sem bordas, preso ao canto
- Temas claro e escuro seguindo o sistema (`AppsUseLightTheme`)
- Build sem CRT (`-nostdlib -nostartfiles`, `wWinMainCRTStartup` próprio, sem `api-ms-win-crt-*`). Ganho estimado: 5 a 10 KB no exe e RAM ≈ 0 (a `gdi32full`, a `combase` e a `pdh` já carregam o `ucrtbase` de qualquer jeito, conferido em 2026-12-03); exige formatar floats à mão (`wsprintfW` não formata). Movido da Fase 4 em 2026-12-03: o exe já tem 44 KB
- GPU sem PDH (`D3DKMTQueryStatistics`, sem cabeçalho no MinGW) para economizar ≈ 9 MB e cerca de 2 s de init. O disco já saiu do PDH (`disk.c`)
- Temperaturas (exige driver ou WMI de fabricante, o que conflita com a leveza)

# Resource Monitor Lite (resmonl)

Monitor de recursos **ultraleve** para Windows: uma janela compacta com 5 gráficos ao vivo (CPU, memória, disco, rede e GPU) e um ícone na bandeja com as barras de CPU, memória e disco. É escrito em C, só com Win32 + GDI, sem frameworks nem DLLs externas: um único `.exe` de cerca de 61 KB, com a interface em português, inglês, espanhol, alemão, francês e italiano embutida.

## O que ele mostra

| Painel | Valor | De onde vem |
|---|---|---|
| **CPU** | % de uso total | `GetSystemTimes` |
| **Memória** | % em uso · GB usados / total · commit / limite de commit | `GlobalMemoryStatusEx` |
| **Disco** | taxa de leitura + escrita · % de tempo ativo (discos internos) | `IOCTL_DISK_PERFORMANCE` |
| **Rede** | recebido (área) e enviado (linha) das interfaces físicas | `GetIfTable2` |
| **GPU** | % de uso (máximo entre engines) · VRAM dedicada | PDH (desligado por padrão) |

Os gráficos guardam as últimas 120 amostras. Todos os valores são totais agregados: não há detalhamento por núcleo, por disco ou por processo.

### Alerta de memória

O painel de memória ganha uma borda colorida quando a máquina se aproxima do limite:

- **Borda amarela (atenção)** e **borda vermelha (crítico)**. No crítico, o trecho do valor que disparou o alerta também fica em vermelho.
- Dois sinais são acompanhados, e vale o pior dos dois:
  - **Commit / limite de commit** (padrão: 80 % e 90 %). É o risco de *faltar* memória: o limite é a RAM somada ao arquivo de paginação.
  - **RAM física em uso** (padrão: 90 % e 95 %). É o risco de *lentidão*, porque o Windows passa a comprimir memória e a paginar para o disco.
- O alerta só apaga quando o valor recua 5 pontos abaixo da linha, para não ficar piscando.

Ter o commit acima da RAM física é normal: os programas reservam mais memória do que usam de fato. O que importa é a distância até o limite.

### Ícone na bandeja

Três barras verticais, como as do Gerenciador de Tarefas: **CPU** (turquesa), **memória** (RAM em uso, azul) e **disco** (% de tempo ativo, verde-limão). A barra da memória fica **amarela** ou **vermelha** junto com o alerta de memória.

- **Clique:** oculta a janela ou a traz de volta.
- **Botão direito:** abre o mesmo menu da janela.
- **Mouse sobre o ícone:** mostra os valores em texto (CPU, memória e commit, disco, rede e, se estiver ligada, a GPU).
- No Windows 11, ícones novos ficam ocultos na seta "^". Para deixá-lo sempre visível, arraste-o para a barra de tarefas ou ative-o em *Configurações > Personalização > Barra de tarefas > Outros ícones da bandeja do sistema*.
- O ícone só é redesenhado quando alguma barra muda de faixa (são 16 faixas a 100 % de DPI). Custa cerca de 0,3 MB de private bytes e pode ser desligado pelo menu.

### Leveza

Valores medidos no Windows 11, com intervalo de 1 s:

| Métrica | Sem GPU (padrão) | Com GPU (PDH) |
|---|---|---|
| Private bytes | ≈ 1,9 MB (≈ 1,6 MB sem o ícone na bandeja) | ≈ 11 MB |
| Working set | ≈ 10,4 MB (≈ 9 MB sem o ícone na bandeja) | ≈ 19 MB |
| CPU | ≈ 0,2 % de um núcleo com a janela visível; menos minimizada | |

O PDH, a API de contadores de desempenho do Windows, custa cerca de 9 MB e 2 s na inicialização. Por isso, o painel da GPU vem desligado.

## Uso

1. Execute o `resmonl.exe`. Não há instalador nem dependências.
2. Para mover a janela, arraste por qualquer ponto. No modo sem bordas, as beiradas redimensionam e o duplo clique maximiza.
3. O **botão direito** abre o menu, em grupos (janela, dados, integração com o Windows, app):
   - **Sempre no topo**
   - **Sem bordas**
   - **Transparência:** de 100 % a 60 %
   - **Mostrar GPU:** liga ou desliga o painel da GPU, que usa o PDH do Windows e custa cerca de 9 MB de memória. Desligado, o card some e os outros cards ficam mais altos; o tamanho da janela não muda. A memória do PDH só é liberada ao reiniciar o app
   - **Intervalo:** 0,5 s, 1 s, 2 s ou 5 s
   - **Ícone na bandeja:** liga ou desliga o ícone com as barras de CPU, memória e disco. Ao desligar, a janela oculta pelo ícone volta a aparecer
   - **Iniciar com o Windows:** abre o resmonl ao entrar no Windows (registro `Run` do usuário, sem precisar de administrador). Se o `.exe` mudar de pasta, marque de novo
   - **Idioma:** automático (segue o idioma do Windows; inglês se ele não for um dos suportados), português, inglês, espanhol, alemão, francês ou italiano. A troca vale na hora
   - **Restaurar padrões...:** volta as opções (inclusive o idioma), os limites do alerta e o tamanho da janela ao padrão, mantendo a posição
   - **Sobre...:** nome, versão, autor, licença e data da compilação
   - **Sair**

### Configurações (`resmonl.ini`)

As opções do menu, a posição e o tamanho da janela são salvos em `resmonl.ini`:

- Se já existir um `resmonl.ini` na pasta do `.exe` (mesmo vazio), ele é usado. É o **modo portátil**: crie um arquivo vazio com esse nome ao lado do `.exe` para ativá-lo.
- Senão, o app usa `%APPDATA%\resmonl\resmonl.ini`.

Os limites do alerta de memória só podem ser ajustados editando o arquivo. Edite com o resmonl fechado, porque ele regrava o `.ini` ao sair.

| Chave | Padrão | Descrição |
|---|---|---|
| `Interval` | `1000` | Intervalo entre amostras, em ms: 500, 1000, 2000 ou 5000 |
| `TopMost` | `0` | Sempre no topo (0/1) |
| `Opacity` | `100` | Opacidade, de 40 a 100 (%) |
| `Borderless` | `1` | Janela sem bordas (0/1) |
| `UsePdh` | `0` | Painel da GPU via PDH (0/1) |
| `Tray` | `1` | Ícone na bandeja (0/1) |
| `Language` | `auto` | Idioma da interface: `auto` (segue o Windows), `pt`, `en`, `es`, `de`, `fr` ou `it` |
| `CommitWarn` / `CommitCrit` | `80` / `90` | Alerta de commit, em % do limite de commit |
| `RamWarn` / `RamCrit` | `90` / `95` | Alerta de RAM física em uso, em % |
| `MemHysteresis` | `5` | Quantos pontos o valor precisa recuar para o alerta apagar (0 a 20) |
| `X`, `Y`, `W`, `H` | — | Posição e tamanho da janela, em pixels |

Valores fora da faixa voltam ao padrão.

### Requisitos

- Windows 10 1809 ou mais recente, ou Windows 11, em 64 bits.

## Como compilar

### Ferramentas necessárias

| Ferramenta | Para quê | Link |
|---|---|---|
| **LLVM-MinGW (variante UCRT)** | Compilador `clang`, linker `lld` e `windres` (compila o ícone e o manifesto) | <https://github.com/mstorsjo/llvm-mingw> |
| Git (opcional) | Clonar o repositório | <https://git-scm.com/download/win> |

Não é preciso ter o Visual Studio nem o Windows SDK: o LLVM-MinGW já traz os cabeçalhos e as bibliotecas do Win32.

### Instalação do LLVM-MinGW

**Opção 1: winget (recomendada)**

```powershell
winget install MartinStorsjo.LLVM-MinGW.UCRT
```

O winget coloca a pasta `bin` do pacote no `PATH`. Depois, abra um **novo** terminal para que o `PATH` seja recarregado.

**Opção 2: manual**

1. Na página de [releases](https://github.com/mstorsjo/llvm-mingw/releases), baixe o arquivo `llvm-mingw-<versão>-ucrt-x86_64.zip`.
2. Extraia, por exemplo, em `C:\llvm-mingw`.
3. Adicione `C:\llvm-mingw\bin` ao `PATH` do usuário (Configurações → Sistema → Sobre → Configurações avançadas do sistema → Variáveis de Ambiente).
4. Abra um novo terminal.

**Para conferir a instalação:**

```powershell
clang --version
windres --version
```

### Compilação

Na pasta do projeto, pelo Prompt de Comando ou pelo PowerShell:

```bat
build.bat            :: release (padrão): build\resmonl.exe, otimizado para tamanho
build.bat debug      :: debug: build\resmonl.exe sem otimização + build\resmonl.pdb
build.bat probe      :: ferramenta de console: build\resmonl-probe.exe
```

Pelo PowerShell, fora da pasta do projeto, use o caminho completo, por exemplo `cmd /c C:\caminho\resmonl\build.bat`.

O `resmonl-probe.exe` é uma ferramenta de diagnóstico. Ele imprime as amostras no console, o custo de cada coletor em microssegundos e a memória usada. Também lista os discos físicos e diz quais entram no total:

```bat
build\resmonl-probe.exe [amostras] [intervalo_ms] [nopdh]
```

### Para conferir o resultado

O `.exe` só deve depender de DLLs do sistema e do UCRT (`api-ms-win-crt-*`, que faz parte do Windows 10 e 11):

```powershell
llvm-objdump -p build\resmonl.exe | Select-String "DLL Name"
```

## Estrutura do código

```
build.bat            script de build (release, debug, probe)
res/                 ícone, manifesto (DPI per-monitor v2) e .rc
src/main.c           janela, menu, timer e configurações aplicadas
src/render.c         desenho dos painéis com GDI (backbuffer, sem alocação por quadro)
src/config.c         leitura e gravação do resmonl.ini
src/autostart.c      iniciar com o Windows (registro Run do usuário)
src/tray.c           ícone na bandeja (barras de CPU, memória e disco)
src/lang.c           textos da interface em 6 idiomas (embutidos)
src/ring.h           buffers circulares das séries (memória estática)
src/collect/         coletores: cpu, mem, disk, net e pdh (GPU)
src/probe.c          ferramenta de console resmonl-probe
ROADMAP.md           escopo, decisões, metas de leveza e fases
```

## Licença

[MIT](LICENSE) © 2026 Edison Henrique Andreassy

/* Tabelas de texto (pt-BR e en). Para um idioma novo: uma coluna em STR,
 * um valor no enum de lang.h e o nome nativo em LANG_NAMES (main.c). */
#include <windows.h>
#include "lang.h"

enum { L_PT, L_EN, L_COUNT };

static const wchar_t *const STR[S_COUNT][L_COUNT] = {
    [S_MEMORY]          = { L"Memória", L"Memory" },
    [S_DISK]            = { L"Disco", L"Disk" },
    [S_NETWORK]         = { L"Rede", L"Network" },
    [S_NA]              = { L"n/d", L"n/a" },
    [S_TIP_FMT]         = { L"CPU %.0f%%\nMemória %.0f%%  ·  commit %.0f%%\nDisco %ls\nRede ↓ %ls  ↑ %ls%ls",
                            L"CPU %.0f%%\nMemory %.0f%%  ·  commit %.0f%%\nDisk %ls\nNetwork ↓ %ls  ↑ %ls%ls" },
    [S_INTERVAL_HALF]   = { L"0,5 s", L"0.5 s" },
    [S_MENU_INTERVAL]   = { L"Intervalo", L"Interval" },
    [S_MENU_OPACITY]    = { L"Transparência", L"Opacity" },
    [S_MENU_TOPMOST]    = { L"Sempre no topo", L"Always on top" },
    [S_MENU_BORDERLESS] = { L"Sem bordas", L"Borderless" },
    [S_MENU_TRAY]       = { L"Ícone na bandeja", L"Tray icon" },
    [S_MENU_AUTOSTART]  = { L"Iniciar com o Windows", L"Start with Windows" },
    [S_MENU_LANGUAGE]   = { L"Idioma", L"Language" },
    [S_MENU_LANG_AUTO]  = { L"Automático (Windows)", L"Automatic (Windows)" },
    [S_MENU_RESET]      = { L"Restaurar padrões...", L"Restore defaults..." },
    [S_MENU_EXIT]       = { L"Sair", L"Exit" },
    [S_RESET_CONFIRM]   = { L"Restaurar as configurações padrão?\n\n"
                            L"Intervalo, transparência, sempre no topo, bordas, GPU, bandeja, idioma, "
                            L"limites do alerta de memória e tamanho da janela.",
                            L"Restore the default settings?\n\n"
                            L"Interval, opacity, always on top, borders, GPU, tray icon, language, "
                            L"memory alert limits and window size." },
};

static int cur = L_EN;

void lang_set(int setting)
{
    if (setting == UI_LANG_PT)
        cur = L_PT;
    else if (setting == UI_LANG_EN)
        cur = L_EN;
    else
        cur = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_PORTUGUESE ? L_PT : L_EN;
}

const wchar_t *tr(StrId id)
{
    return STR[id][cur];
}

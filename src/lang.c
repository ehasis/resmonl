/* Tabelas de texto, uma por idioma, indexadas por StrId. Para um idioma novo:
 * um valor no enum de lang.h, uma tabela aqui (com todos os StrId), uma linha
 * em TABLES, o LANGID em lang_set e o nome nativo em LANG_NAMES e LANG_MENU_ORDER (main.c). */
#include <windows.h>
#include "lang.h"

static const wchar_t *const PT[S_COUNT] = {
    [S_MEMORY]          = L"Memória",
    [S_MEMORY_SHORT]    = L"Mem",
    [S_DISK]            = L"Disco",
    [S_NETWORK]         = L"Rede",
    [S_NA]              = L"n/d",
    [S_TIP_FMT]         = L"CPU %.0f%%\nMemória %.0f%%  ·  commit %.0f%%\nDisco %ls\nRede ↓ %ls  ↑ %ls%ls",
    [S_INTERVAL_HALF]   = L"0,5 s",
    [S_MENU_INTERVAL]   = L"Intervalo",
    [S_MENU_OPACITY]    = L"Transparência",
    [S_MENU_TOPMOST]    = L"Sempre no topo",
    [S_MENU_BORDERLESS] = L"Sem bordas",
    [S_MENU_COMPACT]    = L"Modo compacto",
    [S_MENU_SHOW]       = L"Exibir",
    [S_MENU_TRAY]       = L"Ícone na bandeja",
    [S_MENU_AUTOSTART]  = L"Iniciar com o Windows",
    [S_MENU_LANGUAGE]   = L"Idioma",
    [S_MENU_LANG_AUTO]  = L"Automático (Windows)",
    [S_MENU_RESET]      = L"Restaurar padrões...",
    [S_MENU_EXIT]       = L"Sair",
    [S_RESET_CONFIRM]   = L"Restaurar as configurações padrão?\n\n"
                          L"Intervalo, transparência, sempre no topo, bordas, GPU, bandeja, idioma, "
                          L"limites do alerta de memória e tamanho da janela.",
    [S_MENU_ABOUT]      = L"Sobre...",
    [S_ABOUT_FMT]       = L"%ls %hs\n\nAutor: %ls\nLicença: %ls\nCompilado em: %ls",
};

static const wchar_t *const EN[S_COUNT] = {
    [S_MEMORY]          = L"Memory",
    [S_MEMORY_SHORT]    = L"Mem",
    [S_DISK]            = L"Disk",
    [S_NETWORK]         = L"Network",
    [S_NA]              = L"n/a",
    [S_TIP_FMT]         = L"CPU %.0f%%\nMemory %.0f%%  ·  commit %.0f%%\nDisk %ls\nNetwork ↓ %ls  ↑ %ls%ls",
    [S_INTERVAL_HALF]   = L"0.5 s",
    [S_MENU_INTERVAL]   = L"Interval",
    [S_MENU_OPACITY]    = L"Opacity",
    [S_MENU_TOPMOST]    = L"Always on top",
    [S_MENU_BORDERLESS] = L"Borderless",
    [S_MENU_COMPACT]    = L"Compact mode",
    [S_MENU_SHOW]       = L"Show",
    [S_MENU_TRAY]       = L"Tray icon",
    [S_MENU_AUTOSTART]  = L"Start with Windows",
    [S_MENU_LANGUAGE]   = L"Language",
    [S_MENU_LANG_AUTO]  = L"Automatic (Windows)",
    [S_MENU_RESET]      = L"Restore defaults...",
    [S_MENU_EXIT]       = L"Exit",
    [S_RESET_CONFIRM]   = L"Restore the default settings?\n\n"
                          L"Interval, opacity, always on top, borders, GPU, tray icon, language, "
                          L"memory alert limits and window size.",
    [S_MENU_ABOUT]      = L"About...",
    [S_ABOUT_FMT]       = L"%ls %hs\n\nAuthor: %ls\nLicense: %ls\nBuilt on: %ls",
};

static const wchar_t *const ES[S_COUNT] = {
    [S_MEMORY]          = L"Memoria",
    [S_MEMORY_SHORT]    = L"Mem",
    [S_DISK]            = L"Disco",
    [S_NETWORK]         = L"Red",
    [S_NA]              = L"n/d",
    [S_TIP_FMT]         = L"CPU %.0f%%\nMemoria %.0f%%  ·  commit %.0f%%\nDisco %ls\nRed ↓ %ls  ↑ %ls%ls",
    [S_INTERVAL_HALF]   = L"0,5 s",
    [S_MENU_INTERVAL]   = L"Intervalo",
    [S_MENU_OPACITY]    = L"Transparencia",
    [S_MENU_TOPMOST]    = L"Siempre visible",
    [S_MENU_BORDERLESS] = L"Sin bordes",
    [S_MENU_COMPACT]    = L"Modo compacto",
    [S_MENU_SHOW]       = L"Mostrar",
    [S_MENU_TRAY]       = L"Icono en la bandeja",
    [S_MENU_AUTOSTART]  = L"Iniciar con Windows",
    [S_MENU_LANGUAGE]   = L"Idioma",
    [S_MENU_LANG_AUTO]  = L"Automático (Windows)",
    [S_MENU_RESET]      = L"Restaurar valores predeterminados...",
    [S_MENU_EXIT]       = L"Salir",
    [S_RESET_CONFIRM]   = L"¿Restaurar la configuración predeterminada?\n\n"
                          L"Intervalo, transparencia, siempre visible, bordes, GPU, icono en la bandeja, "
                          L"idioma, límites de la alerta de memoria y tamaño de la ventana.",
    [S_MENU_ABOUT]      = L"Acerca de...",
    [S_ABOUT_FMT]       = L"%ls %hs\n\nAutor: %ls\nLicencia: %ls\nCompilado el: %ls",
};

static const wchar_t *const DE[S_COUNT] = {
    [S_MEMORY]          = L"Speicher",
    [S_MEMORY_SHORT]    = L"Speicher",
    [S_DISK]            = L"Datenträger",
    [S_NETWORK]         = L"Netzwerk",
    [S_NA]              = L"k. A.",
    [S_TIP_FMT]         = L"CPU %.0f%%\nSpeicher %.0f%%  ·  Commit %.0f%%\nDatenträger %ls\nNetzwerk ↓ %ls  ↑ %ls%ls",
    [S_INTERVAL_HALF]   = L"0,5 s",
    [S_MENU_INTERVAL]   = L"Intervall",
    [S_MENU_OPACITY]    = L"Transparenz",
    [S_MENU_TOPMOST]    = L"Immer im Vordergrund",
    [S_MENU_BORDERLESS] = L"Ohne Rahmen",
    [S_MENU_COMPACT]    = L"Kompaktmodus",
    [S_MENU_SHOW]       = L"Anzeigen",
    [S_MENU_TRAY]       = L"Symbol im Infobereich",
    [S_MENU_AUTOSTART]  = L"Mit Windows starten",
    [S_MENU_LANGUAGE]   = L"Sprache",
    [S_MENU_LANG_AUTO]  = L"Automatisch (Windows)",
    [S_MENU_RESET]      = L"Standardwerte wiederherstellen...",
    [S_MENU_EXIT]       = L"Beenden",
    [S_RESET_CONFIRM]   = L"Standardeinstellungen wiederherstellen?\n\n"
                          L"Intervall, Transparenz, immer im Vordergrund, Rahmen, GPU, Infobereichssymbol, "
                          L"Sprache, Grenzwerte der Speicherwarnung und Fenstergröße.",
    [S_MENU_ABOUT]      = L"Info...",
    [S_ABOUT_FMT]       = L"%ls %hs\n\nAutor: %ls\nLizenz: %ls\nErstellt am: %ls",
};

static const wchar_t *const FR[S_COUNT] = {
    [S_MEMORY]          = L"Mémoire",
    [S_MEMORY_SHORT]    = L"Mém",
    [S_DISK]            = L"Disque",
    [S_NETWORK]         = L"Réseau",
    [S_NA]              = L"n/d",
    [S_TIP_FMT]         = L"CPU %.0f%%\nMémoire %.0f%%  ·  commit %.0f%%\nDisque %ls\nRéseau ↓ %ls  ↑ %ls%ls",
    [S_INTERVAL_HALF]   = L"0,5 s",
    [S_MENU_INTERVAL]   = L"Intervalle",
    [S_MENU_OPACITY]    = L"Transparence",
    [S_MENU_TOPMOST]    = L"Toujours au premier plan",
    [S_MENU_BORDERLESS] = L"Sans bordure",
    [S_MENU_COMPACT]    = L"Mode compact",
    [S_MENU_SHOW]       = L"Afficher",
    [S_MENU_TRAY]       = L"Icône dans la zone de notification",
    [S_MENU_AUTOSTART]  = L"Démarrer avec Windows",
    [S_MENU_LANGUAGE]   = L"Langue",
    [S_MENU_LANG_AUTO]  = L"Automatique (Windows)",
    [S_MENU_RESET]      = L"Rétablir les valeurs par défaut...",
    [S_MENU_EXIT]       = L"Quitter",
    [S_RESET_CONFIRM]   = L"Rétablir les paramètres par défaut ?\n\n"
                          L"Intervalle, transparence, toujours au premier plan, bordures, GPU, "
                          L"icône de notification, langue, seuils de l'alerte mémoire et taille de la fenêtre.",
    [S_MENU_ABOUT]      = L"À propos...",
    [S_ABOUT_FMT]       = L"%ls %hs\n\nAuteur : %ls\nLicence : %ls\nCompilé le : %ls",
};

static const wchar_t *const IT[S_COUNT] = {
    [S_MEMORY]          = L"Memoria",
    [S_MEMORY_SHORT]    = L"Mem",
    [S_DISK]            = L"Disco",
    [S_NETWORK]         = L"Rete",
    [S_NA]              = L"n/d",
    [S_TIP_FMT]         = L"CPU %.0f%%\nMemoria %.0f%%  ·  commit %.0f%%\nDisco %ls\nRete ↓ %ls  ↑ %ls%ls",
    [S_INTERVAL_HALF]   = L"0,5 s",
    [S_MENU_INTERVAL]   = L"Intervallo",
    [S_MENU_OPACITY]    = L"Trasparenza",
    [S_MENU_TOPMOST]    = L"Sempre in primo piano",
    [S_MENU_BORDERLESS] = L"Senza bordi",
    [S_MENU_COMPACT]    = L"Modalità compatta",
    [S_MENU_SHOW]       = L"Mostra",
    [S_MENU_TRAY]       = L"Icona nell'area di notifica",
    [S_MENU_AUTOSTART]  = L"Avvia con Windows",
    [S_MENU_LANGUAGE]   = L"Lingua",
    [S_MENU_LANG_AUTO]  = L"Automatica (Windows)",
    [S_MENU_RESET]      = L"Ripristina impostazioni predefinite...",
    [S_MENU_EXIT]       = L"Esci",
    [S_RESET_CONFIRM]   = L"Ripristinare le impostazioni predefinite?\n\n"
                          L"Intervallo, trasparenza, sempre in primo piano, bordi, GPU, icona di notifica, "
                          L"lingua, soglie dell'avviso di memoria e dimensione della finestra.",
    [S_MENU_ABOUT]      = L"Informazioni...",
    [S_ABOUT_FMT]       = L"%ls %hs\n\nAutore: %ls\nLicenza: %ls\nCompilato il: %ls",
};

/* Indexado por UI_LANG_* (a posição 0, auto, nunca é a atual). */
static const wchar_t *const *const TABLES[UI_LANG_COUNT] = {
    [UI_LANG_PT] = PT, [UI_LANG_EN] = EN, [UI_LANG_ES] = ES,
    [UI_LANG_DE] = DE, [UI_LANG_FR] = FR, [UI_LANG_IT] = IT,
};

static int cur = UI_LANG_EN;

void lang_set(int setting)
{
    if (setting > UI_LANG_AUTO && setting < UI_LANG_COUNT) {
        cur = setting;
        return;
    }
    switch (PRIMARYLANGID(GetUserDefaultUILanguage())) {
    case LANG_PORTUGUESE: cur = UI_LANG_PT; break;
    case LANG_SPANISH:    cur = UI_LANG_ES; break;
    case LANG_GERMAN:     cur = UI_LANG_DE; break;
    case LANG_FRENCH:     cur = UI_LANG_FR; break;
    case LANG_ITALIAN:    cur = UI_LANG_IT; break;
    default:              cur = UI_LANG_EN; break;
    }
}

/* Código no .ini, indexado por UI_LANG_*. */
static const wchar_t *const CODES[UI_LANG_COUNT] = {
    [UI_LANG_AUTO] = L"auto", [UI_LANG_PT] = L"pt", [UI_LANG_EN] = L"en", [UI_LANG_ES] = L"es",
    [UI_LANG_DE] = L"de", [UI_LANG_FR] = L"fr", [UI_LANG_IT] = L"it",
};

const wchar_t *lang_code(int setting)
{
    return setting >= 0 && setting < UI_LANG_COUNT ? CODES[setting] : CODES[UI_LANG_AUTO];
}

int lang_from_code(const wchar_t *c)
{
    for (int i = 0; i < UI_LANG_COUNT; i++)
        if (!lstrcmpiW(c, CODES[i]))
            return i;
    return UI_LANG_AUTO;
}

/* Texto que faltar num idioma cai para o inglês. */
const wchar_t *tr(StrId id)
{
    const wchar_t *s = TABLES[cur][id];
    return s ? s : EN[id];
}

/* Textos da interface em vários idiomas, embutidos no .exe (sem arquivo externo).
 * Idioma: automático (idioma da interface do Windows, se for um dos suportados;
 * senão, inglês) ou escolhido no menu; salvo como Language no .ini
 * (0 = auto, 1 = pt, 2 = en, 3 = es, 4 = de, 5 = fr, 6 = it). */
#ifndef RESMONL_LANG_H
#define RESMONL_LANG_H

#include <wchar.h>

/* Valores de Config.lang: a ordem é a do .ini e do submenu, não mude. */
enum { UI_LANG_AUTO, UI_LANG_PT, UI_LANG_EN, UI_LANG_ES, UI_LANG_DE, UI_LANG_FR, UI_LANG_IT,
       UI_LANG_COUNT };

typedef enum {
    S_MEMORY,         /* títulos dos painéis (CPU e GPU não mudam) */
    S_DISK,
    S_NETWORK,
    S_NA,             /* valor indisponível */
    S_TIP_FMT,        /* dica do ícone: cpu, mem, commit, disco, rx, tx, gpu */
    S_INTERVAL_HALF,  /* "0,5 s" / "0.5 s" */
    S_MENU_INTERVAL,
    S_MENU_OPACITY,
    S_MENU_TOPMOST,
    S_MENU_BORDERLESS,
    S_MENU_GPU,
    S_MENU_TRAY,
    S_MENU_AUTOSTART,
    S_MENU_LANGUAGE,
    S_MENU_LANG_AUTO,
    S_MENU_RESET,
    S_MENU_EXIT,
    S_RESET_CONFIRM,
    S_COUNT
} StrId;

void           lang_set(int setting);  /* um UI_LANG_* (fora da faixa = auto) */
const wchar_t *tr(StrId id);

#endif

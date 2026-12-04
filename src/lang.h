/* Textos da interface em vários idiomas, embutidos no .exe (sem arquivo externo).
 * Idioma: automático (idioma da interface do Windows: português → pt, o resto → en)
 * ou escolhido no menu; salvo como Language no .ini (0 = auto, 1 = pt, 2 = en). */
#ifndef RESMONL_LANG_H
#define RESMONL_LANG_H

#include <wchar.h>

enum { UI_LANG_AUTO, UI_LANG_PT, UI_LANG_EN, UI_LANG_COUNT };  /* valores de Config.lang */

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
    S_MENU_TRAY,
    S_MENU_AUTOSTART,
    S_MENU_LANGUAGE,
    S_MENU_LANG_AUTO,
    S_MENU_RESET,
    S_MENU_EXIT,
    S_RESET_CONFIRM,
    S_COUNT
} StrId;

void           lang_set(int setting);  /* UI_LANG_AUTO, UI_LANG_PT ou UI_LANG_EN */
const wchar_t *tr(StrId id);

#endif

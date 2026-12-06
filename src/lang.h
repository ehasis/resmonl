/* Textos da interface em vários idiomas, embutidos no .exe (sem arquivo externo).
 * Idioma: automático (idioma da interface do Windows, se for um dos suportados;
 * senão, inglês) ou escolhido no menu; salvo como Language no .ini, pelo código
 * do idioma: auto, pt, en, es, de, fr ou it. */
#ifndef RESMONL_LANG_H
#define RESMONL_LANG_H

#include <wchar.h>

/* Valores de Config.lang (o .ini guarda o código, ver lang_code). */
enum { UI_LANG_AUTO, UI_LANG_PT, UI_LANG_EN, UI_LANG_ES, UI_LANG_DE, UI_LANG_FR, UI_LANG_IT,
       UI_LANG_COUNT };

typedef enum {
    S_MEMORY,         /* nomes dos indicadores no menu Exibir (CPU e GPU não mudam) */
    S_MEMORY_SHORT,   /* título curto da memória nos cards ("Mem"); disco e rede usam o mesmo do menu */
    S_DISK,
    S_NETWORK,
    S_NA,             /* valor indisponível */
    S_TIP_FMT,        /* dica do ícone: cpu, mem, commit, disco, rx, tx, gpu */
    S_INTERVAL_HALF,  /* "0,5 s" / "0.5 s" */
    S_MENU_INTERVAL,
    S_MENU_OPACITY,
    S_MENU_TOPMOST,
    S_MENU_BORDERLESS,
    S_MENU_COMPACT,
    S_MENU_SHOW,      /* submenu Exibir: CPU, memória, disco, rede, GPU */
    S_MENU_TRAY,
    S_MENU_AUTOSTART,
    S_MENU_LANGUAGE,
    S_MENU_LANG_AUTO,
    S_MENU_RESET,
    S_MENU_EXIT,
    S_RESET_CONFIRM,
    S_MENU_ABOUT,
    S_ABOUT_FMT,      /* nome, versão (%hs), autor, licença, data da compilação */
    S_COUNT
} StrId;

void           lang_set(int setting);  /* um UI_LANG_* (fora da faixa = auto) */
const wchar_t *tr(StrId id);
const wchar_t *lang_code(int setting);          /* UI_LANG_* → L"pt"... (fora da faixa = L"auto") */
int            lang_from_code(const wchar_t *c); /* L"pt"... → UI_LANG_* (desconhecido = auto) */

#endif

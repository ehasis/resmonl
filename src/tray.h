/* Ícone na bandeja: três barras verticais (CPU, memória e disco, da esquerda para a direita). */
#ifndef RESMONL_TRAY_H
#define RESMONL_TRAY_H

#include <windows.h>

/* Adiciona o ícone (ou o adiciona de novo, depois de um TaskbarCreated): recria
 * o bitmap no tamanho atual do ícone pequeno. callback_msg chega na janela com
 * NOTIFYICON_VERSION_4 (LOWORD(lParam) = evento; wParam = x/y na tela). */
void tray_init(HWND hwnd, UINT callback_msg);
void tray_free(void);   /* remove o ícone e libera o bitmap; pode ser chamada sem init */

enum { TRAY_CPU, TRAY_MEM, TRAY_DISK, TRAY_BARS };

/* Barras em % (0..100), indexadas por TRAY_*; mem_level: 0 normal, 1 atenção,
 * 2 crítico (cor da barra da memória). Só fala com o Explorer quando a imagem muda. */
void tray_update(const float pct[TRAY_BARS], int mem_level);
void tray_tip(const wchar_t *tip);  /* só fala com o Explorer quando o texto muda */

#endif

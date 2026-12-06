/* Desenho dos 5 painéis (GDI). */
#ifndef RESMONL_RENDER_H
#define RESMONL_RENDER_H

#include <windows.h>
#include "ring.h"
#include "collect/collect.h"
#include "config.h"

typedef struct {
    Ring     cpu, mem, disk, rx, tx, gpu;
    Ring     disk_act;   /* % de tempo ativo do disco (linha do modo compacto) */
    Sample   last;
    int      pdh_ready;  /* 0 = PDH ainda iniciando (GPU mostra "…") */
    int      pdh_off;    /* 1 = PDH desativado na configuração (GPU mostra "desativado") */
    unsigned avail;      /* SAMPLE_HAS_* retornado por pdh_init */
    int      ram_level;     /* alerta da memória: 0 normal, 1 atenção, 2 crítico */
    int      commit_level;
    int      compact;    /* 1 = modo compacto: um card só, com as linhas sobrepostas */
    int      show;       /* SHOW_* (config.h): indicadores visíveis, além da GPU */
} Model;

/* Cores compartilhadas com o ícone da bandeja (tray.c). */
#define COL_CPU   RGB(0x2e, 0xc9, 0xb0)  /* turquesa (distinto do azul da memória) */
#define COL_MEM   RGB(0x5c, 0x9e, 0xfa)  /* azul */
#define COL_DISK  RGB(0x85, 0xc0, 0x22)  /* verde-limão */
#define COL_BG    RGB(0x1e, 0x1f, 0x24)
#define COL_WARN  RGB(0xf2, 0xc0, 0x3c)  /* alerta de memória: atenção (amarelo) */
#define COL_CRIT  RGB(0xf0, 0x4a, 0x4a)  /* alerta de memória: crítico (vermelho) */

#define PANEL_PAD 6  /* margem entre painéis e nas bordas, em px lógicos */

/* Painéis visíveis (menu Exibir; a GPU some sem o PDH): os outros dividem a
 * altura da janela, que não muda. */
static inline int render_panels(const Model *m)
{
    return !!(m->show & SHOW_CPU) + !!(m->show & SHOW_MEM) + !!(m->show & SHOW_DISK) +
           !!(m->show & SHOW_NET) + !m->pdh_off;
}

void render_init(UINT dpi);   /* (re)cria fontes, canetas e pincéis para o DPI */
void render_free(void);
void render_paint(HDC dc, const RECT *rc, const Model *m);
void render_fmt_rate(float bps, wchar_t *out, int n);  /* "1.2 MB/s" */

#endif

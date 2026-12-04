/* Desenho dos 5 painéis (GDI). */
#ifndef REXMON_RENDER_H
#define REXMON_RENDER_H

#include <windows.h>
#include "ring.h"
#include "collect/collect.h"

typedef struct {
    Ring     cpu, mem, disk, rx, tx, gpu;
    Sample   last;
    int      pdh_ready;  /* 0 = PDH ainda iniciando (GPU mostra "…") */
    int      pdh_off;    /* 1 = PDH desativado na configuração (GPU mostra "desativado") */
    unsigned avail;      /* SAMPLE_HAS_* retornado por pdh_init */
    int      ram_level;     /* alerta da memória: 0 normal, 1 atenção, 2 crítico */
    int      commit_level;
} Model;

#define PANEL_PAD 6  /* margem entre painéis e nas bordas, em px lógicos */

/* Painéis visíveis: sem o PDH (GPU desativada), o card da GPU some e os outros
 * dividem a altura da janela, que não muda. */
static inline int render_panels(const Model *m) { return m->pdh_off ? 4 : 5; }

void render_init(UINT dpi);   /* (re)cria fontes, canetas e pincéis para o DPI */
void render_free(void);
void render_paint(HDC dc, const RECT *rc, const Model *m);

#endif

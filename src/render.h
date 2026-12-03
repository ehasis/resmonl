/* Desenho dos 5 painéis (GDI). */
#ifndef REXMON_RENDER_H
#define REXMON_RENDER_H

#include <windows.h>
#include "ring.h"
#include "collect/collect.h"

typedef struct {
    Ring     cpu, mem, disk, rx, tx, gpu;
    Sample   last;
    int      pdh_ready;  /* 0 = PDH ainda iniciando (disco/GPU mostram "…") */
    int      pdh_off;    /* 1 = PDH desativado na configuração (disco/GPU mostram "desativado") */
    unsigned avail;      /* SAMPLE_HAS_* retornado por pdh_init */
} Model;

void render_init(UINT dpi);   /* (re)cria fontes, canetas e pincéis para o DPI */
void render_free(void);
void render_paint(HDC dc, const RECT *rc, const Model *m);

#endif

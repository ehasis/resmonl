/* Desenho dos 5 painéis com GDI. Fontes, canetas e pincéis são criados uma vez
 * (e recriados só quando o DPI muda); render_paint não aloca. */
#include <stdio.h>
#include "render.h"

enum { C_CPU, C_MEM, C_DISK, C_RX, C_TX, C_GPU, C_COUNT };

/* Cores das séries: paleta do Gerenciador de Tarefas do Windows 11 (tema escuro). */
static const COLORREF SERIES[C_COUNT] = {
    RGB(0x39, 0xb8, 0xe3),  /* CPU    ciano         */
    RGB(0x5c, 0x9e, 0xfa),  /* MEM    azul          */
    RGB(0x85, 0xc0, 0x22),  /* DISCO  verde-limão   */
    RGB(0xf5, 0x62, 0x8e),  /* REDE ↓ rosa          */
    RGB(0xfb, 0xb4, 0xc9),  /* REDE ↑ rosa claro    */
    RGB(0xde, 0x68, 0xf2),  /* GPU    magenta       */
};
#define COL_BG    RGB(0x1e, 0x1f, 0x24)
#define COL_PANEL RGB(0x26, 0x27, 0x2d)
#define COL_GRID  RGB(0x34, 0x35, 0x3c)
#define COL_TEXT  RGB(0xe0, 0xe0, 0xe4)
#define COL_DIM   RGB(0x8a, 0x8b, 0x94)

#define DISK_FLOOR (1024.0f * 1024.0f)  /* escala mínima: 1 MB/s  */
#define NET_FLOOR  (64.0f * 1024.0f)    /* escala mínima: 64 KB/s */

static UINT   g_dpi = 96;
static HFONT  font_label, font_value;
static HPEN   pen_series[C_COUNT], pen_grid;
static HBRUSH br_fill[C_COUNT], br_bg, br_panel;
static POINT  pts[RING_N + 2];

static int S(int px) { return MulDiv(px, (int)g_dpi, 96); }

static COLORREF blend(COLORREF a, COLORREF b, int pct_a)
{
    int pb = 100 - pct_a;
    return RGB((GetRValue(a) * pct_a + GetRValue(b) * pb) / 100,
               (GetGValue(a) * pct_a + GetGValue(b) * pb) / 100,
               (GetBValue(a) * pct_a + GetBValue(b) * pb) / 100);
}

static HFONT make_font(int pt, int weight)
{
    return CreateFontW(-MulDiv(pt, (int)g_dpi, 72), 0, 0, 0, weight, 0, 0, 0,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
}

void render_free(void)
{
    if (font_label) DeleteObject(font_label);
    if (font_value) DeleteObject(font_value);
    if (pen_grid)   DeleteObject(pen_grid);
    if (br_bg)      DeleteObject(br_bg);
    if (br_panel)   DeleteObject(br_panel);
    for (int i = 0; i < C_COUNT; i++) {
        if (pen_series[i]) DeleteObject(pen_series[i]);
        if (br_fill[i])    DeleteObject(br_fill[i]);
        pen_series[i] = NULL;
        br_fill[i] = NULL;
    }
    font_label = font_value = NULL;
    pen_grid = NULL;
    br_bg = br_panel = NULL;
}

void render_init(UINT dpi)
{
    render_free();
    g_dpi = dpi ? dpi : 96;
    font_label = make_font(9, FW_SEMIBOLD);
    font_value = make_font(9, FW_NORMAL);
    int lw = S(1) < 1 ? 1 : S(1);
    pen_grid = CreatePen(PS_SOLID, 1, COL_GRID);
    br_bg    = CreateSolidBrush(COL_BG);
    br_panel = CreateSolidBrush(COL_PANEL);
    for (int i = 0; i < C_COUNT; i++) {
        pen_series[i] = CreatePen(PS_SOLID, lw, SERIES[i]);
        br_fill[i]    = CreateSolidBrush(blend(SERIES[i], COL_PANEL, 35));
    }
}

/* ---------- formatação ---------- */

static void fmt_rate(float bps, wchar_t *out, int n)
{
    if (bps >= 1024.0f * 1024.0f * 1024.0f)
        _snwprintf(out, n, L"%.2f GB/s", bps / (1024.0f * 1024.0f * 1024.0f));
    else if (bps >= 1024.0f * 1024.0f)
        _snwprintf(out, n, L"%.1f MB/s", bps / (1024.0f * 1024.0f));
    else if (bps >= 1024.0f)
        _snwprintf(out, n, L"%.0f KB/s", bps / 1024.0f);
    else
        _snwprintf(out, n, L"%.0f B/s", bps);
    out[n - 1] = 0;
}

/* ---------- desenho ---------- */

static float scale_of(const Ring *a, const Ring *b, float floor_v)
{
    float m = ring_max(a);
    if (b) {
        float mb = ring_max(b);
        if (mb > m) m = mb;
    }
    return m > floor_v ? m * 1.1f : floor_v;  /* 10 % de folga no topo */
}

static int build_points(const Ring *r, RECT g, float scale)
{
    int gw = g.right - g.left, gh = g.bottom - g.top;
    if (r->count == 0 || gw < 2 || gh < 2)
        return 0;
    for (int i = 0; i < r->count; i++) {
        float v = ring_get(r, i) / scale;
        if (v < 0.0f) v = 0.0f;
        if (v > 1.0f) v = 1.0f;
        int age = r->count - 1 - i;  /* 0 = mais recente, encostada à direita */
        pts[i].x = g.right - 1 - MulDiv(age, gw - 1, RING_N - 1);
        pts[i].y = g.bottom - 1 - (int)(v * (float)(gh - 1) + 0.5f);
    }
    return r->count;
}

static void draw_graph(HDC dc, RECT g, const Ring *fill, int c_fill,
                       const Ring *line, int c_line, float scale)
{
    FillRect(dc, &g, br_panel);

    SelectObject(dc, pen_grid);
    for (int k = 1; k < 4; k++) {
        int y = g.top + (g.bottom - g.top) * k / 4;
        MoveToEx(dc, g.left, y, NULL);
        LineTo(dc, g.right, y);
    }

    int n = build_points(fill, g, scale);
    if (n >= 2) {
        /* Área: fecha o polígono pela base. */
        pts[n]     = (POINT){ pts[n - 1].x, g.bottom - 1 };
        pts[n + 1] = (POINT){ pts[0].x,     g.bottom - 1 };
        SelectObject(dc, GetStockObject(NULL_PEN));
        SelectObject(dc, br_fill[c_fill]);
        Polygon(dc, pts, n + 2);
        SelectObject(dc, pen_series[c_fill]);
        Polyline(dc, pts, n);
    }
    if (line) {
        n = build_points(line, g, scale);
        if (n >= 2) {
            SelectObject(dc, pen_series[c_line]);
            Polyline(dc, pts, n);
        }
    }
}

static void draw_panel(HDC dc, RECT p, const wchar_t *label, int c_label,
                       const wchar_t *value, const Ring *fill, int c_fill,
                       const Ring *line, int c_line, float scale)
{
    TEXTMETRICW tm;
    SelectObject(dc, font_label);
    GetTextMetricsW(dc, &tm);
    RECT h = p;
    h.bottom = h.top + tm.tmHeight + S(2);

    SetTextColor(dc, SERIES[c_label]);
    DrawTextW(dc, label, -1, &h, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);

    SelectObject(dc, font_value);
    SetTextColor(dc, fill ? COL_TEXT : COL_DIM);
    DrawTextW(dc, value, -1, &h,
              DT_RIGHT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);

    RECT g = p;
    g.top = h.bottom + S(2);
    if (g.bottom - g.top < S(8))
        return;
    if (fill)
        draw_graph(dc, g, fill, c_fill, line, c_line, scale);
    else
        FillRect(dc, &g, br_panel);
}

void render_paint(HDC dc, const RECT *rc, const Model *m)
{
    const float GB = 1024.0f * 1024.0f * 1024.0f;
    const Sample *s = &m->last;
    wchar_t v[64], a[24], b[24];

    FillRect(dc, rc, br_bg);
    SetBkMode(dc, TRANSPARENT);

    int pad = S(6);
    int ph = (rc->bottom - rc->top - pad) / 5;
    RECT p = { rc->left + pad, rc->top + pad, rc->right - pad, 0 };
#define NEXT() (p.bottom = p.top + ph - pad)
#define ADVANCE() (p.top += ph)

    /* CPU */
    NEXT();
    _snwprintf(v, 64, L"%.0f%%", s->cpu_pct);
    draw_panel(dc, p, L"CPU", C_CPU, v, &m->cpu, C_CPU, NULL, 0, 100.0f);
    ADVANCE();

    /* Memória */
    NEXT();
    _snwprintf(v, 64, L"%.0f%%  ·  %.1f / %.1f GB", s->mem_pct,
               s->mem_used / GB, s->mem_total / GB);
    draw_panel(dc, p, L"Memória", C_MEM, v, &m->mem, C_MEM, NULL, 0, 100.0f);
    ADVANCE();

    /* Disco */
    NEXT();
    if (m->pdh_off) {
        draw_panel(dc, p, L"Disco", C_DISK, L"desativado", NULL, 0, NULL, 0, 1.0f);
    } else if (!m->pdh_ready) {
        draw_panel(dc, p, L"Disco", C_DISK, L"…", NULL, 0, NULL, 0, 1.0f);
    } else if (!(m->avail & SAMPLE_HAS_DISK)) {
        draw_panel(dc, p, L"Disco", C_DISK, L"n/d", NULL, 0, NULL, 0, 1.0f);
    } else {
        fmt_rate(s->disk_bps, a, 24);
        _snwprintf(v, 64, L"%ls  ·  %.0f%%", a, s->disk_active_pct);
        draw_panel(dc, p, L"Disco", C_DISK, v, &m->disk, C_DISK, NULL, 0,
                   scale_of(&m->disk, NULL, DISK_FLOOR));
    }
    ADVANCE();

    /* Rede: área = recebido, linha = enviado */
    NEXT();
    fmt_rate(s->net_rx_bps, a, 24);
    fmt_rate(s->net_tx_bps, b, 24);
    _snwprintf(v, 64, L"↓ %ls   ↑ %ls", a, b);
    draw_panel(dc, p, L"Rede", C_RX, v, &m->rx, C_RX, &m->tx, C_TX,
               scale_of(&m->rx, &m->tx, NET_FLOOR));
    ADVANCE();

    /* GPU */
    NEXT();
    if (m->pdh_off) {
        draw_panel(dc, p, L"GPU", C_GPU, L"desativado", NULL, 0, NULL, 0, 1.0f);
    } else if (!m->pdh_ready) {
        draw_panel(dc, p, L"GPU", C_GPU, L"…", NULL, 0, NULL, 0, 1.0f);
    } else if (!(m->avail & SAMPLE_HAS_GPU)) {
        draw_panel(dc, p, L"GPU", C_GPU, L"n/d", NULL, 0, NULL, 0, 1.0f);
    } else {
        if (m->avail & SAMPLE_HAS_VRAM)
            _snwprintf(v, 64, L"%.0f%%  ·  %.1f GB", s->gpu_pct, s->vram_used / GB);
        else
            _snwprintf(v, 64, L"%.0f%%", s->gpu_pct);
        draw_panel(dc, p, L"GPU", C_GPU, v, &m->gpu, C_GPU, NULL, 0, 100.0f);
    }
#undef NEXT
#undef ADVANCE
}

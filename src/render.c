/* Desenho dos 5 painéis com GDI. Fontes, canetas e pincéis são criados uma vez
 * (e recriados só quando o DPI muda); render_paint não aloca. */
#include <stdio.h>
#include "render.h"
#include "lang.h"

enum { C_CPU, C_MEM, C_DISK, C_RX, C_TX, C_GPU, C_COUNT };

/* Cores das séries: paleta do Gerenciador de Tarefas do Windows 11 (tema escuro). */
static const COLORREF SERIES[C_COUNT] = {
    COL_CPU,                /* CPU    turquesa      */
    COL_MEM,                /* MEM    azul          */
    COL_DISK,               /* DISCO  verde-limão   */
    RGB(0xf5, 0x62, 0x8e),  /* REDE ↓ rosa          */
    RGB(0xfb, 0xb4, 0xc9),  /* REDE ↑ rosa claro    */
    RGB(0xde, 0x68, 0xf2),  /* GPU    magenta       */
};
#define COL_PANEL RGB(0x26, 0x27, 0x2d)
#define COL_GRID  RGB(0x34, 0x35, 0x3c)
#define COL_TEXT  RGB(0xe0, 0xe0, 0xe4)
#define COL_DIM   RGB(0x8a, 0x8b, 0x94)

#define DISK_FLOOR (1024.0f * 1024.0f)  /* escala mínima: 1 MB/s  */
#define NET_FLOOR  (64.0f * 1024.0f)    /* escala mínima: 64 KB/s */

static UINT   g_dpi = 96;
static HFONT  font_label, font_value;
static HPEN   pen_series[C_COUNT], pen_grid, pen_warn, pen_crit;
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
    if (pen_warn)   DeleteObject(pen_warn);
    if (pen_crit)   DeleteObject(pen_crit);
    if (br_bg)      DeleteObject(br_bg);
    if (br_panel)   DeleteObject(br_panel);
    for (int i = 0; i < C_COUNT; i++) {
        if (pen_series[i]) DeleteObject(pen_series[i]);
        if (br_fill[i])    DeleteObject(br_fill[i]);
        pen_series[i] = NULL;
        br_fill[i] = NULL;
    }
    font_label = font_value = NULL;
    pen_grid = pen_warn = pen_crit = NULL;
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
    pen_warn = CreatePen(PS_SOLID, S(2), COL_WARN);
    pen_crit = CreatePen(PS_SOLID, S(2), COL_CRIT);
    br_bg    = CreateSolidBrush(COL_BG);
    br_panel = CreateSolidBrush(COL_PANEL);
    for (int i = 0; i < C_COUNT; i++) {
        pen_series[i] = CreatePen(PS_SOLID, lw, SERIES[i]);
        br_fill[i]    = CreateSolidBrush(blend(SERIES[i], COL_PANEL, 35));
    }
}

/* ---------- formatação ---------- */

void render_fmt_rate(float bps, wchar_t *out, int n)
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

/* Valor no cabeçalho, alinhado à direita, em até dois trechos de cores
 * diferentes (value2 pode ser NULL). Se os dois não couberem ao lado do rótulo,
 * desenha só o primeiro, com reticências, em vermelho se algum trecho for crítico. */
/* Desenha o valor alinhado à direita e devolve a largura ocupada. */
static int draw_value(HDC dc, RECT h, int label_w, const wchar_t *value, COLORREF col,
                      const wchar_t *value2, COLORREF col2)
{
    const UINT F = DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX;
    SIZE s1 = {0}, s2 = {0};
    int n1 = lstrlenW(value), n2 = value2 ? lstrlenW(value2) : 0;
    GetTextExtentPoint32W(dc, value, n1, &s1);
    if (n2)
        GetTextExtentPoint32W(dc, value2, n2, &s2);
    if (!n2 || s1.cx + s2.cx > (h.right - h.left) - label_w - S(8)) {
        SetTextColor(dc, col2 == COL_CRIT ? col2 : col);
        DrawTextW(dc, value, n1, &h, DT_RIGHT | DT_END_ELLIPSIS | F);
        return s1.cx < h.right - h.left ? s1.cx : h.right - h.left;
    }
    RECT r = h;
    SetTextColor(dc, col2);
    DrawTextW(dc, value2, n2, &r, DT_RIGHT | F);
    r.right -= s2.cx;
    SetTextColor(dc, col);
    DrawTextW(dc, value, n1, &r, DT_RIGHT | F);
    return s1.cx + s2.cx;
}

/* Painel: rótulo e valor no topo, gráfico embaixo. level > 0 desenha a borda de
 * alerta (1 = amarelo, 2 = vermelho); value2/col1/col2 só são usados pela memória. */
static void draw_panel_ex(HDC dc, RECT p, const wchar_t *label, int c_label,
                          const wchar_t *value, COLORREF col1,
                          const wchar_t *value2, COLORREF col2, int level,
                          const Ring *fill, int c_fill,
                          const Ring *line, int c_line, float scale)
{
    TEXTMETRICW tm;
    SelectObject(dc, font_label);
    GetTextMetricsW(dc, &tm);
    RECT h = p;
    h.bottom = h.top + tm.tmHeight + S(2);

    SIZE ls = {0};
    GetTextExtentPoint32W(dc, label, lstrlenW(label), &ls);

    /* O valor tem prioridade: o trecho do commit some primeiro (draw_value) e,
     * se ainda faltar espaço (janela estreita, rótulo longo como "Datenträger"),
     * o rótulo é cortado com reticências. */
    SelectObject(dc, font_value);
    int vw = draw_value(dc, h, ls.cx, value, col1, value2, col2);

    SelectObject(dc, font_label);
    RECT lr = h;
    lr.right -= vw + S(3);
    if (lr.right > lr.left) {
        SetTextColor(dc, SERIES[c_label]);
        DrawTextW(dc, label, -1, &lr,
                  DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
    }

    if (level > 0) {
        RECT b = p;
        InflateRect(&b, S(3), S(3));
        SelectObject(dc, level == 2 ? pen_crit : pen_warn);
        SelectObject(dc, GetStockObject(NULL_BRUSH));
        Rectangle(dc, b.left, b.top, b.right, b.bottom);
    }

    RECT g = p;
    g.top = h.bottom + S(2);
    if (g.bottom - g.top < S(8))
        return;
    if (fill)
        draw_graph(dc, g, fill, c_fill, line, c_line, scale);
    else
        FillRect(dc, &g, br_panel);
}

static void draw_panel(HDC dc, RECT p, const wchar_t *label, int c_label,
                       const wchar_t *value, const Ring *fill, int c_fill,
                       const Ring *line, int c_line, float scale)
{
    draw_panel_ex(dc, p, label, c_label, value, fill ? COL_TEXT : COL_DIM, NULL, 0, 0,
                  fill, c_fill, line, c_line, scale);
}

/* ---------- modo compacto ---------- */

typedef struct {
    const wchar_t *label;
    int            c;        /* cor do rótulo (índice em SERIES) */
    COLORREF       vcol;     /* cor do valor */
    wchar_t        val[48];
} LegendItem;

/* Legenda em fluxo: "rótulo valor" lado a lado, quebrando a linha quando o
 * próximo item não cabe. Devolve a coordenada y logo abaixo da última linha. */
static int draw_legend(HDC dc, RECT p, const LegendItem *it, int n)
{
    const UINT F = DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS;
    TEXTMETRICW tm;
    SelectObject(dc, font_label);
    GetTextMetricsW(dc, &tm);
    int lh = tm.tmHeight + S(2), sp = S(4), gap = S(12);
    int x = p.left, y = p.top;
    for (int i = 0; i < n; i++) {
        SIZE ls = {0}, vs = {0};
        int nl = lstrlenW(it[i].label), nv = lstrlenW(it[i].val);
        SelectObject(dc, font_label);
        GetTextExtentPoint32W(dc, it[i].label, nl, &ls);
        SelectObject(dc, font_value);
        GetTextExtentPoint32W(dc, it[i].val, nv, &vs);
        int w = ls.cx + sp + vs.cx;
        if (x > p.left && x + w > p.right) {
            x = p.left;
            y += lh;
        }
        RECT r = { x, y, p.right, y + lh };
        SelectObject(dc, font_label);
        SetTextColor(dc, SERIES[it[i].c]);
        DrawTextW(dc, it[i].label, nl, &r, DT_LEFT | F);
        r.left += ls.cx + sp;
        if (r.left < r.right) {
            SelectObject(dc, font_value);
            SetTextColor(dc, it[i].vcol);
            DrawTextW(dc, it[i].val, nv, &r, DT_LEFT | F);
        }
        x += w + gap;
    }
    return y + lh;
}

static void draw_line(HDC dc, RECT g, const Ring *r, int c, float scale)
{
    int n = build_points(r, g, scale);
    if (n >= 2) {
        SelectObject(dc, pen_series[c]);
        Polyline(dc, pts, n);
    }
}

/* Um card só: legenda com os valores atuais e um gráfico com uma linha por
 * recurso. CPU, memória, disco (% de tempo ativo) e GPU em 0..100 %; a rede
 * usa a própria escala automática (a mesma do painel normal). */
static void render_compact(HDC dc, const RECT *rc, const Model *m)
{
    const Sample *s = &m->last;
    LegendItem it[5];
    int n = 0;
    int has_disk = (s->flags & SAMPLE_HAS_DISK) != 0;
    int has_gpu  = !m->pdh_off && m->pdh_ready && (m->avail & SAMPLE_HAS_GPU);
    wchar_t a[24], b[24];

    if (m->show & SHOW_CPU) {
        it[n] = (LegendItem){ L"CPU", C_CPU, COL_TEXT, L"" };
        _snwprintf(it[n].val, 48, L"%.0f%%", s->cpu_pct);
        n++;
    }
    if (m->show & SHOW_MEM) {
        it[n] = (LegendItem){ tr(S_MEMORY_SHORT), C_MEM, m->ram_level == 2 ? COL_CRIT : COL_TEXT, L"" };
        _snwprintf(it[n].val, 48, L"%.0f%%", s->mem_pct);
        n++;
    }
    if (m->show & SHOW_DISK) {
        it[n] = (LegendItem){ tr(S_DISK), C_DISK, has_disk ? COL_TEXT : COL_DIM, L"" };
        if (has_disk)
            _snwprintf(it[n].val, 48, L"%.0f%%", s->disk_active_pct);
        else
            lstrcpynW(it[n].val, tr(S_NA), 48);
        n++;
    }
    if (m->show & SHOW_NET) {
        render_fmt_rate(s->net_rx_bps, a, 24);
        render_fmt_rate(s->net_tx_bps, b, 24);
        it[n] = (LegendItem){ tr(S_NETWORK), C_RX, COL_TEXT, L"" };
        _snwprintf(it[n].val, 48, L"↓ %ls  ↑ %ls", a, b);
        n++;
    }
    if (!m->pdh_off) {
        it[n] = (LegendItem){ L"GPU", C_GPU, has_gpu ? COL_TEXT : COL_DIM, L"" };
        if (has_gpu)
            _snwprintf(it[n].val, 48, L"%.0f%%", s->gpu_pct);
        else
            lstrcpynW(it[n].val, m->pdh_ready ? tr(S_NA) : L"…", 48);
        n++;
    }
    for (int i = 0; i < n; i++)
        it[i].val[47] = 0;

    int pad = S(PANEL_PAD);
    RECT p = { rc->left + pad, rc->top + pad, rc->right - pad, rc->bottom - pad };
    if (p.right <= p.left || p.bottom <= p.top)
        return;

    /* Borda do alerta de memória só com a memória visível. */
    int level = !(m->show & SHOW_MEM) ? 0
              : m->ram_level > m->commit_level ? m->ram_level : m->commit_level;
    if (level > 0) {
        RECT bd = p;
        InflateRect(&bd, S(3), S(3));
        SelectObject(dc, level == 2 ? pen_crit : pen_warn);
        SelectObject(dc, GetStockObject(NULL_BRUSH));
        Rectangle(dc, bd.left, bd.top, bd.right, bd.bottom);
    }

    RECT g = p;
    g.top = draw_legend(dc, p, it, n) + S(2);
    if (g.bottom - g.top < S(8))
        return;
    FillRect(dc, &g, br_panel);
    SelectObject(dc, pen_grid);
    for (int k = 1; k < 4; k++) {
        int y = g.top + (g.bottom - g.top) * k / 4;
        MoveToEx(dc, g.left, y, NULL);
        LineTo(dc, g.right, y);
    }

    /* Ordem de desenho: a última fica por cima (CPU e memória por cima). */
    if (m->show & SHOW_NET) {
        float net_scale = scale_of(&m->rx, &m->tx, NET_FLOOR);
        draw_line(dc, g, &m->tx, C_TX, net_scale);
        draw_line(dc, g, &m->rx, C_RX, net_scale);
    }
    if (has_disk && (m->show & SHOW_DISK))
        draw_line(dc, g, &m->disk_act, C_DISK, 100.0f);
    if (has_gpu)
        draw_line(dc, g, &m->gpu, C_GPU, 100.0f);
    if (m->show & SHOW_MEM)
        draw_line(dc, g, &m->mem, C_MEM, 100.0f);
    if (m->show & SHOW_CPU)
        draw_line(dc, g, &m->cpu, C_CPU, 100.0f);
}

void render_paint(HDC dc, const RECT *rc, const Model *m)
{
    const float GB = 1024.0f * 1024.0f * 1024.0f;
    const Sample *s = &m->last;
    wchar_t v[64], a[24], b[24], c[48];

    FillRect(dc, rc, br_bg);
    SetBkMode(dc, TRANSPARENT);
    if (m->compact) {
        render_compact(dc, rc, m);
        return;
    }

    int np = render_panels(m);
    if (np == 0)
        return;
    int pad = S(PANEL_PAD);
    int ph = (rc->bottom - rc->top - pad) / np;
    RECT p = { rc->left + pad, rc->top + pad, rc->right - pad, 0 };
#define NEXT() (p.bottom = p.top + ph - pad)
#define ADVANCE() (p.top += ph)

    /* Cada painel só entra se estiver marcado no menu Exibir. */
    if (m->show & SHOW_CPU) {
        NEXT();
        _snwprintf(v, 64, L"%.0f%%", s->cpu_pct);
        draw_panel(dc, p, L"CPU", C_CPU, v, &m->cpu, C_CPU, NULL, 0, 100.0f);
        ADVANCE();
    }

    /* Memória */
    if (m->show & SHOW_MEM) {
        NEXT();
        /* RAM em uso + commit (comprometida / limite); cada trecho fica vermelho
         * no nível crítico do seu alerta, e a borda segue o pior dos dois. */
        _snwprintf(v, 64, L"%.0f%%  ·  %.0f / %.0f GB", s->mem_pct,
                   s->mem_used / GB, s->mem_total / GB);
        if (s->commit_limit)
            _snwprintf(c, 48, L"  ·  %.0f / %.0f GB", s->commit_used / GB,
                       s->commit_limit / GB);
        draw_panel_ex(dc, p, tr(S_MEMORY_SHORT), C_MEM,
                      v, m->ram_level == 2 ? COL_CRIT : COL_TEXT,
                      s->commit_limit ? c : NULL, m->commit_level == 2 ? COL_CRIT : COL_TEXT,
                      m->ram_level > m->commit_level ? m->ram_level : m->commit_level,
                      &m->mem, C_MEM, NULL, 0, 100.0f);
        ADVANCE();
    }

    /* Disco via IOCTL (disk.c): não depende do PDH. */
    if (m->show & SHOW_DISK) {
        NEXT();
        if (!(s->flags & SAMPLE_HAS_DISK)) {
            draw_panel(dc, p, tr(S_DISK), C_DISK, tr(S_NA), NULL, 0, NULL, 0, 1.0f);
        } else {
            render_fmt_rate(s->disk_bps, a, 24);
            _snwprintf(v, 64, L"%ls  ·  %.0f%%", a, s->disk_active_pct);
            draw_panel(dc, p, tr(S_DISK), C_DISK, v, &m->disk, C_DISK, NULL, 0,
                       scale_of(&m->disk, NULL, DISK_FLOOR));
        }
        ADVANCE();
    }

    /* Rede: área = recebido, linha = enviado */
    if (m->show & SHOW_NET) {
        NEXT();
        render_fmt_rate(s->net_rx_bps, a, 24);
        render_fmt_rate(s->net_tx_bps, b, 24);
        _snwprintf(v, 64, L"↓ %ls   ↑ %ls", a, b);
        draw_panel(dc, p, tr(S_NETWORK), C_RX, v, &m->rx, C_RX, &m->tx, C_TX,
                   scale_of(&m->rx, &m->tx, NET_FLOOR));
        ADVANCE();
    }

    /* GPU: sem card quando o PDH está desativado. */
    if (!m->pdh_off) {
        NEXT();
        if (!m->pdh_ready) {
            draw_panel(dc, p, L"GPU", C_GPU, L"…", NULL, 0, NULL, 0, 1.0f);
        } else if (!(m->avail & SAMPLE_HAS_GPU)) {
            draw_panel(dc, p, L"GPU", C_GPU, tr(S_NA), NULL, 0, NULL, 0, 1.0f);
        } else {
            if (m->avail & SAMPLE_HAS_VRAM)
                _snwprintf(v, 64, L"%.0f%%  ·  %.1f GB", s->gpu_pct, s->vram_used / GB);
            else
                _snwprintf(v, 64, L"%.0f%%", s->gpu_pct);
            draw_panel(dc, p, L"GPU", C_GPU, v, &m->gpu, C_GPU, NULL, 0, 100.0f);
        }
    }
#undef NEXT
#undef ADVANCE
}

/* Ícone na bandeja: três barras verticais (CPU, memória e disco, na ordem da
 * janela), uma faixa por pixel de altura do ícone (16 a 100 % de DPI).
 *
 * Custo: o NIM_MODIFY é uma chamada síncrona ao Explorer (≈ 0,2 ms, medido), por
 * isso o ícone só é reenviado quando a imagem muda (alguma barra muda de faixa
 * ou a cor de alerta muda); as faixas têm histerese para não piscar na divisa.
 * O bitmap (DIB 32 bpp) e a máscara são persistentes. O HICON é a exceção à
 * regra "objetos GDI criados uma vez": ele é imutável, então nasce e morre
 * dentro de push_icon (o Explorer guarda a própria cópia); a contagem de
 * handles não muda. */
#include <windows.h>
#include <shellapi.h>
#include <string.h>
#include "tray.h"
#include "render.h"

#define TRAY_UID 1
#define HYST 0.75f  /* muda de faixa só ao passar 0,25 faixa além da divisa */

static HWND    t_hwnd;
static UINT    t_msg;
static int     t_added;
static int     t_size;           /* lado do ícone, em px */
static HBITMAP t_color, t_mask;
static DWORD  *t_px;             /* pixels do t_color (BGRA, de cima para baixo) */
static int     t_band[TRAY_BARS] = { -1, -1, -1 };  /* imagem enviada; -1 = nenhuma */
static int     t_lvl = -1;
static wchar_t t_tipbuf[128];

static DWORD argb(COLORREF c)
{
    return 0xFF000000u | ((DWORD)GetRValue(c) << 16) | ((DWORD)GetGValue(c) << 8) | GetBValue(c);
}

static void nid_base(NOTIFYICONDATAW *n, UINT flags)
{
    memset(n, 0, sizeof *n);
    n->cbSize = sizeof *n;
    n->hWnd   = t_hwnd;
    n->uID    = TRAY_UID;
    n->uFlags = flags | NIF_SHOWTIP;
}

/* Faixa (0..t_size) com histerese em torno da anterior. */
static int band(float pct, int prev)
{
    float v = pct * (float)t_size / 100.0f;
    if (v < 0.0f) v = 0.0f;
    if (v > (float)t_size) v = (float)t_size;
    if (prev >= 0 && v > (float)prev - HYST && v < (float)prev + HYST)
        return prev;
    return (int)(v + 0.5f);
}

/* Desenha as barras direto nos pixels do DIB (sem chamadas GDI de desenho).
 * 16 px: 4 + 2 + 4 + 2 + 4; em tamanhos que não dividem, sobra margem nas bordas. */
static void paint(void)
{
    int s = t_size, gap = s / 8, w = (s - gap * (TRAY_BARS - 1)) / TRAY_BARS;
    int x0 = (s - w * TRAY_BARS - gap * (TRAY_BARS - 1)) / 2;
    DWORD bg = argb(COL_BG);
    DWORD col[TRAY_BARS] = {
        argb(COL_CPU),
        argb(t_lvl == 2 ? COL_CRIT : t_lvl == 1 ? COL_WARN : COL_MEM),
        argb(COL_DISK),
    };
    memset(t_px, 0, (size_t)s * (size_t)s * sizeof *t_px);  /* vãos e margens transparentes */
    for (int b = 0; b < TRAY_BARS; b++) {
        int left = x0 + b * (w + gap);
        for (int y = 0; y < s; y++) {
            DWORD c = s - y <= t_band[b] ? col[b] : bg;  /* s - y: linha contada de baixo */
            DWORD *row = t_px + y * s + left;
            for (int x = 0; x < w; x++)
                row[x] = c;
        }
    }
}

/* Cria o HICON, entrega ao Explorer e destrói: o único objeto criado no ciclo. */
static void push_icon(DWORD msg, UINT flags)
{
    ICONINFO ii = { TRUE, 0, 0, t_mask, t_color };
    HICON ic = CreateIconIndirect(&ii);
    if (!ic)
        return;
    NOTIFYICONDATAW n;
    nid_base(&n, NIF_ICON | flags);
    n.hIcon = ic;
    if (flags & NIF_MESSAGE)
        n.uCallbackMessage = t_msg;
    if (flags & NIF_TIP)
        lstrcpynW(n.szTip, t_tipbuf, 128);
    if (Shell_NotifyIconW(msg, &n) && msg == NIM_ADD) {
        t_added = 1;
        n.uVersion = NOTIFYICON_VERSION_4;
        Shell_NotifyIconW(NIM_SETVERSION, &n);
    }
    DestroyIcon(ic);
}

void tray_free(void)
{
    if (t_added) {
        NOTIFYICONDATAW n;
        nid_base(&n, 0);
        Shell_NotifyIconW(NIM_DELETE, &n);
        t_added = 0;
    }
    if (t_color) DeleteObject(t_color);
    if (t_mask)  DeleteObject(t_mask);
    t_color = t_mask = NULL;
    t_px = NULL;
}

void tray_init(HWND hwnd, UINT callback_msg)
{
    tray_free();
    t_hwnd = hwnd;
    t_msg  = callback_msg;
    /* Tamanho do DPI do sistema, que é o que a bandeja usa. */
    t_size = GetSystemMetrics(SM_CXSMICON);
    if (t_size < 16) t_size = 16;

    BITMAPINFO bi = {0};
    bi.bmiHeader.biSize     = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth    = t_size;
    bi.bmiHeader.biHeight   = -t_size;  /* de cima para baixo */
    bi.bmiHeader.biPlanes   = 1;
    bi.bmiHeader.biBitCount = 32;
    void *bits = NULL;
    t_color = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    t_mask  = CreateBitmap(t_size, t_size, 1, 1, NULL);  /* ignorada: o alfa manda */
    if (!t_color || !t_mask) {
        tray_free();
        return;
    }
    t_px = bits;
    if (!t_tipbuf[0])
        lstrcpyW(t_tipbuf, L"Resource Monitor Lite");
    for (int b = 0; b < TRAY_BARS; b++) {
        if (t_band[b] < 0) t_band[b] = 0;
        if (t_band[b] > t_size) t_band[b] = t_size;  /* o tamanho pode ter mudado */
    }
    if (t_lvl < 0) t_lvl = 0;
    paint();
    /* Sem Explorer (logon ainda em curso), o NIM_ADD falha: o TaskbarCreated
     * chama tray_init de novo quando a barra de tarefas aparecer. */
    push_icon(NIM_ADD, NIF_MESSAGE | NIF_TIP);
}

void tray_update(const float pct[TRAY_BARS], int mem_level)
{
    if (!t_added)
        return;
    int changed = mem_level != t_lvl;
    for (int b = 0; b < TRAY_BARS; b++) {
        int v = band(pct[b], t_band[b]);
        changed |= v != t_band[b];
        t_band[b] = v;
    }
    if (!changed)
        return;
    t_lvl = mem_level;
    paint();
    push_icon(NIM_MODIFY, 0);
}

void tray_tip(const wchar_t *tip)
{
    if (!t_added || !lstrcmpW(tip, t_tipbuf))
        return;
    lstrcpynW(t_tipbuf, tip, 128);
    NOTIFYICONDATAW n;
    nid_base(&n, NIF_TIP);
    lstrcpynW(n.szTip, t_tipbuf, 128);
    Shell_NotifyIconW(NIM_MODIFY, &n);
}

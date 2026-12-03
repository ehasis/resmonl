/* rexmon - monitor de recursos ultraleve para Windows.
 * UNICODE, WIN32_LEAN_AND_MEAN e _WIN32_WINNT vêm do build.bat.
 *
 * Fluxo: timer → collect_sample → rings → InvalidateRect → WM_PAINT (backbuffer).
 * O PDH demora cerca de 2 s para iniciar: roda numa thread de init que termina
 * sozinha e avisa a janela com WM_APP_PDH_READY. Todo o resto roda na thread da UI. */
#include <windows.h>
#include "collect/collect.h"
#include "render.h"

#define APP_CLASS L"rexmon"
#define APP_TITLE L"rexmon"

#define DEF_W 240        /* tamanho padrão, em pixels lógicos (96 DPI) */
#define DEF_H 330
#define MIN_W 160
#define MIN_H 220

#define TIMER_ID    1
#define INTERVAL_MS 1000 /* configurável na Fase 3 */

#define WM_APP_PDH_READY (WM_APP + 1)

static Model   model;
static HDC     back_dc;
static HBITMAP back_bmp, back_old;
static int     back_w, back_h;

static DWORD WINAPI pdh_thread(LPVOID param)
{
    unsigned avail = pdh_init();
    PostMessageW((HWND)param, WM_APP_PDH_READY, (WPARAM)avail, 0);
    return 0;
}

static void back_free(void)
{
    if (back_dc) {
        SelectObject(back_dc, back_old);
        DeleteObject(back_bmp);
        DeleteDC(back_dc);
        back_dc = NULL;
    }
}

/* Recria o backbuffer só quando o tamanho muda. */
static void back_ensure(HDC dc, int w, int h)
{
    if (back_dc && w == back_w && h == back_h)
        return;
    back_free();
    back_dc  = CreateCompatibleDC(dc);
    back_bmp = CreateCompatibleBitmap(dc, w, h);
    back_old = SelectObject(back_dc, back_bmp);
    back_w = w;
    back_h = h;
}

static void on_tick(HWND hwnd)
{
    Sample s;
    collect_sample(&s, model.pdh_ready);
    model.last = s;
    ring_push(&model.cpu, s.cpu_pct);
    ring_push(&model.mem, s.mem_pct);
    ring_push(&model.rx, s.net_rx_bps);
    ring_push(&model.tx, s.net_tx_bps);
    if (model.pdh_ready) {
        ring_push(&model.disk, s.disk_bps);
        ring_push(&model.gpu, s.gpu_pct);
    }
    /* Minimizada: continua coletando, mas não pinta. */
    if (!IsIconic(hwnd))
        InvalidateRect(hwnd, NULL, FALSE);
}

static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE: {
        render_init(GetDpiForWindow(hwnd));
        collect_init();
        HANDLE t = CreateThread(NULL, 64 * 1024, pdh_thread, hwnd,
                                STACK_SIZE_PARAM_IS_A_RESERVATION, NULL);
        if (t)
            CloseHandle(t);
        /* Tolerância de 10 % deixa o Windows agrupar wakeups. */
        SetCoalescableTimer(hwnd, TIMER_ID, INTERVAL_MS, NULL, INTERVAL_MS / 10);
        on_tick(hwnd);
        return 0;
    }
    case WM_APP_PDH_READY:
        model.avail = (unsigned)wp;
        model.pdh_ready = 1;
        return 0;

    case WM_TIMER:
        if (wp == TIMER_ID)
            on_tick(hwnd);
        return 0;

    case WM_ERASEBKGND:
        return 1;  /* tudo é pintado no backbuffer: sem flicker */

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        if (rc.right > 0 && rc.bottom > 0) {
            back_ensure(dc, rc.right, rc.bottom);
            render_paint(back_dc, &rc, &model);
            BitBlt(dc, 0, 0, rc.right, rc.bottom, back_dc, 0, 0, SRCCOPY);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_NCHITTEST: {
        /* Arrastar a janela clicando em qualquer ponto da área cliente. */
        LRESULT r = DefWindowProcW(hwnd, msg, wp, lp);
        return r == HTCLIENT ? HTCAPTION : r;
    }

    case WM_GETMINMAXINFO: {
        MINMAXINFO *mm = (MINMAXINFO *)lp;
        UINT dpi = GetDpiForWindow(hwnd);
        mm->ptMinTrackSize.x = MulDiv(MIN_W, (int)dpi, 96);
        mm->ptMinTrackSize.y = MulDiv(MIN_H, (int)dpi, 96);
        return 0;
    }

    case WM_DPICHANGED: {
        /* O Windows sugere o novo retângulo já escalado para o DPI do monitor. */
        const RECT *r = (const RECT *)lp;
        render_init(HIWORD(wp));
        SetWindowPos(hwnd, NULL, r->left, r->top, r->right - r->left,
                     r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
    }

    case WM_DESTROY:
        KillTimer(hwnd, TIMER_ID);
        if (model.pdh_ready)  /* se a thread de init ainda roda, o SO limpa na saída */
            collect_shutdown();
        back_free();
        render_free();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE hinst, HINSTANCE hprev, PWSTR cmdline, int show)
{
    (void)hprev;
    (void)cmdline;

    WNDCLASSEXW wc = {0};
    wc.cbSize        = sizeof wc;
    wc.lpfnWndProc   = wnd_proc;
    wc.hInstance     = hinst;
    wc.hIcon         = LoadIconW(hinst, MAKEINTRESOURCEW(1));
    wc.hIconSm       = wc.hIcon;
    wc.hCursor       = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.lpszClassName = APP_CLASS;
    if (!RegisterClassExW(&wc))
        return 1;

    /* Escala o tamanho padrão para o DPI do sistema (ajustado depois via WM_DPICHANGED). */
    UINT dpi = GetDpiForSystem();
    int w = MulDiv(DEF_W, (int)dpi, 96);
    int h = MulDiv(DEF_H, (int)dpi, 96);

    HWND hwnd = CreateWindowExW(0, APP_CLASS, APP_TITLE, WS_OVERLAPPEDWINDOW,
                                CW_USEDEFAULT, CW_USEDEFAULT, w, h,
                                NULL, NULL, hinst, NULL);
    if (!hwnd)
        return 1;

    ShowWindow(hwnd, show);

    MSG m;
    while (GetMessageW(&m, NULL, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return (int)m.wParam;
}

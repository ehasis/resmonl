/* rexmon - monitor de recursos ultraleve para Windows.
 * Fase 0: janela Win32 vazia, DPI-aware (PerMonitorV2 via manifest). */

#define WIN32_LEAN_AND_MEAN
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>

#define APP_CLASS L"rexmon"
#define APP_TITLE L"rexmon"

/* Tamanho padrao em pixels logicos (96 DPI). */
#define DEF_W 220
#define DEF_H 300

#define COLOR_BG RGB(0x1e, 0x1f, 0x24)

static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_DPICHANGED: {
        /* Windows sugere o novo retangulo ja escalado para o DPI do monitor. */
        const RECT *r = (const RECT *)lp;
        SetWindowPos(hwnd, NULL, r->left, r->top, r->right - r->left,
                     r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
    }
    case WM_DESTROY:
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
    wc.hbrBackground = CreateSolidBrush(COLOR_BG);
    wc.lpszClassName = APP_CLASS;
    if (!RegisterClassExW(&wc))
        return 1;

    /* Escala o tamanho padrao para o DPI do monitor primario. */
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

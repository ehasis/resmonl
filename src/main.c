/* resmonl (Resource Monitor Lite) - monitor de recursos ultraleve para Windows.
 * UNICODE, WIN32_LEAN_AND_MEAN e _WIN32_WINNT vêm do build.bat.
 *
 * Fluxo: timer → collect_sample → rings → InvalidateRect → WM_PAINT (backbuffer).
 * O PDH (só GPU/VRAM) demora cerca de 2 s para iniciar: roda numa thread de init que termina
 * sozinha e avisa a janela com WM_APP_PDH_READY. Todo o resto roda na thread da UI.
 * Configurações: resmonl.ini (config.c), alteradas pelo menu do botão direito.
 * Bandeja (tray.c): barras de CPU, memória e disco; clique mostra/oculta a janela,
 * botão direito abre o mesmo menu. */
#include <windows.h>
#include <shellapi.h>
#include <imm.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "autostart.h"
#include "collect/collect.h"
#include "config.h"
#include "lang.h"
#include "render.h"
#include "tray.h"
#include "version.h"

#define APP_CLASS L"resmonl"
#define APP_TITLE L"Resource Monitor Lite"
/* Instância única: nome fixo, por sessão de logon (Local\). */
#define APP_MUTEX L"Local\\resmonl-9944AD6F-BA6F-430B-862A-8BE801A99B74"

#define DEF_W 300        /* tamanho padrão, em pixels lógicos (96 DPI) */
#define DEF_H 420
#define MIN_W 160
#define MIN_H 220
#define DEF_H_COMPACT 150  /* modo compacto: um card só, a janela fica mais baixa */
#define MIN_H_COMPACT 120
#define GRIP  6          /* borda de redimensionamento no modo sem bordas (px lógicos) */

#define TIMER_ID 1
#define WM_APP_PDH_READY (WM_APP + 1)
#define WM_APP_TRAY      (WM_APP + 2)  /* callback do ícone na bandeja */
#define WM_APP_SHOW      (WM_APP + 3)  /* 2ª instância pediu para mostrar a janela */
#define TIP_HOVER_MS     3000          /* dica atualizada até 3 s após o mouse passar no ícone */

#define STYLE_FRAMED     WS_OVERLAPPEDWINDOW
/* WS_MAXIMIZEBOX: sem ele, o duplo clique em HTCAPTION não maximiza/restaura. */
#define STYLE_BORDERLESS (WS_POPUP | WS_MINIMIZEBOX | WS_MAXIMIZEBOX)

/* Itens do menu de contexto. */
enum {
    IDM_INTERVAL = 100,  /* + índice em INTERVALS */
    IDM_OPACITY  = 200,  /* + índice em OPACITIES */
    IDM_TOPMOST  = 300,
    IDM_BORDERLESS,
    IDM_COMPACT,
    IDM_PDH,
    IDM_TRAY,
    IDM_AUTOSTART,
    IDM_RESET,
    IDM_ABOUT,
    IDM_EXIT,
    IDM_LANG     = 400,  /* + UI_LANG_*; faixas com base própria ficam depois dos itens simples */
    IDM_SHOW     = 500,  /* + índice em SHOW_ITEMS (a GPU é o IDM_PDH) */
};
static const int INTERVALS[] = { 500, 1000, 2000, 5000 };
static const wchar_t *INTERVAL_TXT[] = { NULL /* tr(S_INTERVAL_HALF) */, L"1 s", L"2 s", L"5 s" };
/* Nome de cada idioma nele mesmo (não traduzido); o índice 0 (auto) vem de tr(). */
static const wchar_t *LANG_NAMES[UI_LANG_COUNT] = {
    NULL, L"Português", L"English", L"Español", L"Deutsch", L"Français", L"Italiano",
};
/* Ordem do submenu: automático primeiro, depois os nomes nativos em ordem
 * alfabética. Os valores UI_LANG_* (e o .ini) não mudam. */
static const int LANG_MENU_ORDER[UI_LANG_COUNT] = {
    UI_LANG_AUTO, UI_LANG_DE, UI_LANG_EN, UI_LANG_ES, UI_LANG_FR, UI_LANG_IT, UI_LANG_PT,
};
static const int OPACITIES[] = { 100, 90, 80, 70, 60 };
/* Submenu Exibir (a GPU vem depois, ligada ao PDH). */
static const int SHOW_ITEMS[] = { SHOW_CPU, SHOW_MEM, SHOW_DISK, SHOW_NET };
#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

static Config  cfg;
static Model   model;
static HDC     back_dc;
static HBITMAP back_bmp, back_old;
static int     back_w, back_h;

static int     pdh_loading;  /* thread de init em andamento */
static UINT    wm_taskbar_created;  /* o Explorer reiniciou: o ícone precisa voltar */
static DWORD   tray_hover;          /* GetTickCount do último mouse sobre o ícone */

static DWORD WINAPI pdh_thread(LPVOID param)
{
    unsigned avail = pdh_init();
    PostMessageW((HWND)param, WM_APP_PDH_READY, (WPARAM)avail, 0);
    return 0;
}

/* ---------- PDH liga/desliga (ShowGpu) ---------- */

static void pdh_start(HWND hwnd)
{
    model.pdh_off = 0;
    if (model.pdh_ready || pdh_loading)
        return;
    HANDLE t = CreateThread(NULL, 64 * 1024, pdh_thread, hwnd,
                            STACK_SIZE_PARAM_IS_A_RESERVATION, NULL);
    if (t) {
        CloseHandle(t);
        pdh_loading = 1;
    }
}

/* Fecha a query. A pdh.dll e o catálogo de contadores continuam carregados até
 * o processo sair: a economia de memória só vem por completo ao reiniciar. */
static void pdh_stop(void)
{
    model.pdh_off = 1;
    if (model.pdh_ready) {
        pdh_shutdown();
        model.pdh_ready = 0;
        model.avail = 0;
    }
    /* Se a thread de init ainda roda, WM_APP_PDH_READY fecha a query ao chegar. */
    memset(&model.gpu, 0, sizeof model.gpu);
}

/* ---------- backbuffer ---------- */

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

/* ---------- aplicação das configurações ---------- */

static int  fit_to_monitor(RECT *r);
static void save_pos(HWND hwnd);

static void apply_timer(HWND hwnd)
{
    /* Tolerância de 10 % deixa o Windows agrupar wakeups. Mesmo ID = substitui. */
    SetCoalescableTimer(hwnd, TIMER_ID, (UINT)cfg.interval_ms, NULL, (ULONG)cfg.interval_ms / 10);
}

static void apply_topmost(HWND hwnd)
{
    SetWindowPos(hwnd, cfg.topmost ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

static void apply_opacity(HWND hwnd)
{
    LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if (cfg.opacity >= 100) {
        /* Opaca: tira o WS_EX_LAYERED (evita o custo de composição extra). */
        SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex & ~WS_EX_LAYERED);
    } else {
        SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex | WS_EX_LAYERED);
        SetLayeredWindowAttributes(hwnd, 0, (BYTE)(cfg.opacity * 255 / 100), LWA_ALPHA);
    }
}

static void apply_borderless(HWND hwnd)
{
    LONG_PTR st = GetWindowLongPtrW(hwnd, GWL_STYLE) & ~(LONG_PTR)(STYLE_FRAMED | STYLE_BORDERLESS);
    st |= cfg.borderless ? STYLE_BORDERLESS : STYLE_FRAMED;
    SetWindowLongPtrW(hwnd, GWL_STYLE, st);
    SetWindowPos(hwnd, NULL, 0, 0, 0, 0,
                 SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

/* Altura padrão / mínima do modo atual, em pixels lógicos. */
static int def_h(void) { return cfg.compact ? DEF_H_COMPACT : DEF_H; }
static int min_h(void) { return cfg.compact ? MIN_H_COMPACT : MIN_H; }

/* Altura guardada do modo atual, em pixels físicos (padrão se ainda não houver). */
static int mode_height(UINT dpi)
{
    int h = cfg.compact ? cfg.hc : (cfg.has_pos ? cfg.h : 0);
    return h > 0 ? h : MulDiv(def_h(), (int)dpi, 96);
}

/* Troca de modo: guarda a altura do modo que sai e aplica a do modo que entra,
 * mantendo a largura e o canto superior esquerdo (maximizada, só redesenha). */
static void toggle_compact(HWND hwnd)
{
    save_pos(hwnd);
    cfg.compact = !cfg.compact;
    model.compact = cfg.compact;
    RECT r;
    if (!IsIconic(hwnd) && !IsZoomed(hwnd) && GetWindowRect(hwnd, &r)) {
        r.bottom = r.top + mode_height(GetDpiForWindow(hwnd));
        fit_to_monitor(&r);
        SetWindowPos(hwnd, NULL, r.left, r.top, r.right - r.left, r.bottom - r.top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        save_pos(hwnd);
    }
    InvalidateRect(hwnd, NULL, FALSE);
}

/* Barras da bandeja a partir da última amostra (disco = % de tempo ativo, 0 sem disco). */
static void tray_push(void)
{
    const Sample *s = &model.last;
    float pct[TRAY_BARS];
    pct[TRAY_CPU]  = s->cpu_pct;
    pct[TRAY_MEM]  = s->mem_pct;
    pct[TRAY_DISK] = (s->flags & SAMPLE_HAS_DISK) ? s->disk_active_pct : 0.0f;
    tray_update(pct, model.ram_level > model.commit_level ? model.ram_level : model.commit_level);
}

/* Liga/desliga o ícone. Sem ícone, a janela oculta pela bandeja volta a aparecer. */
static void apply_tray(HWND hwnd)
{
    if (cfg.tray) {
        tray_init(hwnd, WM_APP_TRAY);
        tray_push();
    } else {
        tray_free();
        if (!IsWindowVisible(hwnd))
            ShowWindow(hwnd, SW_SHOW);
    }
}

/* Mostra (e traz à frente) a janela oculta ou minimizada. */
static void show_window(HWND hwnd)
{
    ShowWindow(hwnd, IsIconic(hwnd) ? SW_RESTORE : SW_SHOW);
    SetForegroundWindow(hwnd);
}

/* Clique no ícone: oculta a janela visível; mostra a oculta ou minimizada. */
static void toggle_window(HWND hwnd)
{
    if (IsWindowVisible(hwnd) && !IsIconic(hwnd))
        ShowWindow(hwnd, SW_HIDE);
    else
        show_window(hwnd);
}

/* Dica do ícone: os valores atuais em texto (até 127 caracteres). */
static void update_tip(void)
{
    const Sample *s = &model.last;
    wchar_t t[128], d[24], rx[24], tx[24], g[24] = L"";
    render_fmt_rate(s->disk_bps, d, 24);
    render_fmt_rate(s->net_rx_bps, rx, 24);
    render_fmt_rate(s->net_tx_bps, tx, 24);
    if (model.pdh_ready && (model.avail & SAMPLE_HAS_GPU))
        _snwprintf(g, 24, L"\nGPU %.0f%%", s->gpu_pct);
    double commit = s->commit_limit ? (double)s->commit_used * 100.0 / (double)s->commit_limit : 0.0;
    _snwprintf(t, 128, tr(S_TIP_FMT),
               s->cpu_pct, s->mem_pct, commit, d, rx, tx, g);
    t[127] = 0;
    tray_tip(t);
}

/* Garante que a janela esteja visível: se menos da metade da largura ou da
 * altura cair na área de trabalho do monitor mais próximo (monitor desligado,
 * sessão remota com uma tela só...), traz o retângulo para dentro dele,
 * encolhendo se não couber. Devolve 1 se mudou. */
static int fit_to_monitor(RECT *r)
{
    MONITORINFO mi;
    mi.cbSize = sizeof mi;
    if (!GetMonitorInfoW(MonitorFromRect(r, MONITOR_DEFAULTTONEAREST), &mi))
        return 0;
    const RECT *wa = &mi.rcWork;
    int w = r->right - r->left, h = r->bottom - r->top;
    RECT vis;
    if (IntersectRect(&vis, r, wa) &&
        (vis.right - vis.left) * 2 >= w && (vis.bottom - vis.top) * 2 >= h)
        return 0;
    if (w > wa->right - wa->left) w = wa->right - wa->left;
    if (h > wa->bottom - wa->top) h = wa->bottom - wa->top;
    int x = r->left, y = r->top;
    if (x < wa->left)      x = wa->left;
    if (x + w > wa->right) x = wa->right - w;
    if (y < wa->top)       y = wa->top;
    if (y + h > wa->bottom) y = wa->bottom - h;
    SetRect(r, x, y, x + w, y + h);
    return 1;
}

/* Guarda o retângulo atual (só no estado normal: minimizada/maximizada não conta). */
static void save_pos(HWND hwnd)
{
    RECT r;
    if (IsIconic(hwnd) || IsZoomed(hwnd) || !GetWindowRect(hwnd, &r))
        return;
    cfg.x = r.left;
    cfg.y = r.top;
    cfg.w = r.right - r.left;
    if (cfg.compact) {
        cfg.hc = r.bottom - r.top;
        if (!cfg.has_pos || cfg.h <= 0)  /* o modo normal ainda não tem altura */
            cfg.h = MulDiv(DEF_H, (int)GetDpiForWindow(hwnd), 96);
    } else {
        cfg.h = r.bottom - r.top;
    }
    cfg.has_pos = 1;
    config_save(&cfg);
}

/* Volta tudo ao padrão (inclusive os limites de alerta e o tamanho da janela,
 * mantendo a posição), depois de confirmar. */
static void reset_defaults(HWND hwnd)
{
    if (MessageBoxW(hwnd, tr(S_RESET_CONFIRM), APP_TITLE, MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    int had_pdh = cfg.show_gpu, had_tray = cfg.tray;
    config_defaults(&cfg);
    model.compact = cfg.compact;
    model.show = cfg.show;
    lang_set(cfg.lang);
    apply_timer(hwnd);
    apply_opacity(hwnd);
    apply_topmost(hwnd);
    apply_borderless(hwnd);
    if (had_tray != cfg.tray)
        apply_tray(hwnd);
    if (had_pdh && !cfg.show_gpu)
        pdh_stop();
    else if (!had_pdh && cfg.show_gpu)
        pdh_start(hwnd);
    model.ram_level = model.commit_level = 0;  /* recalculados no próximo tick */

    if (IsZoomed(hwnd))
        ShowWindow(hwnd, SW_RESTORE);
    UINT dpi = GetDpiForWindow(hwnd);
    SetWindowPos(hwnd, NULL, 0, 0, MulDiv(DEF_W, (int)dpi, 96), MulDiv(def_h(), (int)dpi, 96),
                 SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    InvalidateRect(hwnd, NULL, FALSE);
    save_pos(hwnd);  /* grava o .ini */
}

/* Sobre: nome, versão, autor, licença e data da compilação (de __DATE__,
 * "Mmm dd aaaa", convertida para aaaa-mm-dd). */
static void show_about(HWND hwnd)
{
    static const char MONTHS[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    const char *d = __DATE__;
    int month = 1;
    for (int i = 0; i < 12; i++)
        if (!strncmp(d, MONTHS + 3 * i, 3))
            month = i + 1;
    wchar_t date[16], t[256];
    _snwprintf(date, 16, L"%04d-%02d-%02d", atoi(d + 7), month, atoi(d + 4));
    date[15] = 0;
    _snwprintf(t, 256, tr(S_ABOUT_FMT), APP_TITLE, RESMONL_VER_STR, RESMONL_AUTHOR,
               RESMONL_LICENSE, date);
    t[255] = 0;
    MessageBoxW(hwnd, t, APP_TITLE, MB_OK | MB_ICONINFORMATION);
}

/* ---------- menu de contexto ---------- */

static void show_menu(HWND hwnd, int x, int y)
{
    HMENU m = CreatePopupMenu(), mi = CreatePopupMenu(), mo = CreatePopupMenu();
    HMENU ml = CreatePopupMenu(), ms = CreatePopupMenu();
    wchar_t txt[16];

    int cur_i = 0, cur_o = 0;
    for (int i = 0; i < COUNT(INTERVALS); i++) {
        AppendMenuW(mi, MF_STRING, IDM_INTERVAL + i, i ? INTERVAL_TXT[i] : tr(S_INTERVAL_HALF));
        if (INTERVALS[i] == cfg.interval_ms) cur_i = i;
    }
    for (int i = 0; i < COUNT(OPACITIES); i++) {
        wsprintfW(txt, L"%d %%", OPACITIES[i]);
        AppendMenuW(mo, MF_STRING, IDM_OPACITY + i, txt);
        if (OPACITIES[i] == cfg.opacity) cur_o = i;
    }
    CheckMenuRadioItem(mi, IDM_INTERVAL, IDM_INTERVAL + COUNT(INTERVALS) - 1,
                       IDM_INTERVAL + cur_i, MF_BYCOMMAND);
    if (OPACITIES[cur_o] == cfg.opacity)  /* valor editado à mão no .ini fica sem marca */
        CheckMenuRadioItem(mo, IDM_OPACITY, IDM_OPACITY + COUNT(OPACITIES) - 1,
                           IDM_OPACITY + cur_o, MF_BYCOMMAND);

    int cur_l = 0;
    for (int i = 0; i < UI_LANG_COUNT; i++) {
        int l = LANG_MENU_ORDER[i];
        AppendMenuW(ml, MF_STRING, IDM_LANG + l, l ? LANG_NAMES[l] : tr(S_MENU_LANG_AUTO));
        if (l == cfg.lang) cur_l = i;
    }
    /* Exibir: o último indicador visível fica desabilitado (a janela nunca fica vazia). */
    int visible = cfg.show_gpu;
    for (int i = 0; i < COUNT(SHOW_ITEMS); i++)
        visible += (cfg.show & SHOW_ITEMS[i]) != 0;
    const wchar_t *show_txt[] = { L"CPU", tr(S_MEMORY), tr(S_DISK), tr(S_NETWORK) };
    for (int i = 0; i < COUNT(SHOW_ITEMS); i++) {
        int on = (cfg.show & SHOW_ITEMS[i]) != 0;
        AppendMenuW(ms, MF_STRING | (on ? MF_CHECKED : 0) | (on && visible == 1 ? MF_GRAYED : 0),
                    IDM_SHOW + i, show_txt[i]);
    }
    AppendMenuW(ms, MF_STRING | (cfg.show_gpu ? MF_CHECKED : 0) |
                    (cfg.show_gpu && visible == 1 ? MF_GRAYED : 0), IDM_PDH, L"GPU");

    /* Por posição: os IDs não seguem a ordem do submenu. */
    CheckMenuRadioItem(ml, 0, UI_LANG_COUNT - 1, cur_l, MF_BYPOSITION);

    /* Grupos: janela, dados, integração com o Windows, app, Sair. Em cada
     * grupo, os itens marcáveis vêm antes do submenu. */
    AppendMenuW(m, MF_STRING | (cfg.topmost ? MF_CHECKED : 0), IDM_TOPMOST, tr(S_MENU_TOPMOST));
    AppendMenuW(m, MF_STRING | (cfg.borderless ? MF_CHECKED : 0), IDM_BORDERLESS,
                tr(S_MENU_BORDERLESS));
    AppendMenuW(m, MF_STRING | (cfg.compact ? MF_CHECKED : 0), IDM_COMPACT, tr(S_MENU_COMPACT));
    AppendMenuW(m, MF_POPUP, (UINT_PTR)mo, tr(S_MENU_OPACITY));
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_POPUP, (UINT_PTR)ms, tr(S_MENU_SHOW));
    AppendMenuW(m, MF_POPUP, (UINT_PTR)mi, tr(S_MENU_INTERVAL));
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING | (cfg.tray ? MF_CHECKED : 0), IDM_TRAY, tr(S_MENU_TRAY));
    AppendMenuW(m, MF_STRING | (autostart_enabled() ? MF_CHECKED : 0), IDM_AUTOSTART,
                tr(S_MENU_AUTOSTART));
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_POPUP, (UINT_PTR)ml, tr(S_MENU_LANGUAGE));
    AppendMenuW(m, MF_STRING, IDM_RESET, tr(S_MENU_RESET));
    AppendMenuW(m, MF_STRING, IDM_ABOUT, tr(S_MENU_ABOUT));
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING, IDM_EXIT, tr(S_MENU_EXIT));

    int cmd = (int)TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, x, y, 0, hwnd, NULL);
    DestroyMenu(m);  /* destrói os submenus junto */

    if (cmd >= IDM_INTERVAL && cmd < IDM_INTERVAL + COUNT(INTERVALS)) {
        cfg.interval_ms = INTERVALS[cmd - IDM_INTERVAL];
        apply_timer(hwnd);
    } else if (cmd >= IDM_OPACITY && cmd < IDM_OPACITY + COUNT(OPACITIES)) {
        cfg.opacity = OPACITIES[cmd - IDM_OPACITY];
        apply_opacity(hwnd);
    } else if (cmd == IDM_TOPMOST) {
        cfg.topmost = !cfg.topmost;
        apply_topmost(hwnd);
    } else if (cmd == IDM_BORDERLESS) {
        cfg.borderless = !cfg.borderless;
        apply_borderless(hwnd);
    } else if (cmd == IDM_COMPACT) {
        toggle_compact(hwnd);
    } else if (cmd >= IDM_SHOW && cmd < IDM_SHOW + COUNT(SHOW_ITEMS)) {
        cfg.show ^= SHOW_ITEMS[cmd - IDM_SHOW];
        model.show = cfg.show;
        InvalidateRect(hwnd, NULL, FALSE);
    } else if (cmd == IDM_PDH) {
        cfg.show_gpu = !cfg.show_gpu;
        if (cfg.show_gpu)
            pdh_start(hwnd);
        else
            pdh_stop();
        InvalidateRect(hwnd, NULL, FALSE);
    } else if (cmd == IDM_TRAY) {
        cfg.tray = !cfg.tray;
        apply_tray(hwnd);
    } else if (cmd >= IDM_LANG && cmd < IDM_LANG + UI_LANG_COUNT) {
        cfg.lang = cmd - IDM_LANG;
        lang_set(cfg.lang);
        InvalidateRect(hwnd, NULL, FALSE);
        if (cfg.tray)
            update_tip();
    } else if (cmd == IDM_AUTOSTART) {
        autostart_set(!autostart_enabled());
        return;  /* fica no registro, não no .ini */
    } else if (cmd == IDM_RESET) {
        reset_defaults(hwnd);
        return;  /* reset_defaults já grava */
    } else if (cmd == IDM_ABOUT) {
        show_about(hwnd);
        return;
    } else if (cmd == IDM_EXIT) {
        DestroyWindow(hwnd);
        return;
    } else {
        return;  /* menu cancelado */
    }
    config_save(&cfg);
}

/* ---------- coleta ---------- */

/* Nível de alerta com histerese: sobe ao cruzar a linha e só desce quando o
 * valor recua hyst pontos abaixo dela. */
static int alert_level(float v, int warn, int crit, int hyst, int prev)
{
    if (v >= (float)crit || (prev == 2 && v > (float)(crit - hyst)))
        return 2;
    if (v >= (float)warn || (prev >= 1 && v > (float)(warn - hyst)))
        return 1;
    return 0;
}

static void on_tick(HWND hwnd)
{
    Sample s;
    collect_sample(&s, model.pdh_ready);
    model.last = s;
    ring_push(&model.cpu, s.cpu_pct);
    ring_push(&model.mem, s.mem_pct);
    model.ram_level = s.mem_total ? alert_level(s.mem_pct, cfg.ram_warn, cfg.ram_crit,
                                                cfg.mem_hyst, model.ram_level) : 0;
    model.commit_level = s.commit_limit
        ? alert_level((float)((double)s.commit_used * 100.0 / (double)s.commit_limit),
                      cfg.commit_warn, cfg.commit_crit, cfg.mem_hyst, model.commit_level)
        : 0;
    ring_push(&model.rx, s.net_rx_bps);
    ring_push(&model.tx, s.net_tx_bps);
    ring_push(&model.disk, s.disk_bps);
    ring_push(&model.disk_act, (s.flags & SAMPLE_HAS_DISK) ? s.disk_active_pct : 0.0f);
    if (model.pdh_ready)
        ring_push(&model.gpu, s.gpu_pct);
    if (cfg.tray) {
        tray_push();
        /* A dica só é atualizada com o mouse por perto: fora isso, nenhum NIM_MODIFY. */
        if (GetTickCount() - tray_hover < TIP_HOVER_MS)
            update_tip();
    }
    /* Minimizada ou oculta na bandeja: continua coletando, mas não pinta. */
    if (IsWindowVisible(hwnd) && !IsIconic(hwnd))
        InvalidateRect(hwnd, NULL, FALSE);
}

static int in_client(HWND hwnd, POINT screen_pt)
{
    RECT rc;
    ScreenToClient(hwnd, &screen_pt);
    GetClientRect(hwnd, &rc);
    return PtInRect(&rc, screen_pt);
}

/* Sem bordas: as bordas da área cliente redimensionam; o resto arrasta. */
static LRESULT hit_test(HWND hwnd, LPARAM lp)
{
    POINT pt = { (short)LOWORD(lp), (short)HIWORD(lp) };
    RECT r;
    GetWindowRect(hwnd, &r);
    int g = MulDiv(GRIP, (int)GetDpiForWindow(hwnd), 96);
    int left = pt.x < r.left + g, right = pt.x >= r.right - g;
    int top = pt.y < r.top + g, bottom = pt.y >= r.bottom - g;
    if (top && left)     return HTTOPLEFT;
    if (top && right)    return HTTOPRIGHT;
    if (bottom && left)  return HTBOTTOMLEFT;
    if (bottom && right) return HTBOTTOMRIGHT;
    if (left)   return HTLEFT;
    if (right)  return HTRIGHT;
    if (top)    return HTTOP;
    if (bottom) return HTBOTTOM;
    return HTCAPTION;
}

static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == wm_taskbar_created && msg) {
        if (cfg.tray)
            apply_tray(hwnd);
        return 0;
    }
    switch (msg) {
    case WM_CREATE: {
        render_init(GetDpiForWindow(hwnd));
        collect_init();
        wm_taskbar_created = RegisterWindowMessageW(L"TaskbarCreated");
        if (cfg.tray)
            tray_init(hwnd, WM_APP_TRAY);
        if (cfg.show_gpu)
            pdh_start(hwnd);
        else
            model.pdh_off = 1;
        apply_opacity(hwnd);
        apply_timer(hwnd);
        on_tick(hwnd);
        return 0;
    }
    case WM_APP_PDH_READY:
        pdh_loading = 0;
        if (!cfg.show_gpu) {  /* desativado enquanto a thread carregava */
            pdh_shutdown();
            return 0;
        }
        model.avail = (unsigned)wp;
        model.pdh_ready = 1;
        return 0;

    case WM_APP_SHOW:
        show_window(hwnd);
        return 0;

    case WM_APP_TRAY:
        switch (LOWORD(lp)) {
        case WM_MOUSEMOVE:
            tray_hover = GetTickCount();
            update_tip();
            break;
        case NIN_SELECT:
        case NIN_KEYSELECT:
            toggle_window(hwnd);
            break;
        case WM_CONTEXTMENU:
            /* Padrão dos menus de bandeja: sem o foreground, o menu não fecha
             * ao clicar fora; o WM_NULL evita que ele feche na 2ª abertura. */
            SetForegroundWindow(hwnd);
            show_menu(hwnd, (short)LOWORD(wp), (short)HIWORD(wp));
            PostMessageW(hwnd, WM_NULL, 0, 0);
            break;
        }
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
        LRESULT r = DefWindowProcW(hwnd, msg, wp, lp);
        if (r != HTCLIENT)
            return r;
        /* Arrastar clicando em qualquer ponto; sem bordas, as beiradas redimensionam. */
        return cfg.borderless && !IsZoomed(hwnd) ? hit_test(hwnd, lp) : HTCAPTION;
    }

    /* Como a área cliente responde HTCAPTION, o botão direito chega como clique
     * não-cliente (WM_NCRBUTTON*). Na área cliente: menu próprio; na barra de
     * título real: segue para o DefWindowProc (menu de sistema). */
    case WM_NCRBUTTONDOWN:
    case WM_NCRBUTTONUP: {
        POINT pt = { (short)LOWORD(lp), (short)HIWORD(lp) };
        if (!in_client(hwnd, pt))
            break;
        if (msg == WM_NCRBUTTONUP)
            show_menu(hwnd, pt.x, pt.y);
        return 0;
    }

    case WM_CONTEXTMENU: {
        POINT pt = { (short)LOWORD(lp), (short)HIWORD(lp) };
        if (lp == -1) {  /* teclado (Shift+F10 / tecla de menu) */
            RECT r;
            GetWindowRect(hwnd, &r);
            pt.x = r.left + 8;
            pt.y = r.top + 8;
        } else if (!in_client(hwnd, pt)) {
            break;  /* DefWindowProc mostra o menu de sistema */
        }
        show_menu(hwnd, pt.x, pt.y);
        return 0;
    }

    case WM_EXITSIZEMOVE:
        save_pos(hwnd);
        return 0;

    case WM_GETMINMAXINFO: {
        MINMAXINFO *mm = (MINMAXINFO *)lp;
        UINT dpi = GetDpiForWindow(hwnd);
        mm->ptMinTrackSize.x = MulDiv(MIN_W, (int)dpi, 96);
        mm->ptMinTrackSize.y = MulDiv(min_h(), (int)dpi, 96);
        if (cfg.borderless) {
            /* Sem bordas, maximizar cobriria o monitor inteiro (inclusive a barra
             * de tarefas): limita à área de trabalho do monitor atual. */
            MONITORINFO mi;
            mi.cbSize = sizeof mi;
            if (GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &mi)) {
                mm->ptMaxPosition.x = mi.rcWork.left - mi.rcMonitor.left;
                mm->ptMaxPosition.y = mi.rcWork.top - mi.rcMonitor.top;
                mm->ptMaxSize.x = mi.rcWork.right - mi.rcWork.left;
                mm->ptMaxSize.y = mi.rcWork.bottom - mi.rcWork.top;
            }
        }
        return 0;
    }

    case WM_DISPLAYCHANGE: {
        /* Monitor removido, resolução nova ou sessão remota: se a janela ficou
         * fora da tela, traz de volta (e grava a posição nova). */
        RECT r;
        if (!IsIconic(hwnd) && !IsZoomed(hwnd) && GetWindowRect(hwnd, &r) && fit_to_monitor(&r)) {
            SetWindowPos(hwnd, NULL, r.left, r.top, r.right - r.left, r.bottom - r.top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
            save_pos(hwnd);
        }
        break;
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
        save_pos(hwnd);
        KillTimer(hwnd, TIMER_ID);
        tray_free();
        collect_shutdown();
        if (model.pdh_ready)  /* se a thread de init ainda roda, o SO limpa na saída */
            pdh_shutdown();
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

    /* Sem IME/TSF: o app não tem campo de texto. Evita carregar a cadeia do
     * Text Input Framework (textinputframework, CoreUIComponents...): -4 MB de WS. */
    ImmDisableIME((DWORD)-1);

    /* Instância única, antes do config_load (senão as duas gravariam o .ini).
     * A 2ª instância passa o foreground para a 1ª (só quem acabou de ser
     * aberta pode), pede para mostrar a janela e sai. O handle do mutex
     * fica aberto até o processo terminar. */
    CreateMutexW(NULL, FALSE, APP_MUTEX);
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND other = FindWindowW(APP_CLASS, NULL);
        if (other) {
            DWORD pid = 0;
            GetWindowThreadProcessId(other, &pid);
            AllowSetForegroundWindow(pid);
            PostMessageW(other, WM_APP_SHOW, 0, 0);
        }
        return 0;
    }

    config_load(&cfg);
    model.compact = cfg.compact;
    model.show = cfg.show;
    lang_set(cfg.lang);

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

    /* Posição salva, trazida para dentro do monitor mais próximo se tiver
     * ficado fora da tela (ex.: o monitor onde ela estava foi desconectado). */
    int x = CW_USEDEFAULT, y = CW_USEDEFAULT, w, h;
    if (cfg.has_pos) {
        RECT saved = { cfg.x, cfg.y, cfg.x + cfg.w, cfg.y + mode_height(GetDpiForSystem()) };
        fit_to_monitor(&saved);
        x = saved.left;
        y = saved.top;
        w = saved.right - saved.left;
        h = saved.bottom - saved.top;
    } else {
        UINT dpi = GetDpiForSystem();
        w = MulDiv(DEF_W, (int)dpi, 96);
        h = MulDiv(def_h(), (int)dpi, 96);
    }

    HWND hwnd = CreateWindowExW(cfg.topmost ? WS_EX_TOPMOST : 0, APP_CLASS, APP_TITLE,
                                cfg.borderless ? STYLE_BORDERLESS : STYLE_FRAMED,
                                x, y, w, h, NULL, NULL, hinst, NULL);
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

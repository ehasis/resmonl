#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "config.h"
#include "lang.h"

#define SECTION L"resmonl"

static wchar_t ini_path[MAX_PATH];
static int     ini_portable;  /* 1 = ini_path é o .ini ao lado do .exe */

/* "<pasta do exe>\resmonl.ini" */
static int exe_ini(wchar_t *out)
{
    DWORD n = GetModuleFileNameW(NULL, out, MAX_PATH);
    if (n == 0 || n >= MAX_PATH)
        return 0;
    wchar_t *slash = wcsrchr(out, L'\\');
    if (!slash || (size_t)(slash - out) + 12 >= MAX_PATH)
        return 0;
    wcscpy(slash + 1, L"resmonl.ini");
    return 1;
}

/* "%APPDATA%\resmonl\resmonl.ini" (cria a pasta se create != 0) */
static int appdata_ini(wchar_t *out, int create)
{
    DWORD n = GetEnvironmentVariableW(L"APPDATA", out, MAX_PATH);
    if (n == 0 || n + 20 >= MAX_PATH)
        return 0;
    wcscat(out, L"\\resmonl");
    if (create)
        CreateDirectoryW(out, NULL);
    wcscat(out, L"\\resmonl.ini");
    return 1;
}

static int file_exists(const wchar_t *p)
{
    DWORD a = GetFileAttributesW(p);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

/* Lê um inteiro aceitando negativos (GetPrivateProfileIntW devolve 0 para eles). */
static int read_int(const wchar_t *key, int def, int *found)
{
    wchar_t buf[32];
    GetPrivateProfileStringW(SECTION, key, L"", buf, 32, ini_path);
    if (!buf[0])
        return def;
    if (found)
        (*found)++;
    return _wtoi(buf);
}

static int write_int(const wchar_t *key, int v)
{
    wchar_t buf[32];
    _snwprintf(buf, 32, L"%d", v);
    buf[31] = 0;
    return WritePrivateProfileStringW(SECTION, key, buf, ini_path);
}

/* Par de limites em % (1..100); fora da faixa volta ao padrão; atenção ≤ crítico. */
static void read_levels(const wchar_t *kw, const wchar_t *kc, int dw, int dc, int *w, int *c)
{
    *w = read_int(kw, dw, NULL);
    *c = read_int(kc, dc, NULL);
    if (*w < 1 || *w > 100) *w = dw;
    if (*c < 1 || *c > 100) *c = dc;
    if (*w > *c) *w = *c;
}

void config_defaults(Config *c)
{
    c->interval_ms = 1000;
    c->topmost     = 0;
    c->opacity     = 100;
    c->borderless  = 1;
    c->compact     = 0;
    c->show_gpu    = 0;
    c->show        = SHOW_ALL;
    c->tray        = 1;
    c->lang        = 0;  /* UI_LANG_AUTO */
    c->commit_warn = 80;
    c->commit_crit = 90;
    c->ram_warn    = 90;
    c->ram_crit    = 95;
    c->mem_hyst    = 5;
    c->has_pos     = 0;
    c->x = c->y = c->w = c->h = c->hc = 0;
}

void config_load(Config *c)
{
    Config d;
    config_defaults(&d);

    /* .ini ao lado do exe só se ele já existir; senão, o do %APPDATA% (criado
     * no primeiro config_save). */
    ini_portable = exe_ini(ini_path) && file_exists(ini_path);
    if (!ini_portable && !appdata_ini(ini_path, 0))
        ini_path[0] = 0;

    c->interval_ms = read_int(L"Interval", d.interval_ms, NULL);
    if (c->interval_ms != 500 && c->interval_ms != 1000 &&
        c->interval_ms != 2000 && c->interval_ms != 5000)
        c->interval_ms = d.interval_ms;

    c->topmost    = read_int(L"TopMost", d.topmost, NULL) != 0;
    c->borderless = read_int(L"Borderless", d.borderless, NULL) != 0;
    c->compact    = read_int(L"Compact", d.compact, NULL) != 0;
    /* ShowGpu substituiu UsePdh (2026-12-06): o nome antigo ainda é lido se o
     * novo não existir, e some do .ini no próximo config_save. */
    c->show_gpu   = read_int(L"ShowGpu", read_int(L"UsePdh", d.show_gpu, NULL), NULL) != 0;
    c->show = (read_int(L"ShowCpu", 1, NULL) ? SHOW_CPU : 0) |
              (read_int(L"ShowMemory", 1, NULL) ? SHOW_MEM : 0) |
              (read_int(L"ShowDisk", 1, NULL) ? SHOW_DISK : 0) |
              (read_int(L"ShowNetwork", 1, NULL) ? SHOW_NET : 0);
    if (!c->show && !c->show_gpu)
        c->show = SHOW_CPU;
    c->tray       = read_int(L"Tray", d.tray, NULL) != 0;
    wchar_t code[16];
    GetPrivateProfileStringW(SECTION, L"Language", L"auto", code, 16, ini_path);
    c->lang = lang_from_code(code);
    c->opacity    = read_int(L"Opacity", d.opacity, NULL);
    if (c->opacity < 40)  c->opacity = 40;
    if (c->opacity > 100) c->opacity = 100;

    read_levels(L"CommitWarn", L"CommitCrit", d.commit_warn, d.commit_crit,
                &c->commit_warn, &c->commit_crit);
    read_levels(L"RamWarn", L"RamCrit", d.ram_warn, d.ram_crit, &c->ram_warn, &c->ram_crit);
    c->mem_hyst = read_int(L"MemHysteresis", d.mem_hyst, NULL);
    if (c->mem_hyst < 0 || c->mem_hyst > 20) c->mem_hyst = d.mem_hyst;

    int found = 0;
    c->x = read_int(L"X", 0, &found);
    c->y = read_int(L"Y", 0, &found);
    c->w = read_int(L"W", 0, &found);
    c->h = read_int(L"H", 0, &found);
    c->has_pos = found == 4 && c->w > 0 && c->h > 0;
    c->hc = read_int(L"HCompact", 0, NULL);
    if (c->hc < 0) c->hc = 0;
}

static int write_all(const Config *c)
{
    return write_int(L"Interval", c->interval_ms) &&
           write_int(L"TopMost", c->topmost) &&
           write_int(L"Opacity", c->opacity) &&
           write_int(L"Borderless", c->borderless) &&
           write_int(L"Compact", c->compact) &&
           write_int(L"ShowGpu", c->show_gpu) &&
           (WritePrivateProfileStringW(SECTION, L"UsePdh", NULL, ini_path), 1) &&
           write_int(L"ShowCpu", (c->show & SHOW_CPU) != 0) &&
           write_int(L"ShowMemory", (c->show & SHOW_MEM) != 0) &&
           write_int(L"ShowDisk", (c->show & SHOW_DISK) != 0) &&
           write_int(L"ShowNetwork", (c->show & SHOW_NET) != 0) &&
           write_int(L"Tray", c->tray) &&
           WritePrivateProfileStringW(SECTION, L"Language", lang_code(c->lang), ini_path) &&
           write_int(L"CommitWarn", c->commit_warn) &&
           write_int(L"CommitCrit", c->commit_crit) &&
           write_int(L"RamWarn", c->ram_warn) &&
           write_int(L"RamCrit", c->ram_crit) &&
           write_int(L"MemHysteresis", c->mem_hyst) &&
           (!c->has_pos ||
            (write_int(L"X", c->x) && write_int(L"Y", c->y) &&
             write_int(L"W", c->w) && write_int(L"H", c->h))) &&
           (!c->hc || write_int(L"HCompact", c->hc));
}

void config_save(const Config *c)
{
    if (ini_portable && write_all(c))
        return;
    /* %APPDATA% (cria a pasta), ou pasta do exe sem permissão de escrita. */
    ini_portable = 0;
    if (appdata_ini(ini_path, 1))
        write_all(c);
}

/* rexmon-probe: ferramenta de console para validar os coletores (Fase 1).
 * Uso: rexmon-probe [amostras=10] [intervalo_ms=1000]
 * Imprime cada amostra, o custo de cada coletor em µs e os private bytes. */
#include <windows.h>
#include <psapi.h>
#include <stdio.h>
#include <stdlib.h>
#include "collect/collect.h"

static LARGE_INTEGER freq;

static double now_us(void)
{
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart * 1e6 / (double)freq.QuadPart;
}

static double private_kb(void)
{
    PROCESS_MEMORY_COUNTERS_EX pmc;
    pmc.cb = sizeof pmc;
    if (!GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS *)&pmc, sizeof pmc))
        return 0.0;
    return (double)pmc.PrivateUsage / 1024.0;
}

static const char *rate(float bps, char *out, size_t n)
{
    if (bps >= 1024.0f * 1024.0f)
        snprintf(out, n, "%6.2f MB/s", bps / (1024.0f * 1024.0f));
    else
        snprintf(out, n, "%6.1f KB/s", bps / 1024.0f);
    return out;
}

int main(int argc, char **argv)
{
    int   count    = argc > 1 ? atoi(argv[1]) : 10;
    DWORD interval = argc > 2 ? (DWORD)atoi(argv[2]) : 1000;
    QueryPerformanceFrequency(&freq);
    const double GB = 1024.0 * 1024.0 * 1024.0;

    double pb0 = private_kb();
    double t0 = now_us();
    collect_init();
    unsigned avail = pdh_init();
    double t_init = now_us() - t0;
    double pb1 = private_kb();

    printf("init: %.0f us | disco=%s gpu=%s vram=%s\n", t_init,
           (avail & SAMPLE_HAS_DISK) ? "ok" : "n/d",
           (avail & SAMPLE_HAS_GPU) ? "ok" : "n/d",
           (avail & SAMPLE_HAS_VRAM) ? "ok" : "n/d");
    printf("private bytes: %.0f KB antes do init, %.0f KB depois (+%.0f KB)\n\n",
           pb0, pb1, pb1 - pb0);

    double sum_us[4] = {0}, max_total = 0.0;
    for (int i = 1; i <= count; i++) {
        Sleep(interval);
        Sample s = {0};
        double a = now_us(); cpu_sample(&s);
        double b = now_us(); mem_sample(&s);
        double c = now_us(); net_sample(&s);
        double d = now_us(); pdh_sample(&s);
        double e = now_us();
        double us[4] = { b - a, c - b, d - c, e - d };
        double total = e - a;
        for (int k = 0; k < 4; k++) sum_us[k] += us[k];
        if (total > max_total) max_total = total;

        char r1[24], r2[24], r3[24];
        printf("#%-3d CPU %5.1f%% | MEM %5.1f%% (%.1f/%.1f GB) | DSK %s act %5.1f%% | "
               "NET v%s ^%s | GPU %5.1f%% VRAM %.2f GB | us cpu %.0f mem %.0f net %.0f pdh %.0f\n",
               i, s.cpu_pct, s.mem_pct, s.mem_used / GB, s.mem_total / GB,
               rate(s.disk_bps, r1, sizeof r1), s.disk_active_pct,
               rate(s.net_rx_bps, r2, sizeof r2), rate(s.net_tx_bps, r3, sizeof r3),
               s.gpu_pct, s.vram_used / GB, us[0], us[1], us[2], us[3]);
        fflush(stdout);
    }

    if (count > 0) {
        printf("\ncusto medio (us): cpu %.0f | mem %.0f | net %.0f | pdh %.0f | total %.0f (max %.0f)\n",
               sum_us[0] / count, sum_us[1] / count, sum_us[2] / count, sum_us[3] / count,
               (sum_us[0] + sum_us[1] + sum_us[2] + sum_us[3]) / count, max_total);
    }
    printf("private bytes final: %.0f KB\n", private_kb());
    collect_shutdown();
    return 0;
}

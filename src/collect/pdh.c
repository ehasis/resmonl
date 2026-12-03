/* Disco e GPU via PDH: uma única query.
 *
 * - Sempre PdhAddEnglishCounterW: os nomes localizados (pt-BR) quebram PdhAddCounterW.
 * - GPU: \GPU Engine(*) tem uma instância por processo × engine. A utilização de
 *   um engine é a soma dos processos; o % da GPU é o máximo entre engines
 *   (mesma regra do Task Manager). Com várias GPUs, vale o máximo entre todas.
 * - O buffer dos arrays cresce sob demanda (só cresce) e é reutilizado. */
#include <windows.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <wchar.h>
#include "collect.h"

#define GPU_MAX_ENG 128
#define GPU_KEY_LEN 64

typedef struct {
    wchar_t key[GPU_KEY_LEN];  /* "_luid_0x..._0x..._phys_N_eng_M" */
    double  sum;
} Engine;

static PDH_HQUERY   query;
static PDH_HCOUNTER c_disk_bytes, c_disk_idle, c_gpu_util, c_gpu_mem;
static unsigned     avail;
static BYTE        *buf;
static DWORD        buf_cap;
static Engine       eng[GPU_MAX_ENG];

static int add(LPCWSTR path, PDH_HCOUNTER *c)
{
    return PdhAddEnglishCounterW(query, path, 0, c) == ERROR_SUCCESS;
}

unsigned pdh_init(void)
{
    avail = 0;
    if (PdhOpenQueryW(NULL, 0, &query) != ERROR_SUCCESS)
        return 0;

    int d1 = add(L"\\PhysicalDisk(_Total)\\Disk Bytes/sec", &c_disk_bytes);
    int d2 = add(L"\\PhysicalDisk(_Total)\\% Idle Time", &c_disk_idle);
    if (d1 && d2)
        avail |= SAMPLE_HAS_DISK;
    if (add(L"\\GPU Engine(*)\\Utilization Percentage", &c_gpu_util))
        avail |= SAMPLE_HAS_GPU;
    if (add(L"\\GPU Adapter Memory(*)\\Dedicated Usage", &c_gpu_mem))
        avail |= SAMPLE_HAS_VRAM;

    /* Contadores de taxa precisam de duas coletas: esta é a primeira. */
    PdhCollectQueryData(query);
    return avail;
}

void pdh_shutdown(void)
{
    if (query) {
        PdhCloseQuery(query);
        query = NULL;
    }
    if (buf) {
        HeapFree(GetProcessHeap(), 0, buf);
        buf = NULL;
        buf_cap = 0;
    }
}

static int value(PDH_HCOUNTER c, double *out)
{
    PDH_FMT_COUNTERVALUE v;
    if (PdhGetFormattedCounterValue(c, PDH_FMT_DOUBLE | PDH_FMT_NOCAP100, NULL, &v) != ERROR_SUCCESS)
        return 0;
    if (v.CStatus != PDH_CSTATUS_VALID_DATA && v.CStatus != PDH_CSTATUS_NEW_DATA)
        return 0;
    *out = v.doubleValue;
    return 1;
}

static PDH_FMT_COUNTERVALUE_ITEM_W *array(PDH_HCOUNTER c, DWORD fmt, DWORD *count)
{
    for (int attempt = 0; attempt < 3; attempt++) {
        DWORD size = buf_cap;
        *count = 0;
        PDH_STATUS st = PdhGetFormattedCounterArrayW(c, fmt, &size, count,
                                                     (PDH_FMT_COUNTERVALUE_ITEM_W *)buf);
        if (st == ERROR_SUCCESS)
            return (PDH_FMT_COUNTERVALUE_ITEM_W *)buf;
        if (st != (PDH_STATUS)PDH_MORE_DATA)
            return NULL;
        /* Cresce com folga de 50% para absorver processos novos. */
        DWORD cap = size + size / 2;
        BYTE *nb = buf ? HeapReAlloc(GetProcessHeap(), 0, buf, cap)
                       : HeapAlloc(GetProcessHeap(), 0, cap);
        if (!nb)
            return NULL;
        buf = nb;
        buf_cap = cap;
    }
    return NULL;
}

static float gpu_util(void)
{
    DWORD n;
    PDH_FMT_COUNTERVALUE_ITEM_W *it = array(c_gpu_util, PDH_FMT_DOUBLE | PDH_FMT_NOCAP100, &n);
    if (!it)
        return 0.0f;

    int ne = 0;
    for (DWORD i = 0; i < n; i++) {
        if (it[i].FmtValue.CStatus != PDH_CSTATUS_VALID_DATA &&
            it[i].FmtValue.CStatus != PDH_CSTATUS_NEW_DATA)
            continue;
        double v = it[i].FmtValue.doubleValue;
        if (v <= 0.0)
            continue;
        /* "pid_X_luid_A_B_phys_P_eng_E_engtype_T" -> chave "_luid_A_B_phys_P_eng_E" */
        const wchar_t *k = wcsstr(it[i].szName, L"_luid_");
        const wchar_t *e = k ? wcsstr(k, L"_engtype_") : NULL;
        if (!e || e - k >= GPU_KEY_LEN)
            continue;
        size_t len = (size_t)(e - k);

        int j = 0;
        while (j < ne && !(wcsncmp(eng[j].key, k, len) == 0 && eng[j].key[len] == 0))
            j++;
        if (j == ne) {
            if (ne == GPU_MAX_ENG)
                continue;
            wmemcpy(eng[j].key, k, len);
            eng[j].key[len] = 0;
            eng[j].sum = 0.0;
            ne++;
        }
        eng[j].sum += v;
    }

    double mx = 0.0;
    for (int j = 0; j < ne; j++)
        if (eng[j].sum > mx)
            mx = eng[j].sum;
    return (float)(mx > 100.0 ? 100.0 : mx);
}

static uint64_t gpu_vram(void)
{
    DWORD n;
    PDH_FMT_COUNTERVALUE_ITEM_W *it = array(c_gpu_mem, PDH_FMT_LARGE, &n);
    uint64_t sum = 0;
    if (!it)
        return 0;
    for (DWORD i = 0; i < n; i++)
        if (it[i].FmtValue.CStatus == PDH_CSTATUS_VALID_DATA ||
            it[i].FmtValue.CStatus == PDH_CSTATUS_NEW_DATA)
            sum += (uint64_t)it[i].FmtValue.largeValue;
    return sum;
}

void pdh_sample(Sample *s)
{
    s->disk_bps = s->disk_active_pct = s->gpu_pct = 0.0f;
    s->vram_used = 0;
    s->flags = avail;
    if (!query || PdhCollectQueryData(query) != ERROR_SUCCESS)
        return;

    if (avail & SAMPLE_HAS_DISK) {
        double bps, idle;
        if (value(c_disk_bytes, &bps))
            s->disk_bps = (float)bps;
        if (value(c_disk_idle, &idle)) {
            double act = 100.0 - (idle > 100.0 ? 100.0 : idle);
            s->disk_active_pct = (float)(act < 0.0 ? 0.0 : act);
        }
    }
    if (avail & SAMPLE_HAS_GPU)
        s->gpu_pct = gpu_util();
    if (avail & SAMPLE_HAS_VRAM)
        s->vram_used = gpu_vram();
}

/* Disco sem PDH: IOCTL_DISK_PERFORMANCE em cada \\.\PhysicalDriveN.
 *
 * - Só discos internos da máquina: barramento SATA/ATA/NVMe/SAS/SCSI/RAID/UFS/SCM
 *   e sem mídia removível. Ficam de fora USB/1394/SD/MMC (removíveis),
 *   iSCSI/Fibre (rede/SAN) e Virtual/FileBackedVirtual/Spaces (VHD, Storage Spaces).
 * - Abre com acesso 0 (sem leitura/escrita): os dois IOCTLs usados são
 *   FILE_ANY_ACCESS, então não exigem administrador.
 * - Os handles ficam abertos; a lista é refeita a cada DISK_REFRESH amostras
 *   ou quando um disco falha. O delta é calculado por disco (número do drive).
 * - bytes/s = soma dos discos; % ativo = média de (1 - Δidle/Δquery), como o
 *   _Total do PDH. */
#include <windows.h>
#include <winioctl.h>
#include <string.h>
#include "collect.h"

#define DISK_MAX     16
#define DISK_SCAN    32  /* PhysicalDrive0..31 (a numeração pode ter buracos) */
#define DISK_REFRESH 60

typedef struct {
    HANDLE   h;
    int      num;
    uint64_t bytes, idle, query;
    int      primed;
} Disk;

static Disk disks[DISK_MAX];
static int  n_disks;
static int  since_refresh = DISK_REFRESH;  /* força a enumeração na 1ª chamada */

static HANDLE open_drive(int num)
{
    wchar_t path[32];
    wsprintfW(path, L"\\\\.\\PhysicalDrive%d", num);
    return CreateFileW(path, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                       OPEN_EXISTING, 0, NULL);
}

/* Preenche bus/removable/model; retorna 0 se a consulta falhar. */
static int query_device(HANDLE h, int *bus, int *removable, char *model, int model_len)
{
    STORAGE_PROPERTY_QUERY q;
    BYTE buf[1024];
    DWORD got;
    memset(&q, 0, sizeof q);
    q.PropertyId = StorageDeviceProperty;
    q.QueryType  = PropertyStandardQuery;
    if (!DeviceIoControl(h, IOCTL_STORAGE_QUERY_PROPERTY, &q, sizeof q, buf, sizeof buf, &got, NULL) ||
        got < sizeof(STORAGE_DEVICE_DESCRIPTOR))
        return 0;
    const STORAGE_DEVICE_DESCRIPTOR *d = (const STORAGE_DEVICE_DESCRIPTOR *)buf;
    *bus = (int)d->BusType;
    *removable = d->RemovableMedia ? 1 : 0;
    if (model) {
        model[0] = 0;
        if (d->ProductIdOffset && d->ProductIdOffset < got) {
            lstrcpynA(model, (const char *)buf + d->ProductIdOffset, model_len);
            for (int i = lstrlenA(model) - 1; i >= 0 && model[i] == ' '; i--)
                model[i] = 0;  /* tira espaços à direita */
        }
    }
    return 1;
}

static int bus_ok(int bus)
{
    switch (bus) {
    case BusTypeAta: case BusTypeSata: case BusTypeNvme: case BusTypeSas:
    case BusTypeScsi: case BusTypeRAID: case BusTypeUfs: case BusTypeSCM:
        return 1;
    default:  /* Usb, 1394, Sd, Mmc, iScsi, Fibre, Virtual, FileBackedVirtual, Spaces, ... */
        return 0;
    }
}

static int read_perf(HANDLE h, uint64_t *bytes, uint64_t *idle, uint64_t *query)
{
    DISK_PERFORMANCE p;
    DWORD got;
    if (!DeviceIoControl(h, IOCTL_DISK_PERFORMANCE, NULL, 0, &p, sizeof p, &got, NULL))
        return 0;
    *bytes = (uint64_t)p.BytesRead.QuadPart + (uint64_t)p.BytesWritten.QuadPart;
    *idle  = (uint64_t)p.IdleTime.QuadPart;
    *query = (uint64_t)p.QueryTime.QuadPart;
    return 1;
}

void disk_shutdown(void)
{
    for (int i = 0; i < n_disks; i++)
        CloseHandle(disks[i].h);
    n_disks = 0;
    since_refresh = DISK_REFRESH;
}

static void enumerate(void)
{
    Disk next[DISK_MAX];
    int nn = 0;
    for (int num = 0; num < DISK_SCAN && nn < DISK_MAX; num++) {
        /* Reaproveita o handle e os contadores de um disco já conhecido. */
        int j = 0;
        while (j < n_disks && disks[j].num != num)
            j++;
        if (j < n_disks) {
            uint64_t b, i, q;
            HANDLE old = disks[j].h;
            disks[j].h = INVALID_HANDLE_VALUE;  /* não fechar no laço final */
            if (read_perf(old, &b, &i, &q)) {
                next[nn++] = disks[j];
                next[nn - 1].h = old;
                continue;
            }
            CloseHandle(old);  /* handle morto: tenta reabrir abaixo */
        }
        HANDLE h = open_drive(num);
        if (h == INVALID_HANDLE_VALUE)
            continue;
        int bus, rem;
        uint64_t b, i, q;
        if (!query_device(h, &bus, &rem, NULL, 0) || rem || !bus_ok(bus) || !read_perf(h, &b, &i, &q)) {
            CloseHandle(h);
            continue;
        }
        next[nn++] = (Disk){ h, num, 0, 0, 0, 0 };
    }
    /* Fecha os que sumiram. */
    for (int j = 0; j < n_disks; j++)
        if (disks[j].h != INVALID_HANDLE_VALUE)
            CloseHandle(disks[j].h);
    memcpy(disks, next, sizeof(Disk) * (size_t)nn);
    n_disks = nn;
    since_refresh = 0;
}

void disk_sample(Sample *s)
{
    s->disk_bps = s->disk_active_pct = 0.0f;
    if (since_refresh >= DISK_REFRESH)
        enumerate();
    else
        since_refresh++;

    double bps = 0.0, active = 0.0;
    int n_active = 0;
    for (int j = 0; j < n_disks; j++) {
        Disk *d = &disks[j];
        uint64_t b, i, q;
        if (!read_perf(d->h, &b, &i, &q)) {
            d->primed = 0;
            since_refresh = DISK_REFRESH;  /* disco sumiu: reenumera na próxima */
            continue;
        }
        if (d->primed && q > d->query && b >= d->bytes && i >= d->idle) {
            double dq = (double)(q - d->query);         /* 100 ns */
            double di = (double)(i - d->idle);
            bps += (double)(b - d->bytes) / (dq * 1e-7);
            double a = 1.0 - di / dq;
            active += a < 0.0 ? 0.0 : (a > 1.0 ? 1.0 : a);
            n_active++;
        }
        d->bytes = b;
        d->idle = i;
        d->query = q;
        d->primed = 1;
    }
    s->disk_bps = (float)bps;
    s->disk_active_pct = n_active ? (float)(active * 100.0 / n_active) : 0.0f;
    if (n_disks)
        s->flags |= SAMPLE_HAS_DISK;
}

/* Diagnóstico (probe): lista todos os PhysicalDrive e diz se entram ou não. */
void disk_dump(void (*cb)(int num, int bus, int removable, int perf_ok, int accepted, const char *model))
{
    for (int num = 0; num < DISK_SCAN; num++) {
        HANDLE h = open_drive(num);
        if (h == INVALID_HANDLE_VALUE)
            continue;
        int bus = -1, rem = 0;
        char model[64];
        uint64_t b, i, q;
        int ok_q = query_device(h, &bus, &rem, model, sizeof model);
        int ok_p = read_perf(h, &b, &i, &q);
        cb(num, bus, rem, ok_p, ok_q && !rem && bus_ok(bus) && ok_p, ok_q ? model : "?");
        CloseHandle(h);
    }
}

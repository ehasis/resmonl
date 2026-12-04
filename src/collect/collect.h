/* Coletores de métricas: uma amostra agregada por recurso. */
#ifndef RESMONL_COLLECT_H
#define RESMONL_COLLECT_H

#include <stdint.h>

/* Bits de Sample.flags: recursos que podem não existir na máquina.
 * DISK vem do disk.c (IOCTL); GPU e VRAM, do PDH. */
enum {
    SAMPLE_HAS_DISK = 1u << 0,
    SAMPLE_HAS_GPU  = 1u << 1,
    SAMPLE_HAS_VRAM = 1u << 2,
};

typedef struct Sample {
    float    cpu_pct;          /* 0..100 */
    float    mem_pct;          /* 0..100 */
    uint64_t mem_used;         /* bytes */
    uint64_t mem_total;        /* bytes */
    uint64_t commit_used;      /* bytes: memória comprometida (commit charge) */
    uint64_t commit_limit;     /* bytes: limite de commit (RAM + pagefile atual) */
    float    disk_bps;         /* bytes/s (leitura + escrita, discos internos) */
    float    disk_active_pct;  /* 0..100 (média de 1 - Δidle/Δquery dos discos internos) */
    float    net_rx_bps;       /* bytes/s recebidos (interfaces físicas) */
    float    net_tx_bps;       /* bytes/s enviados */
    float    gpu_pct;          /* 0..100 (máx. entre engines, como o Task Manager) */
    uint64_t vram_used;        /* bytes (dedicada, soma dos adaptadores) */
    unsigned flags;            /* SAMPLE_HAS_* */
} Sample;

/* API agregada (usada pelo app).
 * pdh_init() (GPU/VRAM) é separado: demora cerca de 2 s e pode rodar em outra
 * thread. Só passe with_pdh=1 depois que pdh_init() retornar; pdh_shutdown()
 * fecha o PDH à parte. */
void     collect_init(void);                       /* prepara CPU, rede e disco */
void     collect_sample(Sample *s, int with_pdh);  /* preenche s por completo */
void     collect_shutdown(void);                   /* fecha os handles de disco */

/* Módulos individuais (usados pelo probe para medir o custo de cada um). */
void     cpu_sample(Sample *s);
void     mem_sample(Sample *s);
void     net_sample(Sample *s);
void     disk_sample(Sample *s);   /* IOCTL_DISK_PERFORMANCE (sem PDH) */
void     disk_shutdown(void);
void     disk_dump(void (*cb)(int num, int bus, int removable, int perf_ok, int accepted, const char *model));
unsigned pdh_init(void);
void     pdh_sample(Sample *s);
void     pdh_shutdown(void);

#endif

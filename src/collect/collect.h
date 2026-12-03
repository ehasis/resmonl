/* Coletores de métricas: uma amostra agregada por recurso. */
#ifndef REXMON_COLLECT_H
#define REXMON_COLLECT_H

#include <stdint.h>

/* Bits de Sample.flags: recursos que podem não existir na máquina. */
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
    float    disk_bps;         /* bytes/s (leitura + escrita, todos os discos) */
    float    disk_active_pct;  /* 0..100 (100 - %Idle de _Total) */
    float    net_rx_bps;       /* bytes/s recebidos (interfaces físicas) */
    float    net_tx_bps;       /* bytes/s enviados */
    float    gpu_pct;          /* 0..100 (máx. entre engines, como o Task Manager) */
    uint64_t vram_used;        /* bytes (dedicada, soma dos adaptadores) */
    unsigned flags;            /* SAMPLE_HAS_* */
} Sample;

/* API agregada (usada pelo app). */
unsigned collect_init(void);          /* retorna os SAMPLE_HAS_* disponíveis */
void     collect_sample(Sample *s);   /* preenche s por completo */
void     collect_shutdown(void);

/* Módulos individuais (usados pelo probe para medir o custo de cada um). */
void     cpu_sample(Sample *s);
void     mem_sample(Sample *s);
void     net_sample(Sample *s);
unsigned pdh_init(void);
void     pdh_sample(Sample *s);
void     pdh_shutdown(void);

#endif

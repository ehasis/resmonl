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

/* API agregada (usada pelo app).
 * pdh_init() é separado: demora cerca de 2 s e pode rodar em outra thread.
 * Só passe with_pdh=1 depois que pdh_init() retornar. */
void     collect_init(void);                       /* prepara CPU e rede */
void     collect_sample(Sample *s, int with_pdh);  /* preenche s por completo */
void     collect_shutdown(void);                   /* só depois de pdh_init() */

/* Módulos individuais (usados pelo probe para medir o custo de cada um). */
void     cpu_sample(Sample *s);
void     mem_sample(Sample *s);
void     net_sample(Sample *s);
unsigned pdh_init(void);
void     pdh_sample(Sample *s);
void     pdh_shutdown(void);

#endif

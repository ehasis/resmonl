/* Buffer circular de tamanho fixo para o histórico de cada série. */
#ifndef RESMONL_RING_H
#define RESMONL_RING_H

#define RING_N 120

typedef struct {
    float v[RING_N];
    int   head;   /* próxima posição de escrita */
    int   count;  /* amostras válidas (≤ RING_N) */
} Ring;

static inline void ring_push(Ring *r, float x)
{
    r->v[r->head] = x;
    r->head = (r->head + 1) % RING_N;
    if (r->count < RING_N)
        r->count++;
}

/* i = 0 é a amostra mais antiga; i = count-1, a mais recente. */
static inline float ring_get(const Ring *r, int i)
{
    int start = (r->head - r->count + RING_N) % RING_N;
    return r->v[(start + i) % RING_N];
}

static inline float ring_max(const Ring *r)
{
    float m = 0.0f;
    for (int i = 0; i < r->count; i++)
        if (r->v[i] > m)
            m = r->v[i];
    return m;
}

#endif

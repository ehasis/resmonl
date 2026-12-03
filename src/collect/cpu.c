/* CPU total via GetSystemTimes (delta entre chamadas, sem PDH). */
#include <windows.h>
#include "collect.h"

static uint64_t prev_idle, prev_total;
static int primed;

static uint64_t ft_u64(FILETIME f)
{
    return ((uint64_t)f.dwHighDateTime << 32) | f.dwLowDateTime;
}

void cpu_sample(Sample *s)
{
    FILETIME fi, fk, fu;
    s->cpu_pct = 0.0f;
    if (!GetSystemTimes(&fi, &fk, &fu))
        return;

    /* O tempo de kernel já inclui o idle. */
    uint64_t idle  = ft_u64(fi);
    uint64_t total = ft_u64(fk) + ft_u64(fu);

    if (primed) {
        uint64_t di = idle - prev_idle;
        uint64_t dt = total - prev_total;
        if (dt > 0 && di <= dt)
            s->cpu_pct = (float)((double)(dt - di) * 100.0 / (double)dt);
    }
    prev_idle  = idle;
    prev_total = total;
    primed     = 1;
}

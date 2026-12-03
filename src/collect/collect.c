/* Orquestra os coletores. CPU, memória, rede e disco são baratos e sempre ativos.
 * O PDH (só GPU/VRAM) é iniciado à parte (pdh_init) porque demora cerca de 2 s:
 * o app o chama numa thread de init e só passa with_pdh=1 depois. */
#include <string.h>
#include "collect.h"

void collect_init(void)
{
    Sample tmp;
    memset(&tmp, 0, sizeof tmp);
    /* Prepara os coletores por delta para que a 1ª amostra real já seja válida. */
    cpu_sample(&tmp);
    net_sample(&tmp);
    disk_sample(&tmp);
}

void collect_sample(Sample *s, int with_pdh)
{
    memset(s, 0, sizeof *s);
    cpu_sample(s);
    mem_sample(s);
    net_sample(s);
    disk_sample(s);
    if (with_pdh)
        pdh_sample(s);
}

void collect_shutdown(void)
{
    disk_shutdown();
}

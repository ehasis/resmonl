/* Orquestra os coletores. */
#include <string.h>
#include "collect.h"

unsigned collect_init(void)
{
    Sample tmp;
    unsigned avail = pdh_init();
    /* "Prepara" os coletores por delta para que a 1ª amostra real já seja válida. */
    cpu_sample(&tmp);
    net_sample(&tmp);
    return avail;
}

void collect_sample(Sample *s)
{
    memset(s, 0, sizeof *s);
    cpu_sample(s);
    mem_sample(s);
    net_sample(s);
    pdh_sample(s);
}

void collect_shutdown(void)
{
    pdh_shutdown();
}

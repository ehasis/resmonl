/* Memória física e commit via GlobalMemoryStatusEx (ullTotalPageFile é o
 * limite de commit, não o tamanho do pagefile). */
#include <windows.h>
#include "collect.h"

void mem_sample(Sample *s)
{
    MEMORYSTATUSEX ms;
    ms.dwLength = sizeof ms;
    if (!GlobalMemoryStatusEx(&ms) || ms.ullTotalPhys == 0) {
        s->mem_pct = 0.0f;
        s->mem_used = s->mem_total = 0;
        s->commit_used = s->commit_limit = 0;
        return;
    }
    s->mem_total = ms.ullTotalPhys;
    s->mem_used  = ms.ullTotalPhys - ms.ullAvailPhys;
    s->mem_pct   = (float)((double)s->mem_used * 100.0 / (double)s->mem_total);
    s->commit_limit = ms.ullTotalPageFile;
    s->commit_used  = ms.ullTotalPageFile - ms.ullAvailPageFile;
}

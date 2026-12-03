/* Rede: soma de bytes rx/tx das interfaces físicas ativas.
 *
 * - A lista de interfaces vem de GetIfTable2 (que aloca), mas só a cada
 *   NET_REFRESH amostras ou quando uma interface some/cai.
 * - Nas demais amostras, GetIfEntry2 por interface (sem alocação).
 * - O delta é calculado por interface: entrar ou sair uma NIC não gera picos.
 * - Filtro: HardwareInterface && !FilterInterface && Up && !loopback, para não
 *   contar a mesma coisa duas vezes via VPN, vSwitch do Hyper-V ou filtros WFP/LWF. */
#include <winsock2.h>
#include <ws2ipdef.h>   /* necessário antes de iphlpapi.h para expor MIB_IF_ROW2 (netioapi) */
#include <windows.h>
#include <iphlpapi.h>
#include <string.h>
#include "collect.h"

#define NET_MAX_IF  16
#define NET_REFRESH 30

typedef struct {
    NET_IFINDEX idx;
    uint64_t    rx, tx;
    int         primed;
} NetIf;

static NetIf ifs[NET_MAX_IF];
static int   n_ifs;
static int   since_refresh = NET_REFRESH;  /* força a enumeração na 1ª chamada */
static LARGE_INTEGER prev_t, freq;

static int row_ok(const MIB_IF_ROW2 *r)
{
    return r->InterfaceAndOperStatusFlags.HardwareInterface &&
           !r->InterfaceAndOperStatusFlags.FilterInterface &&
           r->Type != IF_TYPE_SOFTWARE_LOOPBACK &&
           r->OperStatus == IfOperStatusUp;
}

static void account(NetIf *e, uint64_t rx, uint64_t tx, uint64_t *drx, uint64_t *dtx)
{
    /* Contador menor que o anterior = reset da NIC: descarta o delta. */
    if (e->primed && rx >= e->rx && tx >= e->tx) {
        *drx += rx - e->rx;
        *dtx += tx - e->tx;
    }
    e->rx = rx;
    e->tx = tx;
    e->primed = 1;
}

static void enumerate(uint64_t *drx, uint64_t *dtx)
{
    MIB_IF_TABLE2 *t = NULL;
    since_refresh = 0;
    if (GetIfTable2(&t) != NO_ERROR)
        return;

    NetIf next[NET_MAX_IF];
    int nn = 0;
    for (ULONG i = 0; i < t->NumEntries && nn < NET_MAX_IF; i++) {
        const MIB_IF_ROW2 *r = &t->Table[i];
        if (!row_ok(r))
            continue;
        NetIf e = { r->InterfaceIndex, 0, 0, 0 };
        for (int j = 0; j < n_ifs; j++)
            if (ifs[j].idx == e.idx) { e = ifs[j]; break; }
        account(&e, r->InOctets, r->OutOctets, drx, dtx);
        next[nn++] = e;
    }
    FreeMibTable(t);
    memcpy(ifs, next, sizeof(NetIf) * (size_t)nn);
    n_ifs = nn;
}

void net_sample(Sample *s)
{
    uint64_t drx = 0, dtx = 0;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (!freq.QuadPart)
        QueryPerformanceFrequency(&freq);

    if (since_refresh >= NET_REFRESH) {
        enumerate(&drx, &dtx);
    } else {
        since_refresh++;
        for (int j = 0; j < n_ifs; j++) {
            MIB_IF_ROW2 r;
            memset(&r, 0, sizeof r);
            r.InterfaceIndex = ifs[j].idx;
            if (GetIfEntry2(&r) != NO_ERROR || r.OperStatus != IfOperStatusUp) {
                ifs[j].primed = 0;
                since_refresh = NET_REFRESH;  /* reenumera na próxima amostra */
                continue;
            }
            account(&ifs[j], r.InOctets, r.OutOctets, &drx, &dtx);
        }
    }

    double dt = prev_t.QuadPart
              ? (double)(now.QuadPart - prev_t.QuadPart) / (double)freq.QuadPart
              : 0.0;
    prev_t = now;
    s->net_rx_bps = dt > 0.0 ? (float)((double)drx / dt) : 0.0f;
    s->net_tx_bps = dt > 0.0 ? (float)((double)dtx / dt) : 0.0f;
}

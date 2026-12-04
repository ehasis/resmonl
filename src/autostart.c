#include <windows.h>
#include "autostart.h"

#define RUN_KEY      L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
/* Onde o Gerenciador de Tarefas (aba Inicializar) guarda o "Desabilitado":
 * 12 bytes por valor; o primeiro byte é par quando habilitado (02/06) e ímpar
 * quando desabilitado (03/07). Não é documentado, mas é estável desde o Windows 8. */
#define APPROVED_KEY L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run"
#define VALUE_NAME   L"resmonl"

/* "<caminho do exe>" entre aspas (o caminho pode ter espaços). */
static int run_command(wchar_t *out, DWORD n)
{
    DWORD len = GetModuleFileNameW(NULL, out + 1, n - 3);
    if (len == 0 || len >= n - 3)
        return 0;
    out[0] = L'"';
    out[len + 1] = L'"';
    out[len + 2] = 0;
    return 1;
}

int autostart_enabled(void)
{
    wchar_t want[MAX_PATH + 3], got[MAX_PATH + 3];
    DWORD size = sizeof got;
    if (!run_command(want, MAX_PATH + 3) ||
        RegGetValueW(HKEY_CURRENT_USER, RUN_KEY, VALUE_NAME, RRF_RT_REG_SZ, NULL, got, &size) != ERROR_SUCCESS ||
        lstrcmpiW(want, got) != 0)  /* ausente ou de um .exe em outro lugar */
        return 0;

    BYTE st[12];
    size = sizeof st;
    if (RegGetValueW(HKEY_CURRENT_USER, APPROVED_KEY, VALUE_NAME, RRF_RT_REG_BINARY, NULL, st, &size) == ERROR_SUCCESS &&
        size >= 1 && (st[0] & 1))
        return 0;  /* desabilitado no Gerenciador de Tarefas */
    return 1;
}

void autostart_set(int on)
{
    /* Limpa o "Desabilitado" do Task Manager nos dois sentidos: ao ligar, para
     * valer de fato; ao desligar, para não deixar resto no registro. */
    RegDeleteKeyValueW(HKEY_CURRENT_USER, APPROVED_KEY, VALUE_NAME);
    if (!on) {
        RegDeleteKeyValueW(HKEY_CURRENT_USER, RUN_KEY, VALUE_NAME);
        return;
    }
    wchar_t cmd[MAX_PATH + 3];
    if (run_command(cmd, MAX_PATH + 3))
        RegSetKeyValueW(HKEY_CURRENT_USER, RUN_KEY, VALUE_NAME, REG_SZ, cmd,
                        (DWORD)((lstrlenW(cmd) + 1) * sizeof(wchar_t)));
}

/* Iniciar com o Windows: valor "resmonl" em HKCU\Software\Microsoft\Windows\
 * CurrentVersion\Run (por usuário, sem admin). O estado mora no registro, não
 * no .ini: o Gerenciador de Tarefas também pode alterá-lo. */
#ifndef RESMONL_AUTOSTART_H
#define RESMONL_AUTOSTART_H

int  autostart_enabled(void);  /* 1 se o Run aponta para este .exe e não foi desativado no Task Manager */
void autostart_set(int on);

#endif

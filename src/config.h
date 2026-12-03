/* Configurações persistidas em rexmon.ini (ao lado do .exe; se a pasta for
 * somente leitura, em %APPDATA%\rexmon\rexmon.ini). */
#ifndef REXMON_CONFIG_H
#define REXMON_CONFIG_H

typedef struct {
    int interval_ms;  /* 500, 1000, 2000 ou 5000 */
    int topmost;      /* 0/1 */
    int opacity;      /* 40..100 (%) */
    int borderless;   /* 0/1 */
    int use_pdh;      /* 0/1: 0 = não carrega o PDH (disco e GPU ficam sem valor, economiza ≈ 9 MB) */
    int has_pos;      /* 1 se x/y/w/h vieram do .ini */
    int x, y, w, h;   /* retângulo da janela, em pixels físicos */
} Config;

void config_load(Config *c);        /* sempre preenche c (com padrões se não houver .ini) */
void config_save(const Config *c);

#endif

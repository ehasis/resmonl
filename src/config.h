/* Configurações persistidas em rexmon.ini (ao lado do .exe; se a pasta for
 * somente leitura, em %APPDATA%\rexmon\rexmon.ini). */
#ifndef REXMON_CONFIG_H
#define REXMON_CONFIG_H

typedef struct {
    int interval_ms;  /* 500, 1000, 2000 ou 5000 */
    int topmost;      /* 0/1 */
    int opacity;      /* 40..100 (%) */
    int borderless;   /* 0/1 */
    int use_pdh;      /* 0/1: 0 = não carrega o PDH (a GPU fica sem valor, economiza ≈ 9 MB) */
    /* Alerta do painel de memória, em % (1..100): atenção = borda amarela,
     * crítico = borda e valor em vermelho. O nível só cai quando o valor recua
     * mem_hyst pontos abaixo da linha (evita piscar). */
    int commit_warn, commit_crit;  /* commit / limite de commit: 80 / 90 */
    int ram_warn, ram_crit;        /* RAM física em uso: 90 / 95 */
    int mem_hyst;                  /* 0..20, padrão 5 */
    int has_pos;      /* 1 se x/y/w/h vieram do .ini */
    int x, y, w, h;   /* retângulo da janela, em pixels físicos */
} Config;

void config_load(Config *c);        /* sempre preenche c (com padrões se não houver .ini) */
void config_save(const Config *c);

#endif

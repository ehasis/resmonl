/* Configurações persistidas em resmonl.ini. Se já existir um resmonl.ini ao lado
 * do .exe (mesmo vazio), ele é usado (modo portátil; se a pasta for somente
 * leitura, cai para o %APPDATA%). Senão, usa %APPDATA%\resmonl\resmonl.ini: o app
 * nunca cria o .ini na pasta do .exe. */
#ifndef RESMONL_CONFIG_H
#define RESMONL_CONFIG_H

/* Indicadores visíveis (Config.show / Model.show); a GPU é o show_gpu. */
enum { SHOW_CPU = 1, SHOW_MEM = 2, SHOW_DISK = 4, SHOW_NET = 8, SHOW_ALL = 15 };

typedef struct {
    int interval_ms;  /* 500, 1000, 2000 ou 5000 */
    int topmost;      /* 0/1 */
    int opacity;      /* 40..100 (%) */
    int borderless;   /* 0/1 (padrão 1) */
    int compact;      /* 0/1 (padrão 0): modo compacto, um card com as linhas sobrepostas */
    int tray;         /* 0/1 (padrão 1): ícone na bandeja com as barras de CPU, memória e disco */
    int lang;         /* UI_LANG_AUTO/PT/EN (lang.h), padrão auto: idioma do Windows */
    int show;         /* SHOW_* (padrão SHOW_ALL); se nada ficar visível, volta a CPU */
    int show_gpu;     /* 0/1 (padrão 0), ShowGpu no .ini: 0 = não carrega o PDH (sem card da GPU, economiza ≈ 9 MB) */
    /* Alerta do painel de memória, em % (1..100): atenção = borda amarela,
     * crítico = borda e valor em vermelho. O nível só cai quando o valor recua
     * mem_hyst pontos abaixo da linha (evita piscar). */
    int commit_warn, commit_crit;  /* commit / limite de commit: 80 / 90 */
    int ram_warn, ram_crit;        /* RAM física em uso: 90 / 95 */
    int mem_hyst;                  /* 0..20, padrão 5 */
    int has_pos;      /* 1 se x/y/w/h vieram do .ini */
    int x, y, w, h;   /* retângulo da janela, em pixels físicos; h = altura do modo normal */
    int hc;           /* altura do modo compacto, em pixels físicos (0 = padrão) */
} Config;

void config_defaults(Config *c);    /* valores padrão; has_pos = 0 */
void config_load(Config *c);        /* sempre preenche c (com padrões se não houver .ini) */
void config_save(const Config *c);

#endif

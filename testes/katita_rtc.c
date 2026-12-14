/* RTC da Katita: leitura do firmware 0x2c0cb8f4, validacao estrita e epoch.
 * Compile com arm-none-eabi-gcc e rode a funcao testar() (ver testes/logica.py).
 * Aqui o "firmware" e um stub: o endereco e conferido e o buffer e verificado. */
typedef unsigned char u8;
typedef unsigned int u32;
typedef int i32;
#define H static __attribute__((unused))

static void *rtc_endereco;
static i32 rtc_buffer[12];
static int rtc_chamadas, rtc_zerado;

/* Grava o que o suposto firmware devolve e confere que chegou zerado. */
static void rtc_falso(i32 *w) {
    int i, zerado = 1;
    for (i = 0; i < 12; i++) if (w[i]) zerado = 0;
    rtc_zerado = zerado;
    for (i = 0; i < 12; i++) w[i] = rtc_buffer[i];
    rtc_chamadas++;
}
#define F(addr, ret, args) (rtc_endereco = (void *)((addr) | 1), (ret (*) args)rtc_falso)
H void fill8(void *d, u8 v, u32 n) { u8 *a = (u8 *)d; while (n--) *a++ = v; }

#include "../jogos/katita/rtc.h"

#define VER(v) do { if (!(v)) return __LINE__; } while (0)

static Hora amostra;
static Hora *data(int a, int m, int d, int hh, int mm, int ss) {
    amostra.ano = a;
    amostra.mes = m;
    amostra.dia = d;
    amostra.hora = hh;
    amostra.minuto = mm;
    amostra.segundo = ss;
    return &amostra;
}

static void firmware(int a, int m, int d, int hh, int mm, int ss) {
    int i;
    for (i = 0; i < 12; i++) rtc_buffer[i] = 0;
    rtc_buffer[1] = ss;
    rtc_buffer[2] = mm;
    rtc_buffer[3] = hh;
    rtc_buffer[4] = d;
    rtc_buffer[5] = m;
    rtc_buffer[6] = a;
}

int testar(void) {
    Hora h;
    u32 d0, antes, agora;
    int a, m;

    /* ---- anos bissextos, regra gregoriana ---- */
    VER(rtc_bissexto(2024) && rtc_bissexto(2028) && rtc_bissexto(2096));
    VER(rtc_bissexto(2000));                       /* 400 divide */
    VER(!rtc_bissexto(2025) && !rtc_bissexto(2099) && !rtc_bissexto(2097));
    VER(!rtc_bissexto(2100) && !rtc_bissexto(1900));   /* seculo nao bissexto */

    /* ---- dias por mes ---- */
    VER(rtc_dias_mes(2024, 2) == 29 && rtc_dias_mes(2025, 2) == 28);
    VER(rtc_dias_mes(2096, 2) == 29 && rtc_dias_mes(2099, 2) == 28);
    VER(rtc_dias_mes(2026, 1) == 31 && rtc_dias_mes(2026, 4) == 30);
    VER(rtc_dias_mes(2026, 12) == 31 && rtc_dias_mes(2026, 11) == 30);

    /* ---- validacao estrita ---- */
    VER(rtc_valido(data(2024, 1, 1, 0, 0, 0)));
    VER(rtc_valido(data(2099, 12, 31, 23, 59, 59)));
    VER(!rtc_valido(data(2023, 12, 31, 23, 59, 59)));  /* antes da base */
    VER(!rtc_valido(data(2100, 1, 1, 0, 0, 0)));       /* fora da faixa */
    VER(!rtc_valido(data(2024, 0, 1, 0, 0, 0)));
    VER(!rtc_valido(data(2024, 13, 1, 0, 0, 0)));
    VER(rtc_valido(data(2024, 2, 29, 0, 0, 0)));       /* 29/02 bissexto */
    VER(!rtc_valido(data(2025, 2, 29, 0, 0, 0)));      /* 29/02 comum */
    VER(!rtc_valido(data(2099, 2, 29, 0, 0, 0)));      /* 2099 nao bissexto */
    VER(rtc_valido(data(2096, 2, 29, 0, 0, 0)));
    VER(!rtc_valido(data(2026, 2, 30, 0, 0, 0)));      /* 30/02 */
    VER(rtc_valido(data(2026, 4, 30, 0, 0, 0)));
    VER(!rtc_valido(data(2026, 4, 31, 0, 0, 0)));      /* 31/04 */
    VER(rtc_valido(data(2026, 1, 31, 0, 0, 0)));
    VER(!rtc_valido(data(2026, 1, 32, 0, 0, 0)));
    VER(!rtc_valido(data(2026, 1, 0, 0, 0, 0)));
    VER(!rtc_valido(data(2026, 1, 1, -1, 0, 0)));      /* hora negativa */
    VER(!rtc_valido(data(2026, 1, 1, 24, 0, 0)));
    VER(!rtc_valido(data(2026, 1, 1, 0, -1, 0)));
    VER(!rtc_valido(data(2026, 1, 1, 0, 60, 0)));
    VER(!rtc_valido(data(2026, 1, 1, 0, 0, -1)));
    VER(!rtc_valido(data(2026, 1, 1, 0, 0, 60)));
    VER(!rtc_valido((const Hora *)0));

    /* ---- dias desde 2024-01-01 ---- */
    VER(rtc_dias(data(2024, 1, 1, 0, 0, 0)) == 0);
    VER(rtc_dias(data(2024, 12, 31, 0, 0, 0)) == 365);
    VER(rtc_dias(data(2025, 1, 1, 0, 0, 0)) == 366);
    VER(rtc_dias(data(2026, 1, 1, 0, 0, 0)) == 731);
    VER(rtc_dias(data(2096, 1, 1, 0, 0, 0)) == 26298);   /* 72 anos + 18 */
    VER(rtc_dias(data(2099, 12, 31, 0, 0, 0)) == 27758); /* ultimo dia */

    /* ---- epoch + 1: limites e valores conhecidos ---- */
    VER(rtc_segundos(data(2024, 1, 1, 0, 0, 0)) == 1);       /* epoch 0 */
    VER(rtc_segundos(data(2024, 1, 1, 0, 0, 1)) == 2);
    VER(rtc_segundos(data(2024, 1, 1, 1, 0, 0)) == 3601);
    VER(rtc_segundos(data(2024, 1, 2, 0, 0, 0)) == 86401);
    VER(rtc_segundos(data(2024, 3, 1, 0, 0, 0)) == 5184001u);  /* fev com 29 */
    VER(rtc_segundos(data(2025, 3, 1, 0, 0, 0)) == 36720001u);  /* 366 + 31 + 28 */
    VER(rtc_segundos(data(2024, 12, 31, 0, 0, 0)) == 31536001u);
    VER(rtc_segundos(data(2025, 1, 1, 0, 0, 0)) == 31622401u);
    VER(rtc_segundos(data(2026, 1, 1, 0, 0, 0)) == 63158401u);
    VER(rtc_segundos(data(2026, 12, 14, 12, 30, 45)) == 93184246u);
    VER(rtc_segundos(data(2096, 2, 29, 0, 0, 0)) == 2277244801u);
    VER(rtc_segundos(data(2099, 12, 31, 23, 59, 59)) == 2398377600u);
    VER(rtc_segundos(data(2099, 12, 31, 23, 59, 59)) > 0x7fffffffu); /* sem volta */
    VER(rtc_segundos(data(2100, 1, 1, 0, 0, 0)) == 0);   /* um segundo depois: fora */
    VER(rtc_segundos(data(2025, 2, 29, 0, 0, 0)) == 0);
    VER(rtc_segundos(data(2026, 1, 1, 0, 0, 60)) == 0);
    VER(rtc_segundos((const Hora *)0) == 0);

    /* ---- conversao ano/mes: todo mes fecha com o proximo ---- */
    for (a = 2024; a <= 2099; a++) {
        for (m = 1; m <= 12; m++) {
            antes = rtc_dias(data(a, m, 1, 0, 0, 0));
            if (m > 1) {
                u32 ant = rtc_dias(data(a, m - 1, 1, 0, 0, 0));
                VER(antes - ant == (u32)rtc_dias_mes(a, m - 1));
            }
            d0 = rtc_dias(data(a, m, rtc_dias_mes(a, m), 0, 0, 0)) + 1;
            if (m < 12) {
                VER(d0 == rtc_dias(data(a, m + 1, 1, 0, 0, 0)));
            } else {
                VER(a == 2099 || d0 == rtc_dias(data(a + 1, 1, 1, 0, 0, 0)));
            }
            VER(rtc_segundos(data(a, m, 1, 0, 0, 0)) != 0);
        }
    }

    /* ---- rtc_ler: endereco, buffer zerado e mapeamento dos indices ---- */
    firmware(2026, 10, 9, 13, 7, 42);
    rtc_chamadas = 0;
    rtc_zerado = 0;
    h.ano = 1111; h.mes = 22; h.dia = 33; h.hora = 44; h.minuto = 55; h.segundo = 66;
    VER(rtc_ler(&h) == 1);
    VER(rtc_endereco == (void *)(0x2c0cb8f4u | 1u));
    VER(rtc_chamadas == 1 && rtc_zerado);
    VER(h.ano == 2026 && h.mes == 10 && h.dia == 9);
    VER(h.hora == 13 && h.minuto == 7 && h.segundo == 42);

    /* Dada invalida nao entra no Hora do chamador. */
    firmware(2100, 2, 30, 25, 61, 61);
    h.ano = 1111; h.mes = 22; h.dia = 33; h.hora = 44; h.minuto = 55; h.segundo = 66;
    VER(rtc_ler(&h) == 0);
    VER(h.ano == 1111 && h.mes == 22 && h.dia == 33);
    VER(h.hora == 44 && h.minuto == 55 && h.segundo == 66);
    VER(rtc_ler((Hora *)0) == 0);

    /* ---- rtc_agora: epoch + 1 ou zero ---- */
    firmware(2024, 1, 1, 0, 0, 0);
    VER(rtc_agora() == 1);
    firmware(2026, 10, 9, 13, 7, 42);
    agora = rtc_agora();
    VER(agora == rtc_segundos(data(2026, 10, 9, 13, 7, 42)));
    VER(agora > 1);
    firmware(2023, 6, 1, 0, 0, 0);
    VER(rtc_agora() == 0);
    firmware(2026, 2, 29, 0, 0, 0);
    VER(rtc_agora() == 0);
    return 0;
}

/* Hora real do firmware, para a Katita envelhecer com o app fechado.
 *
 * Freestanding C para ARM Cortex-M4: sem libc, libgcc, float, 64 bits nem
 * globais mutaveis. Os tipos u8/u32/i32, a macro F e fill8 vem do ui.h
 * (inclua comum.h antes deste arquivo, como os outros cabecalhos da Katita).
 * Este arquivo nao toca em saves nem no Pet; a interface usa opt-in.
 *
 * A funcao 0x2c0cb8f4 (Thumb 0x2c0cb8f5) preenche9 inteiros:
 *   [1] segundo  [2] minuto  [3] hora  [4] dia  [5] mes  [6] ano  [7] semana
 * e e a mesma chamada do loader .f3a e do relogio de terceiros para este
 * mesmo firmware R390XXU0AZA3. NADA disto foi medido no relogio real, por
 * isso: na tela, compare a data mostrada com a da pulseira antes de ativar
 * o tempo offline; rtc_ler so devolve 1 com valores plausiveis.
 *
 * rtc_segundos/rtc_agora devolvem epoch + 1 desde 2024-01-01 00:00:00:
 * 0 significa "sem relogio" (o epoch real e o valor menos 1).
 */
#ifndef JOGOS_KATITA_RTC_H
#define JOGOS_KATITA_RTC_H

#define RTC_MIN_ANO 2024
#define RTC_MAX_ANO 2099

typedef struct {
    int ano, mes, dia, hora, minuto, segundo;
} Hora;

/* Regra gregoriana completa: 2100 nao e bissexto, 2000 e. */
H int rtc_bissexto(int ano) {
    if (ano % 4) return 0;
    if (ano % 100) return 1;
    return ano % 400 == 0;
}

/* Dias do mes; mes fora de 1..12 devolve 31, mas rtc_valido rejeita antes. */
H int rtc_dias_mes(int ano, int mes) {
    if (mes == 2) return rtc_bissexto(ano) ? 29 : 28;
    if (mes == 4 || mes == 6 || mes == 9 || mes == 11) return 30;
    return 31;
}

/* Validacao estrita: nada de hora negativa, dia 30 de fevereiro ou ano 2100. */
H int rtc_valido(const Hora *h) {
    if (!h) return 0;
    if (h->ano < RTC_MIN_ANO || h->ano > RTC_MAX_ANO) return 0;
    if (h->mes < 1 || h->mes > 12) return 0;
    if (h->dia < 1 || h->dia > rtc_dias_mes(h->ano, h->mes)) return 0;
    if (h->hora < 0 || h->hora > 23) return 0;
    if (h->minuto < 0 || h->minuto > 59) return 0;
    if (h->segundo < 0 || h->segundo > 59) return 0;
    return 1;
}

/* Dias desde 2024-01-01; soma ate 27758. Soma em vez de dividir: nenhum
 * resto de divisao, nenhuma chamada de biblioteca, no maximo 87 voltas. */
H u32 rtc_dias(const Hora *h) {
    u32 dias = 0;
    int a;
    for (a = RTC_MIN_ANO; a < h->ano; a++) dias += rtc_bissexto(a) ? 366u : 365u;
    for (a = 1; a < h->mes; a++) dias += (u32)rtc_dias_mes(h->ano, a);
    return dias + (u32)(h->dia - 1);
}

/* Epoch + 1 em segundos desde 2024-01-01; 0 = data invalida ou sem relogio.
 * Sem64 bits: o maximo e 2099-12-31 23:59:59 = 2.398.377.599 (+1), que
 * cabe em u32; o offset 1 e para o zero ficar livre como "indisponivel". */
H u32 rtc_segundos(const Hora *h) {
    u32 s;
    if (!rtc_valido(h)) return 0;
    s = rtc_dias(h) * 86400u + (u32)h->hora * 3600u +
        (u32)h->minuto * 60u + (u32)h->segundo;
    return s + 1u;
}

/* Le o RTC. Escreve em *h so quando a data passa na validacao estrita.
 * O buffer tem12 inteiros zerados (o minimo sao 9, 36 bytes). */
H int rtc_ler(Hora *h) {
    i32 w[12];
    Hora t;
    if (!h) return 0;
    fill8(w, 0, sizeof w);
    F(0x2c0cb8f4, void, (i32 *))(w);
    t.segundo = w[1];
    t.minuto = w[2];
    t.hora = w[3];
    t.dia = w[4];
    t.mes = w[5];
    t.ano = w[6];
    if (!rtc_valido(&t)) return 0;
    h->ano = t.ano;
    h->mes = t.mes;
    h->dia = t.dia;
    h->hora = t.hora;
    h->minuto = t.minuto;
    h->segundo = t.segundo;
    return 1;
}

/* Epoch + 1 agora, ou 0 sem relogio. So chame na tarefa da GUI. */
H u32 rtc_agora(void) {
    Hora h;
    return rtc_ler(&h) ? rtc_segundos(&h) : 0u;
}
#endif

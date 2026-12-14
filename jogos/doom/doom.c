/* Inferno: demo independente para Galaxy Fit3. */
#include "../comum.h"
#include "motor.h"
#include "cena.h"

enum { PERIODO = 65, EV_PERDEU = 3, EV_SOLTOU = 8 };
typedef struct {
    Jogo jogo;
    lv_timer_t *timer;
    lv_obj_t *img, *vida, *mensagem, *botao[BOTOES], *legenda[BOTOES];
    char hp[TXT_MAX], info[TXT_MAX];
    int escala, segurando, atraso, redesenhar;
    Icon quadro;
    u16 prof[L];
} Demo;

static const char *objetivo(Jogo *j) {
    if (j->modo == VITORIA) return "Fuga concluida!";
    if (j->modo == DERROTA) return "Voce caiu!";
    if (j->modo == PAUSA) return "Azul: voce   Verde: fim";
    if (j->aviso) return j->msg;
    if (!j->ativo) return "Segure PULSO";
    if (j->chave) return "Alcance o portal verde";
    return "Ache a chave amarela";
}

static void mostrar(Demo *d) {
    Jogo *j = &d->jogo;
    char s[TXT_MAX];
    char *p = putn(put(s, "HP "), j->vida, 1);
    if (j->escudo) putn(put(p, "+"), j->escudo, 1);
    set_txt(d->vida, d->hp, s);
    set_txt(d->mensagem, d->info, objetivo(j));
    desenhar((Tela *)(d+1), j, d->escala, d->prof);
    lv_img_set_src(d->img, &d->quadro);
    d->redesenhar = 0;
}

static void modo(Demo *d, int novo) {
    d->jogo.modo = novo;
    d->segurando = -1;
    d->redesenhar = 1;
    lv_label_set_text(d->legenda[MAPA], novo == PAUSA ? "Voltar" : "Mapa");
    lv_label_set_text(d->legenda[PULSO], novo >= VITORIA ? "Novo" : "PULSO");
}

static void relogio(lv_timer_t *timer) {
    Demo *d = timer_user_data(timer);
    Jogo *j = &d->jogo;
    if (j->modo == JOGANDO && j->ativo) {
        d->redesenhar |= atualizar(j);
        if (j->modo == JOGANDO && d->segurando >= 0) {
            if (d->atraso) d->atraso--;
            else {
                agir(j, d->segurando);
                /* Uma folga para soltar o dedo alinhado com o corredor. */
                if ((d->segurando == ESQ || d->segurando == DIR) && !(j->ang & 15))
                    d->atraso = 5;
                d->redesenhar = 1;
            }
        }
        if (j->modo != JOGANDO) modo(d, j->modo);
    }
    if (d->redesenhar) mostrar(d);
}

static void toque(lv_event_t *evt) {
    int ev = lv_event_get_code(evt);
    if (ev != EV_PRESSED && ev != EV_PERDEU && ev != EV_SOLTOU && ev != EV_CLICKED) return;
    Demo *d = lv_event_get_user_data(evt);
    lv_obj_t *alvo = lv_event_get_target(evt);
    int k = 0;
    while (k < BOTOES && alvo != d->botao[k]) k++;
    if (k == BOTOES) return;
    if (ev == EV_PERDEU || ev == EV_SOLTOU) {
        if (d->segurando == k) d->segurando = -1;
        return;
    }
    Jogo *j = &d->jogo;
    if (j->modo >= VITORIA) {
        if (ev == EV_PRESSED && k == PULSO) {
            iniciar(j);
            modo(d, JOGANDO);
        }
    } else if (k == MAPA) {
        if (ev == EV_CLICKED) modo(d, j->modo == PAUSA ? JOGANDO : PAUSA);
    } else if (ev == EV_PRESSED && j->modo == JOGANDO) {
        d->segurando = k;
        d->atraso = 2;
        agir(j, k);
        if (j->modo != JOGANDO) modo(d, j->modo);
        d->redesenhar = 1;
    }
}

static void *criar(lv_obj_t *root) {
    /* Um unico bloco; em heap fragmentado tente a vista compacta. */
    int escala = 2;
    Demo *d = app_malloc(sizeof *d + sizeof(Tela) + L*ALT*2);
    if (!d) {
        escala = 1;
        d = app_malloc(sizeof *d + sizeof(Tela) + L*ALT/2);
        if (!d) return 0;
    }
    fill8(d, 0, sizeof *d);
    d->timer = lv_timer_create(relogio, PERIODO, d);
    if (!d->timer) { app_free(d); return 0; }
    iniciar(&d->jogo);
    d->segurando = -1;
    d->escala = escala;
    Tela *t = (Tela *)(d+1);
    mcopy(t->pal, cores, sizeof cores);
    d->quadro.hdr = ICON_HDR_I4(L*escala, ALT*escala);
    d->quadro.data = t;
    d->quadro.data_size = sizeof(Tela) + L*ALT*escala*escala/2;
    texto(root, 12, 6, 116, PEQUENA, RGB(0xff703d), "INFERNO");
    d->vida = texto(root, 128, 6, 116, PEQUENA, MENTA, "");
    d->img = lv_img_create(root);
    lv_obj_set_pos(d->img, CX*(2-escala), 36+CY*(2-escala));
    d->mensagem = texto(root, 4, 232, 248, PEQUENA, RGB(0xffda83), "");
    static const char letras[BOTOES][8] = {"Esq", "Frente", "Dir", "Mapa", "Re", "PULSO"};
    for (int k = 0; k < BOTOES; k++) {
        u16 cor = k == PULSO ? RGB(0xe34427) : k == MAPA ? RGB(0x164555) :
                  k == FRENTE || k == RE ? RGB(0x37354c) : RGB(0x211f31);
        lv_obj_t *b = mk_box(root, 6 + k%3*83, 263 + k/3*61, 78, 55, 14, cor);
        d->botao[k] = b;
        d->legenda[k] = texto(b, 0, 15, 78, PEQUENA, C_WHITE, letras[k]);
        lv_obj_add_event_cb(b, toque, 0, d);
    }
    mostrar(d);
    return d;
}

static int voltar(void *estado) {
    Demo *d = estado;
    if (d->jogo.modo != PAUSA) return 0;
    modo(d, JOGANDO);
    return 1;
}

static void fechar(void *estado) {
    Demo *d = estado;
    lv_timer_del(d->timer);
    app_free(d);
}

APP_EXPORT(inferno, "Inferno", 0, criar, voltar, fechar)

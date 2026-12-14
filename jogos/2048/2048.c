#include "../comum.h"
#include "logica.h"

#define ARQUIVO "/user/fusao.sav"
#define VERSAO 0x46555331u
/* LV_OBJ_FLAG_GESTURE_BUBBLE do LVGL 8.3. O destino do gesto deve
 * ser o tabuleiro, nao a tela do Hub (direita = voltar). */
#define PROPAGAR_GESTO (1u << 15)

typedef struct {
    u8 casas[16];
    u32 pontos, recorde, crc;
} Partida;

typedef struct {
    Partida p;
    u32 semente, alterado, pedido;
    u8 pendente, confirmar, saindo, anterior[16];
    lv_obj_t *peca[16], *numero[16], *pontos, *recorde, *aviso;
    lv_obj_t *novo, *legenda, *sair;
    lv_timer_t *timer;
} Fusao;

static void salvar(Fusao *s) {
    if (s->pendente) gravar(ARQUIVO, &s->p, sizeof s->p, VERSAO);
    s->pendente = 0;
}

static void mudou(Fusao *s) {
    s->alterado = lv_tick_get();
    s->pendente = 1;
    s->confirmar = 0;
}

static void nova(Fusao *s) {
    fill8(s->p.casas, 0, 16);
    s->p.pontos = 0;
    inserir(s->p.casas, proxima(&s->semente));
    inserir(s->p.casas, proxima(&s->semente));
    mudou(s);
}

static int valida(const Partida *p) {
    int ocupadas = 0;
    for (int i = 0; i < 16; i++) {
        if (p->casas[i] > 11) return 0;
        ocupadas += p->casas[i] != 0;
    }
    return ocupadas && p->pontos <= p->recorde && p->recorde < 1000000;
}

static void desenhar(Fusao *s) {
    static const u16 cor[] = {
        NOITE, MENTA, RGB(0x62d9ff), RGB(0x95adff), LILAS, RGB(0xf89fec),
        RGB(0xff8fa4), RGB(0xffaa77), RGB(0xffdd75), RGB(0xe0ff70),
        RGB(0x89ff88), C_WHITE
    };
    char buf[12];
    for (int i = 0; i < 16; i++) {
        int n = s->p.casas[i];
        if (s->anterior[i] == n) continue;
        s->anterior[i] = n;
        set_bg_color(s->peca[i], cor[n]);
        lv_obj_t *l = s->numero[i];
        set_text_font(l, n >= 10 ? PEQUENA : n >= 7 ? FT_SMALL : FT_NAME);
        lv_obj_set_pos(l, 0, n >= 10 ? 19 : n >= 7 ? 17 : 13);
        putn(buf, 1u << n, 1);
        lv_label_set_text(l, n ? buf : "");
    }
    putn(buf, s->p.pontos, 1);
    lv_label_set_text(s->pontos, buf);
    putn(buf, s->p.recorde, 1);
    lv_label_set_text(s->recorde, buf);
    int fim = situacao(s->p.casas);
    lv_label_set_text(s->aviso, s->confirmar ? "Reiniciar partida?" :
        fim == 1 ? "2048! Voce venceu" : fim == 2 ? "Sem jogadas" : "Deslize para juntar");
    set_text_color(s->aviso, fim == 1 ? MENTA : fim == 2 ? C_B : NEVOA);
    lv_label_set_text(s->legenda, s->confirmar ? "Sim" : "Novo");
    set_bg_color(s->novo, s->confirmar ? C_WARN : AZUL);
}

static void mover(Fusao *s, int dir) {
    if (s->saindo || situacao(s->p.casas)) return;
    u32 ganho;
    if (!deslizar(s->p.casas, dir, &ganho)) return;
    s->p.pontos += ganho;
    if (s->p.pontos > s->p.recorde) s->p.recorde = s->p.pontos;
    if (!situacao(s->p.casas)) inserir(s->p.casas, proxima(&s->semente));
    mudou(s);
    desenhar(s);
    if (ganho) motor_once(1, 1);
}

static void gesto(lv_event_t *e) {
    Fusao *s = lv_event_get_user_data(e);
    lv_indev_t *entrada = lv_indev_get_act();
    if (!entrada) return;
    mover(s, lv_indev_get_gesture_dir(entrada));
    ui_gesture_consume();
}

static void toque(lv_event_t *e) {
    if (lv_event_get_code(e) != EV_CLICKED) return;
    Fusao *s = lv_event_get_user_data(e);
    if (s->saindo) return;
    if (lv_event_get_target(e) == s->sair) {
        s->saindo = 1;
        salvar(s);
        wm_open(3, -1, 0, BACK_ANIM);
        return;
    }
    if (s->confirmar || situacao(s->p.casas)) nova(s);
    else {
        s->confirmar = 1;
        s->pedido = lv_tick_get();
    }
    desenhar(s);
}

static void atualizar(lv_timer_t *timer) {
    Fusao *s = timer_user_data(timer);
    u32 agora = lv_tick_get();
    if (s->pendente && agora - s->alterado >= 3000) salvar(s);
    if (s->confirmar && agora - s->pedido >= 2500) {
        s->confirmar = 0;
        desenhar(s);
    }
}

static void *criar(lv_obj_t *root) {
    Fusao *s = app_malloc(sizeof *s);
    if (!s) return 0;
    fill8(s, 0, sizeof *s);
    s->timer = lv_timer_create(atualizar, 500, s);
    if (!s->timer) { app_free(s); return 0; }
    s->semente = 0x9cbba31u;
    if (!carregar(ARQUIVO, &s->p, sizeof s->p, VERSAO) || !valida(&s->p)) {
        s->p.recorde = 0;
        nova(s);
    }
    texto(root, 16, 7, 116, PEQUENA, MENTA, "PONTOS");
    texto(root, 124, 7, 116, PEQUENA, LILAS, "RECORDE");
    s->pontos = texto(root, 14, 28, 120, FT_BTN, C_WHITE, "");
    s->recorde = texto(root, 122, 28, 120, FT_BTN, C_WHITE, "");
    s->aviso = texto(root, 0, 59, 256, PEQUENA, NEVOA, "");
    lv_obj_t *mesa = mk_box(root, 6, 86, 244, 244, 0, C_BLACK);
    lv_obj_clear_flag(mesa, PROPAGAR_GESTO);
    lv_obj_add_flag(mesa, FL_CLICKABLE);
    lv_obj_add_event_cb(mesa, gesto, EV_GESTURE, s);
    for (int i = 0; i < 16; i++) {
        s->peca[i] = mk_box(mesa, i % 4 * 62, i / 4 * 62, 58, 58, 14, NOITE);
        lv_obj_clear_flag(s->peca[i], FL_CLICKABLE);
        s->numero[i] = texto(s->peca[i], 0, 13, 58, FT_NAME, RGB(0x0c1420), "");
    }
    s->novo = mk_pill(root, 10, 340, 116, "Novo", &s->legenda, toque, s);
    s->sair = mk_pill(root, 130, 340, 116, "Sair", 0, toque, s);
    set_bg_color(s->sair, NOITE);
    desenhar(s);
    return s;
}

/* Se o Hub receber o gesto em vez do tabuleiro, ainda vale uma jogada. */
static int voltar(void *estado) {
    mover(estado, 2);
    return 1;
}

static void fechar(void *estado) {
    Fusao *s = estado;
    if (s->timer) lv_timer_del(s->timer);
    salvar(s);
    app_free(s);
}

APP_EXPORT(fusao, "Fusao 2048", 0, criar, voltar, fechar)

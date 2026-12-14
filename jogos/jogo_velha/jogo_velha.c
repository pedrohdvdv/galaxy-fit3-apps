#include "../comum.h"
#include "logica.h"

#define ARQUIVO "/user/velha.sav"
#define VERSAO 0x56454c31u

/* Modo zero = dois jogadores. Nos demais, X humano e O computador. */
typedef struct {
    u16 placar[4][3]; /* X, O, empates, por modo */
    u32 modo, crc;
} Historico;

typedef struct {
    Historico h;
    u8 casas[9], vez, fim, menu, confirmar, pendente;
    u32 semente, alterado, pedido, espera;
    lv_obj_t *botao[9], *marca[9], *titulo, *conta[3];
    lv_obj_t *painel, *opcao[4], *modo, *nova, *legenda;
    lv_timer_t *timer;
} Velha;

static const char *const nomes[] = {"Dupla", "Facil", "Medio", "Dificil"};

static void salvar(Velha *s) {
    if (s->pendente) gravar(ARQUIVO, &s->h, sizeof s->h, VERSAO);
    s->pendente = 0;
}

static void mudou(Velha *s) {
    s->alterado = lv_tick_get();
    s->pendente = 1;
}

static void desenhar(Velha *s) {
    u32 linha;
    resultado(s->casas, &linha);
    const char *titulo = s->confirmar ? "Reiniciar?" :
        s->fim == 3 ? "Empate" :
        s->fim == 1 ? "X venceu!" :
        s->fim == 2 ? "O venceu!" :
        s->vez == 1 ? "Vez de X" : s->h.modo ? "Vez da CPU" : "Vez de O";
    lv_label_set_text(s->titulo, titulo);
    int jogador = s->fim ? s->fim : s->vez;
    set_text_color(s->titulo, jogador == 1 ? MENTA : jogador == 2 ? LILAS : C_WHITE);
    for (int i = 0; i < 3; i++) {
        char buf[12];
        putn(put(buf, i == 0 ? "X " : i == 1 ? "O " : "= "), s->h.placar[s->h.modo][i], 1);
        lv_label_set_text(s->conta[i], buf);
    }
    for (int i = 0; i < 9; i++) {
        int v = s->casas[i];
        int destaca = linha & (1u << i);
        u16 cor = v == 1 ? MENTA : LILAS;
        set_bg_color(s->botao[i], destaca ? cor : NOITE);
        set_text_color(s->marca[i], destaca ? NOITE : cor);
        lv_label_set_text(s->marca[i], !v ? "" : v == 1 ? "X" : "O");
    }
    lv_label_set_text(s->legenda, s->confirmar ? "Sim" : s->fim ? "Jogar" : "Nova");
    set_bg_color(s->nova, s->confirmar ? C_WARN : AZUL);
}

static void partida(Velha *s) {
    fill8(s->casas, 0, sizeof s->casas);
    s->vez = 1;
    s->fim = s->confirmar = 0;
    desenhar(s);
}

static void jogar(Velha *s, int i) {
    if (i < 0 || i >= 9 || s->casas[i] || s->fim) return;
    s->casas[i] = s->vez;
    s->confirmar = 0;
    s->fim = resultado(s->casas, 0);
    if (s->fim) {
        u16 *p = &s->h.placar[s->h.modo][s->fim - 1];
        if (*p < 999) (*p)++;
        mudou(s);
    } else {
        s->vez = 3 - s->vez;
        s->espera = lv_tick_get();
    }
    motor_once(s->fim ? 4 : 1, 1);
    desenhar(s);
}

static void painel(Velha *s, int abrir) {
    s->menu = abrir;
    s->confirmar = 0;
    if (abrir) {
        for (int i = 0; i < 4; i++)
            set_bg_color(s->opcao[i], i == s->h.modo ? AZUL : NOITE);
        lv_obj_clear_flag(s->painel, FL_HIDDEN);
    } else {
        lv_obj_add_flag(s->painel, FL_HIDDEN);
        desenhar(s);
    }
}

static void toque(lv_event_t *e) {
    if (lv_event_get_code(e) != EV_CLICKED) return;
    Velha *s = lv_event_get_user_data(e);
    lv_obj_t *alvo = lv_event_get_target(e);
    if (s->menu) {
        for (int i = 0; i < 4; i++) {
            if (alvo == s->opcao[i] && i != s->h.modo) {
                s->h.modo = i;
                mudou(s);
                partida(s);
            }
        }
        painel(s, 0);
    } else if (alvo == s->modo) {
        painel(s, 1);
    } else if (alvo == s->nova) {
        if (s->fim || s->confirmar) partida(s);
        else {
            s->confirmar = 1;
            s->pedido = lv_tick_get();
            desenhar(s);
        }
    } else if (!s->h.modo || s->vez == 1) {
        for (int i = 0; i < 9; i++)
            if (alvo == s->botao[i]) jogar(s, i);
    }
}

static void atualizar(lv_timer_t *timer) {
    Velha *s = timer_user_data(timer);
    u32 agora = lv_tick_get();
    if (s->pendente && agora - s->alterado >= 3000) salvar(s);
    if (s->menu || s->fim) return;
    if (s->confirmar && agora - s->pedido >= 2500) {
        s->confirmar = 0;
        desenhar(s);
    }
    if (s->h.modo && s->vez == 2 && !s->confirmar && agora - s->espera >= 350)
        jogar(s, jogada_cpu(s->casas, s->h.modo, proxima(&s->semente)));
}

static void *criar(lv_obj_t *root) {
    Velha *s = app_malloc(sizeof *s);
    if (!s) return 0;
    fill8(s, 0, sizeof *s);
    s->timer = lv_timer_create(atualizar, 150, s);
    if (!s->timer) { app_free(s); return 0; }
    s->semente = 0xc91d73u;
    if (!carregar(ARQUIVO, &s->h, sizeof s->h, VERSAO) || s->h.modo > 3) {
        fill8(&s->h, 0, sizeof s->h);
        s->h.modo = 2;
    }
    s->titulo = texto(root, 0, 7, 256, FT_NAME, C_WHITE, "");
    s->conta[0] = texto(root, 8, 45, 80, PEQUENA, MENTA, "");
    s->conta[2] = texto(root, 88, 45, 80, PEQUENA, NEVOA, "");
    s->conta[1] = texto(root, 168, 45, 80, PEQUENA, LILAS, "");
    for (int i = 0; i < 9; i++) {
        s->botao[i] = mk_box(root, 8 + i % 3 * 82, 83 + i / 3 * 82, 76, 76, 19, NOITE);
        s->marca[i] = texto(s->botao[i], 0, 20, 76, FT_POINT, C_WHITE, "");
        lv_obj_add_event_cb(s->botao[i], toque, EV_CLICKED, s);
    }
    s->modo = mk_pill(root, 10, 337, 116, "Modo", 0, toque, s);
    set_bg_color(s->modo, NOITE);
    s->nova = mk_pill(root, 130, 337, 116, "Nova", &s->legenda, toque, s);
    s->painel = mk_box(root, 0, 0, 256, 402, 0, C_BLACK);
    texto(s->painel, 0, 13, 256, FT_NAME, C_WHITE, "Modo de jogo");
    texto(s->painel, 0, 58, 256, PEQUENA, NEVOA, "Trocar reinicia o jogo");
    for (int i = 0; i < 4; i++) {
        char buf[24];
        if (i) put(put(buf, "CPU "), nomes[i]);
        else put(buf, "2 jogadores");
        s->opcao[i] = mk_pill(s->painel, 14, 92 + i * 60, 228, buf, 0, toque, s);
    }
    lv_obj_t *volta = mk_pill(s->painel, 38, 337, 180, "Voltar", 0, toque, s);
    set_bg_color(volta, NOITE);
    lv_obj_add_flag(s->painel, FL_HIDDEN);
    partida(s);
    return s;
}

static int voltar(void *estado) {
    Velha *s = estado;
    if (!s->menu) return 0;
    painel(s, 0);
    return 1;
}

static void fechar(void *estado) {
    Velha *s = estado;
    if (s->timer) lv_timer_del(s->timer);
    salvar(s);
    app_free(s);
}

APP_EXPORT(velha, "Jogo da Velha", 0, criar, voltar, fechar)

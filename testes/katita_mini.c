/*
 * Teste freestanding dos tres minijogos da Katita.
 * Compila no mesmo alvo Cortex-M4 e devolve 0 em sucesso ou a linha do erro.
 */
#include "../jogos/katita/mini.h"

#define EXIGE(x) do { if (!(x)) return __LINE__; } while (0)

static int teste_catch(void) {
    Mini m;
    int x0, pontos, itens;
    int i;

    mini_novo(&m, 0, 123u);
    EXIGE(m.tipo == 0);
    EXIGE(m.vidas == 3);
    EXIGE(m.pontos == 0 && m.fim == 0 && m.passos == 0);
    EXIGE(m.x >= 0 && m.x < 3);
    EXIGE(m.obstaculo >= 0 && m.obstaculo < 3);

    x0 = m.x;
    mini_acao(&m, 0);
    EXIGE(m.x == (x0 > 0 ? x0 - 1 : 0));
    mini_acao(&m, 0);
    EXIGE(m.x == 0);
    mini_acao(&m, 1);
    mini_acao(&m, 1);
    mini_acao(&m, 1);
    EXIGE(m.x == 2);
    mini_acao(&m, 9);
    EXIGE(m.x == 2);

    /* Cerca uma espiga na faixa do jogador. */
    m.x = m.obstaculo;
    m.y = 72;
    pontos = m.pontos;
    itens = m.itens;
    EXIGE(mini_passo(&m) == 1);
    EXIGE(m.pontos == pontos + 1);
    EXIGE(m.itens == itens + 1);
    EXIGE(m.vidas == 3);
    EXIGE(m.y == 0);

    /* Erra de proposito e termina com a ultima vida. */
    m.x = (m.obstaculo + 1) % 3;
    m.y = 72;
    m.vidas = 1;
    EXIGE(mini_passo(&m) == 1);
    EXIGE(m.vidas == 0);
    EXIGE(m.fim == 1);
    EXIGE(mini_passo(&m) == 0);

    /* Limite de 90 segundos. */
    mini_novo(&m, 0, 5u);
    m.passos = 899;
    EXIGE(mini_passo(&m) == 1);
    EXIGE(m.fim == 1);

    /* Determinismo da primeira faixa. */
    {
        Mini a, b;
        mini_novo(&a, 0, 77u);
        mini_novo(&b, 0, 77u);
        for (i = 0; i < 8; i++) EXIGE(a.cartas[i] == b.cartas[i]);
        EXIGE(a.obstaculo == b.obstaculo);
    }
    return 0;
}

static int teste_voo(void) {
    Mini m;
    int y0;

    mini_novo(&m, 1, 42u);
    EXIGE(m.tipo == 1);
    EXIGE(m.x == MINI_VOO_X);
    EXIGE(m.y >= MINI_VOO_YMIN && m.y <= MINI_VOO_YMAX);
    EXIGE(m.gap >= 24 && m.gap <= 64);
    EXIGE(m.vidas == 1 && m.fim == 0);

    y0 = m.y;
    mini_acao(&m, 2);
    EXIGE(m.vel == MINI_VOO_FLAP);
    EXIGE(mini_passo(&m) == 1);
    EXIGE(m.vel == MINI_VOO_FLAP + MINI_VOO_GRAV);
    EXIGE(m.y < y0);

    /* Sem bater asas, o passaro desce e a coluna o atinge. */
    mini_novo(&m, 1, 42u);
    m.y = MINI_VOO_YMAX;
    m.vel = 0;
    for (y0 = 0; y0 < 40 && !m.fim; y0++) mini_passo(&m);
    EXIGE(m.fim == 1);
    EXIGE(m.vidas == 0);

    /* Acoes fora do controle do voo sao ignoradas. */
    mini_novo(&m, 1, 9u);
    y0 = m.vel;
    mini_acao(&m, 0);
    EXIGE(m.vel == y0);
    mini_acao(&m, 1);
    EXIGE(m.vel == y0);
    mini_acao(&m, 99);
    EXIGE(m.vel == y0);

    /* Passar pela coluna soma um ponto; 30 pontos encerram. */
    mini_novo(&m, 1, 11u);
    m.y = 48;
    m.gap = 48;
    m.obstaculo = 6;
    m.pontos = 0;
    EXIGE(mini_passo(&m) == 1);
    EXIGE(m.pontos == 1);
    EXIGE(m.fim == 0);
    mini_novo(&m, 1, 11u);
    m.y = 48;
    m.gap = 48;
    m.obstaculo = 6;
    m.pontos = MINI_VOO_MAX - 1;
    EXIGE(mini_passo(&m) == 1);
    EXIGE(m.pontos == MINI_VOO_MAX);
    EXIGE(m.fim == 1);
    return 0;
}

static int teste_memoria(void) {
    Mini m;
    int i, j, face, a, b, pares;

    mini_novo(&m, 2, 7u);
    EXIGE(m.tipo == 2);
    EXIGE(m.pares == 0 && m.pontos == 0 && m.fim == 0);
    EXIGE(m.primeira == -1 && m.segunda == -1 && m.espera == 0);
    EXIGE(m.abertas == 0 && m.tentativas == 0);
    for (face = 0; face < 4; face++) {
        int n = 0;
        for (i = 0; i < 8; i++) if (m.cartas[i] == face) n++;
        EXIGE(n == 2);
    }

    /* Tocar a mesma carta nao conta tentativa. */
    mini_acao(&m, 0);
    EXIGE(m.primeira == 0 && m.abertas == 1 && m.tentativas == 0);
    mini_acao(&m, 0);
    EXIGE(m.primeira == 0 && m.abertas == 1 && m.tentativas == 0);

    /* Par errado: espera 8 ticks e fecha as duas cartas. */
    j = -1;
    for (i = 1; i < 8; i++) {
        if (m.cartas[i] != m.cartas[0]) {
            j = i;
            break;
        }
    }
    EXIGE(j > 0);
    mini_acao(&m, j);
    EXIGE(m.tentativas == 1);
    EXIGE(m.segunda == j && m.espera == MINI_MEM_ESPERA);
    EXIGE((m.abertas & (1 << 0)) != 0);
    EXIGE((m.abertas & (1 << j)) != 0);
    mini_acao(&m, 1);
    EXIGE(m.tentativas == 1);
    for (i = 0; i < MINI_MEM_ESPERA; i++) EXIGE(mini_passo(&m) == 1);
    EXIGE(m.espera == 0);
    EXIGE(m.primeira == -1 && m.segunda == -1);
    EXIGE((m.abertas & (1 << 0)) == 0);
    EXIGE((m.abertas & (1 << j)) == 0);

    /* Forma os quatro pares; os acertos ficam abertos. */
    pares = m.pares;
    for (face = 0; face < 4; face++) {
        a = b = -1;
        for (i = 0; i < 8; i++) {
            if (m.cartas[i] != face) continue;
            if (a < 0) a = i;
            else { b = i; break; }
        }
        EXIGE(a >= 0 && b >= 0);
        EXIGE((m.abertas & (1 << a)) == 0);
        mini_acao(&m, a);
        EXIGE(m.primeira == a);
        mini_acao(&m, b);
        EXIGE(m.pares == pares + 1);
        pares++;
        EXIGE((m.abertas & (1 << a)) != 0);
        EXIGE((m.abertas & (1 << b)) != 0);
    }
    EXIGE(m.pares == 4);
    EXIGE(m.fim == 1);
    EXIGE(m.pontos >= 0);
    EXIGE(m.pontos == 400 - m.tentativas * 5);

    /* Limite de 90 segundos. */
    mini_novo(&m, 2, 9u);
    m.passos = 899;
    EXIGE(mini_passo(&m) == 1);
    EXIGE(m.fim == 1);

    /* Acoes fora de 0..7 sao ignoradas. */
    mini_novo(&m, 2, 9u);
    mini_acao(&m, -1);
    mini_acao(&m, 8);
    EXIGE(m.abertas == 0 && m.primeira == -1 && m.tentativas == 0);

    /* O baralho e deterministico para a mesma semente. */
    {
        Mini a, b;
        mini_novo(&a, 2, 123u);
        mini_novo(&b, 2, 123u);
        for (i = 0; i < 8; i++) EXIGE(a.cartas[i] == b.cartas[i]);
    }
    return 0;
}

static int teste_tipos(void) {
    Mini m;
    mini_novo(&m, -5, 1u);
    EXIGE(m.tipo == 0);
    mini_novo(&m, 99, 1u);
    EXIGE(m.tipo == 2);
    mini_novo(&m, 0, 0u);
    EXIGE(m.seed != 0);
    EXIGE(mini_passo(0) == 0);
    return 0;
}

int testar(void) {
    int erro = teste_catch();
    if (erro) return erro;
    erro = teste_voo();
    if (erro) return erro;
    erro = teste_memoria();
    if (erro) return erro;
    return teste_tipos();
}

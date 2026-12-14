#ifndef JOGOS_KATITA_MINI_H
#define JOGOS_KATITA_MINI_H

/*
 * Katita: tres minijogos deterministicos para a cena logica 128 x 96.
 * Incluir depois de ui.h (ou comum.h). O bloco abaixo existe apenas para
 * permitir compilar testes freestanding sem o firmware.
 *
 * Nao usa libc, floats, estado global mutavel, alocacao ou divisao.
 * mini_passo() e chamado a cada 100 ms; mini_acao() recebe o controle.
 */

#ifndef F3_UI_H
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
#ifndef H
#define H static __attribute__((unused))
#endif
#endif

#define MINI_LARGURA 128
#define MINI_ALTURA 96

#define MINI_CATCH_FAIXAS 3
#define MINI_CATCH_LINHA 78
#define MINI_CATCH_QUEDA 6
#define MINI_CATCH_ITENS 30
#define MINI_CATCH_TEMPO 900

#define MINI_VOO_X 24
#define MINI_VOO_YMIN 8
#define MINI_VOO_YMAX 80
#define MINI_VOO_GRAV 1
#define MINI_VOO_FLAP (-3)
#define MINI_VOO_VELMAX 3
#define MINI_VOO_GAP 32
#define MINI_VOO_COLUNA 13
#define MINI_VOO_RAIO 4
#define MINI_VOO_MAX 30
#define MINI_VOO_X0 72
#define MINI_VOO_XN 128
#define MINI_VOO_PASSO 4

#define MINI_MEM_TEMPO 900
#define MINI_MEM_ESPERA 8

typedef struct {
    int tipo, pontos, fim, passos;      /* tipo 0..2; passos = ticks de 100 ms */
    int x, y, vidas, vel, obstaculo, gap;
    u32 seed;                           /* estado xorshift32, deterministico */
    int cartas[8], abertas, pares;      /* abertas: mascara de faces visiveis */
    int primeira, segunda, espera, tentativas;
    int itens;                          /* catch: itens resolvidos */
} Mini;

/* xorshift32: avanca o estado e devolve o proximo valor. */
H u32 mini_sorte(u32 *s) {
    u32 x = *s;
    if (!x) x = 0x9e3779b9u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return x;
}

/* Inteiro uniforme em [0, n), sem divisao e sem vies de modulo. */
H int mini_abaixo(u32 *s, u32 n) {
    u32 mascara = 1u;
    u32 r;
    while (mascara < n) mascara = (mascara << 1) | 1u;
    do {
        r = mini_sorte(s) & mascara;
    } while (r >= n);
    return (int)r;
}

/* Fisher-Yates: quatro pares 0,0,1,1,2,2,3,3. */
H void mini_embaralhar(Mini *m) {
    int i;
    for (i = 0; i < 8; i++) m->cartas[i] = i >> 1;
    for (i = 7; i > 0; i--) {
        int j = mini_abaixo(&m->seed, (u32)i + 1u);
        int t = m->cartas[i];
        m->cartas[i] = m->cartas[j];
        m->cartas[j] = t;
    }
}

H void mini_novo(Mini *m, int tipo, u32 seed) {
    int i;
    if (!m) return;
    if (tipo < 0) tipo = 0;
    if (tipo > 2) tipo = 2;
    m->tipo = tipo;
    m->pontos = 0;
    m->fim = 0;
    m->passos = 0;
    m->x = 1;
    m->y = 0;
    m->vidas = 3;
    m->vel = 0;
    m->obstaculo = 0;
    m->gap = 0;
    m->seed = seed ? seed : 0x9e3779b9u;
    m->abertas = 0;
    m->pares = 0;
    m->primeira = -1;
    m->segunda = -1;
    m->espera = 0;
    m->tentativas = 0;
    m->itens = 0;
    for (i = 0; i < 8; i++) m->cartas[i] = 0;

    if (m->tipo == 0) {
        m->obstaculo = mini_abaixo(&m->seed, MINI_CATCH_FAIXAS);
    } else if (m->tipo == 1) {
        m->x = MINI_VOO_X;
        m->y = 48;
        m->vidas = 1;
        m->obstaculo = MINI_VOO_X0;
        m->gap = 24 + mini_abaixo(&m->seed, 41u);
    } else {
        m->vidas = 0;
        mini_embaralhar(m);
    }
}

H int mini_passo_catch(Mini *m) {
    if (m->fim) return 0;
    m->passos++;
    if (m->passos >= MINI_CATCH_TEMPO) {
        m->fim = 1;
        return 1;
    }
    m->y += MINI_CATCH_QUEDA;
    if (m->y >= MINI_CATCH_LINHA) {
        if (m->obstaculo == m->x) {
            m->pontos++;
        } else if (m->vidas > 0) {
            m->vidas--;
        }
        m->itens++;
        if (m->vidas <= 0 || m->itens >= MINI_CATCH_ITENS) {
            m->fim = 1;
            return 1;
        }
        m->y = 0;
        m->obstaculo = mini_abaixo(&m->seed, MINI_CATCH_FAIXAS);
    }
    return 1;
}

H int mini_bate(int px, int py, int esq, int dir, int topo, int base) {
    int nx, ny, dx, dy;
    nx = px < esq ? esq : (px > dir ? dir : px);
    ny = py < 0 ? 0 : (py > topo ? topo : py);
    dx = px - nx;
    dy = py - ny;
    if (dx * dx + dy * dy <= MINI_VOO_RAIO * MINI_VOO_RAIO) return 1;
    nx = px < esq ? esq : (px > dir ? dir : px);
    ny = py < base ? base : (py > MINI_ALTURA ? MINI_ALTURA : py);
    dx = px - nx;
    dy = py - ny;
    return dx * dx + dy * dy <= MINI_VOO_RAIO * MINI_VOO_RAIO;
}

H int mini_passo_voo(Mini *m) {
    if (m->fim) return 0;
    m->passos++;
    m->vel += MINI_VOO_GRAV;
    if (m->vel > MINI_VOO_VELMAX) m->vel = MINI_VOO_VELMAX;
    m->y += m->vel;
    if (m->y < MINI_VOO_YMIN) {
        m->y = MINI_VOO_YMIN;
        if (m->vel < 0) m->vel = 0;
    }
    if (m->y > MINI_VOO_YMAX) {
        m->y = MINI_VOO_YMAX;
        if (m->vel > 0) m->vel = 0;
    }

    m->obstaculo -= MINI_VOO_PASSO;
    if (mini_bate(m->x, m->y, m->obstaculo, m->obstaculo + MINI_VOO_COLUNA,
                  m->gap - MINI_VOO_GAP / 2, m->gap + MINI_VOO_GAP / 2)) {
        m->vidas = 0;
        m->fim = 1;
        return 1;
    }
    if (m->obstaculo + MINI_VOO_COLUNA < m->x - MINI_VOO_RAIO) {
        m->pontos++;
        if (m->pontos >= MINI_VOO_MAX) {
            m->fim = 1;
            return 1;
        }
        m->obstaculo = MINI_VOO_XN;
        m->gap = 24 + mini_abaixo(&m->seed, 41u);
    }
    return 1;
}

H void mini_pontos_memoria(Mini *m) {
    m->pontos = m->pares * 100 - m->tentativas * 5;
    if (m->pontos < 0) m->pontos = 0;
}

H int mini_passo_memoria(Mini *m) {
    if (m->fim) return 0;
    m->passos++;
    if (m->passos >= MINI_MEM_TEMPO) {
        m->fim = 1;
        return 1;
    }
    if (m->espera > 0) {
        m->espera--;
        if (m->espera == 0) {
            if (m->primeira >= 0) m->abertas &= ~(1 << m->primeira);
            if (m->segunda >= 0) m->abertas &= ~(1 << m->segunda);
            m->primeira = -1;
            m->segunda = -1;
        }
    }
    return 1;
}

H void mini_acao_catch(Mini *m, int acao) {
    if (acao == 0) {
        if (m->x > 0) m->x--;
    } else if (acao == 1) {
        if (m->x < MINI_CATCH_FAIXAS - 1) m->x++;
    }
}

H void mini_acao_voo(Mini *m, int acao) {
    if (acao == 2) m->vel = MINI_VOO_FLAP;
}

H void mini_acao_memoria(Mini *m, int acao) {
    int bit;
    if (m->fim || m->espera > 0) return;
    if (acao < 0 || acao > 7) return;
    bit = 1 << acao;
    if (m->abertas & bit) return;       /* mesma carta, ja aberta ou par feito */
    if (m->primeira < 0) {
        m->primeira = acao;
        m->abertas |= bit;
        return;
    }
    m->segunda = acao;
    m->abertas |= bit;
    m->tentativas++;
    if (m->cartas[m->primeira] == m->cartas[acao]) {
        m->pares++;
        m->primeira = -1;
        m->segunda = -1;
        mini_pontos_memoria(m);
        if (m->pares >= 4) m->fim = 1;
    } else {
        m->espera = MINI_MEM_ESPERA;
        mini_pontos_memoria(m);
    }
}

H int mini_passo(Mini *m) {
    if (!m || m->fim) return 0;
    if (m->tipo == 0) return mini_passo_catch(m);
    if (m->tipo == 1) return mini_passo_voo(m);
    if (m->tipo == 2) return mini_passo_memoria(m);
    return 0;
}

H void mini_acao(Mini *m, int acao) {
    if (!m || m->fim) return;
    if (m->tipo == 0) {
        mini_acao_catch(m, acao);
    } else if (m->tipo == 1) {
        mini_acao_voo(m, acao);
    } else if (m->tipo == 2) {
        mini_acao_memoria(m, acao);
    }
}

#endif

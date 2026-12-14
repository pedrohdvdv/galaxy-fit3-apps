#ifndef JOGO_VELHA_LOGICA_H
#define JOGO_VELHA_LOGICA_H

/*
 * Jogo da velha 3x3 para ambiente freestanding.
 * Tabuleiro: vetor de 9 posicoes, 0 vazio, 1 X, 2 O.
 * Nao usa biblioteca padrao, alocacao dinamica nem estado global mutavel.
 */

static const u8 linhas_vitoria[8][3] = {
    {0u, 1u, 2u},
    {3u, 4u, 5u},
    {6u, 7u, 8u},
    {0u, 3u, 6u},
    {1u, 4u, 7u},
    {2u, 5u, 8u},
    {0u, 4u, 8u},
    {2u, 4u, 6u}
};

/* Retorna 0 em andamento, 1 para X, 2 para O ou 3 para empate. */
static int resultado(const u8 *b, u32 *linha)
{
    int i;

    if (linha != 0) {
        *linha = 0u;
    }

    for (i = 0; i < 8; ++i) {
        u8 a = b[linhas_vitoria[i][0]];
        u8 c = b[linhas_vitoria[i][1]];
        u8 d = b[linhas_vitoria[i][2]];

        if (a != 0u && a == c && a == d) {
            if (linha != 0) {
                *linha = ((u32)1u << linhas_vitoria[i][0]) |
                         ((u32)1u << linhas_vitoria[i][1]) |
                         ((u32)1u << linhas_vitoria[i][2]);
            }
            return (int)a;
        }
    }

    for (i = 0; i < 9; ++i) {
        if (b[i] == 0u) {
            return 0;
        }
    }

    return 3;
}

/* Procura uma casa que complete uma linha da marca indicada. */
static int completa_linha(const u8 *b, u8 marca)
{
    int i;

    for (i = 0; i < 8; ++i) {
        u8 p0 = b[linhas_vitoria[i][0]];
        u8 p1 = b[linhas_vitoria[i][1]];
        u8 p2 = b[linhas_vitoria[i][2]];

        if (p0 == marca && p1 == marca && p2 == 0u) {
            return (int)linhas_vitoria[i][2];
        }
        if (p0 == marca && p2 == marca && p1 == 0u) {
            return (int)linhas_vitoria[i][1];
        }
        if (p1 == marca && p2 == marca && p0 == 0u) {
            return (int)linhas_vitoria[i][0];
        }
    }

    return -1;
}

/* Escolhe uma casa vazia de forma deterministica a partir de sorte. */
static int casa_por_sorte(const u8 *b, u32 sorte)
{
    u32 total = 0u;
    u32 alvo;
    int i;

    for (i = 0; i < 9; ++i) {
        if (b[i] == 0u) {
            ++total;
        }
    }

    if (total == 0u) {
        return -1;
    }

    alvo = sorte % total;

    for (i = 0; i < 9; ++i) {
        if (b[i] == 0u) {
            if (alvo == 0u) {
                return i;
            }
            --alvo;
        }
    }

    return -1;
}

/*
 * Minimax com poda alfa-beta. A nota e positiva quando O vence e
 * negativa quando X vence; vitorias mais rapidas recebem peso maior.
 */
static int minimax(u8 *b, u8 vez, int profundidade, int alfa, int beta)
{
    int estado = resultado(b, 0);
    int melhor;
    int i;

    if (estado == 2) {
        return 10 - profundidade;
    }
    if (estado == 1) {
        return profundidade - 10;
    }
    if (estado == 3) {
        return 0;
    }

    if (vez == 2u) {
        melhor = -1000;

        for (i = 0; i < 9; ++i) {
            if (b[i] == 0u) {
                int valor;

                b[i] = vez;
                valor = minimax(b, 1u, profundidade + 1, alfa, beta);
                b[i] = 0u;

                if (valor > melhor) {
                    melhor = valor;
                }
                if (melhor > alfa) {
                    alfa = melhor;
                }
                if (beta <= alfa) {
                    break;
                }
            }
        }
    } else {
        melhor = 1000;

        for (i = 0; i < 9; ++i) {
            if (b[i] == 0u) {
                int valor;

                b[i] = vez;
                valor = minimax(b, 2u, profundidade + 1, alfa, beta);
                b[i] = 0u;

                if (valor < melhor) {
                    melhor = valor;
                }
                if (melhor < beta) {
                    beta = melhor;
                }
                if (beta <= alfa) {
                    break;
                }
            }
        }
    }

    return melhor;
}

/* Joga como O e devolve o indice escolhido, ou -1 se a partida terminou. */
static int jogada_cpu(const u8 *b, int nivel, u32 sorte)
{
    int i;

    if (resultado(b, 0) != 0) {
        return -1;
    }

    if (nivel <= 1) {
        return casa_por_sorte(b, sorte);
    }

    if (nivel == 2) {
        int escolha = completa_linha(b, 2u);

        if (escolha >= 0) {
            return escolha;
        }

        escolha = completa_linha(b, 1u);
        if (escolha >= 0) {
            return escolha;
        }

        return casa_por_sorte(b, sorte);
    }

    /* A abertura e a busca mais cara. Centro contra lateral ou canto;
       se X ja tem o centro, O precisa ocupar um canto. */
    int ocupadas = 0;
    for (i = 0; i < 9; i++) ocupadas += b[i] != 0;
    if (ocupadas == 1) {
        static const u8 cantos[] = {0, 2, 6, 8};
        return b[4] ? cantos[sorte % 4] : 4;
    }

    {
        u8 copia[9];
        int melhor = -1000;
        int alfa = -1000;
        int beta = 1000;
        int inicio = (int)(sorte % 9u);
        int escolha = -1;
        int k;

        for (i = 0; i < 9; ++i) {
            copia[i] = b[i];
        }

        for (k = 0; k < 9; ++k) {
            int valor;

            i = (inicio + k) % 9;
            if (copia[i] != 0u) {
                continue;
            }

            copia[i] = 2u;
            valor = minimax(copia, 1u, 1, alfa, beta);
            copia[i] = 0u;

            if (valor > melhor) {
                melhor = valor;
                escolha = i;
            }
            if (melhor > alfa) {
                alfa = melhor;
            }
        }

        return escolha;
    }
}

#endif

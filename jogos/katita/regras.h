#ifndef KATITA_REGRAS_H
#define KATITA_REGRAS_H

/*
 * Regras da Katita, uma calopsita branca com chapeu de cowboy.
 *
 * C freestanding para ARM Cortex-M4. Nao usa libc, libgcc, alocacao,
 * arquivos nem globais mutaveis. Os tipos u8, u16 e u32 vem do chamador
 * (inclua comum.h/ui.h antes deste arquivo, como nos outros jogos).
 *
 * O pai do app cuida do save em dois slots, versao e CRC. Este arquivo
 * apenas mantem o Pet em memoria; nao ha RTC nem promessa de tempo real.
 * O tempo que importa e o "tempo aberto" passado em pet_minutos().
 */

/* ---- limites de validacao e economia ---- */
#define PET_MAX_MOEDAS   1000000u
#define PET_MAX_XP       10000000u
#define PET_MAX_MIN      10000000u   /* minutos de app aberto (~19 anos) */
#define PET_MAX_CONT     10000000u   /* comidas, banhos, carinhos, jogos, ganhas */
#define PET_MAX_RECORDE  1000000u
#define PET_ESTOQUE_MAX  99u
#define PET_STAT_MAX     100u
#define PET_NIVEL_MAX    50u
#define PET_XP_NIVEL     400u        /* nivel = 1 + xp / 400, limitado a 50 */
#define PET_CARINHO_XP   4u          /* xp do carinho, no maximo 1 vez por minuto */
#define PET_COMER_XP     5u          /* xp por refeicao aceita */
#define PET_BANHO_XP     10u         /* xp por banho aceito */
#define PET_SONO_XP      10u         /* xp quando o sono enche a energia */
#define PET_PREMIO_TETO  10000u      /* nota maxima que vira moeda/xp */
#define PET_PREMIO_MOEDA 1000u       /* teto de moedas por partida */
#define PET_PREMIO_XP    500u        /* teto de xp por partida */
#define PET_CONQUISTA_PREMIO 50u     /* moedas e xp por conquista, pagos uma vez */

/*
 * Formato fixo e serializavel. Todos os campos u32 primeiro para o save
 * simples; os u8 e o vetor de estoque depois. Sem ponteiros.
 *
 * comprados: bit (1 << item) marca item ja comprado (0..15). Os itens 0..5
 * sao comidas consumiveis: o bit registra a primeira compra, mas o estoque
 * e que limita o uso. Os itens 6..15 sao cosmeticos e o bit e a posse.
 *
 * fracoes: cinco acumuladores de 6 bits (0..59), um por stat, para que a
 * taxa por hora seja exata sem float:
 *   bits 0..5   alimento
 *   bits 6..11  higiene
 *   bits 12..17 energia (acordado)
 *   bits 18..23 feliz
 *   bits 24..29 energia (dormindo)
 * Os bits 30..31 ficam zero.
 *
 * prox_carinho: primeiro minuto aberto em que o carinho volta a dar xp.
 * Nao e relogio de parede; e apenas o contador de minutos abertos.
 *
 * O struct tem 76 bytes no ARM (sem padding interno neste layout).
 */
typedef struct {
    u32 moedas, xp, minutos, comidas, banhos, carinhos, jogos, ganhas;
    u32 conquistas, comprados;
    u8 alimento, higiene, energia, feliz, dormindo;
    u8 chapeu, lenco, acessorio, decoracao, opcoes;
    u8 estoque[6];
    u32 recordes[3];
    u32 prox_carinho;
    u32 fracoes;
} Pet;

/* ---- utilidades internas ---- */

static inline u32 pet_limite(u32 v, u32 max)
{
    return v > max ? max : v;
}

static inline u32 pet_soma(u32 v, u32 d, u32 max)
{
    if (v >= max) {
        return max;
    }
    return d > max - v ? max : v + d;
}

static inline u8 pet_soma8(u8 v, u32 d)
{
    u32 x = (u32)v + d;
    return (u8)(x > PET_STAT_MAX ? PET_STAT_MAX : x);
}

static inline u32 pet_fracao(u32 f, int faixa)
{
    return (f >> (faixa * 6)) & 63u;
}

static inline u32 pet_fracao_post(u32 f, int faixa, u32 v)
{
    u32 desloca = (u32)faixa * 6u;
    return (f & ~(63u << desloca)) | ((v & 63u) << desloca);
}

static inline void pet_add_moedas(Pet *p, u32 v)
{
    p->moedas = pet_soma(p->moedas, v, PET_MAX_MOEDAS);
}

static inline void pet_add_xp(Pet *p, u32 v)
{
    p->xp = pet_soma(p->xp, v, PET_MAX_XP);
}

/* Nivel 1..50, monotonico no xp. Nao fica gravado; e sempre derivado. */
static inline int pet_nivel(const Pet *p)
{
    u32 n;

    if (!p) {
        return 1;
    }
    n = 1u + p->xp / PET_XP_NIVEL;
    return n > PET_NIVEL_MAX ? (int)PET_NIVEL_MAX : (int)n;
}

/* ---- ciclo de vida e validacao ---- */

static inline void pet_novo(Pet *p)
{
    u8 *b;
    u32 i;

    if (!p) {
        return;
    }

    /* Zera tambem eventual padding, para o CRC do save ser estavel. */
    b = (u8 *)p;
    for (i = 0; i < sizeof(Pet); ++i) {
        b[i] = 0;
    }

    p->moedas = 100u;
    p->alimento = 80u;
    p->higiene = 80u;
    p->energia = 90u;
    p->feliz = 85u;
    p->opcoes = 3u;          /* bit0 vibra, bit1 animacao; bit2 economia off */
    p->estoque[1] = 3u;      /* milho */
    p->estoque[2] = 2u;      /* maca */
}

static inline int pet_valido(const Pet *p)
{
    int i;

    if (!p) {
        return 0;
    }

    if (p->moedas > PET_MAX_MOEDAS || p->xp > PET_MAX_XP ||
        p->minutos > PET_MAX_MIN) {
        return 0;
    }
    if (p->comidas > PET_MAX_CONT || p->banhos > PET_MAX_CONT ||
        p->carinhos > PET_MAX_CONT || p->jogos > PET_MAX_CONT ||
        p->ganhas > PET_MAX_CONT) {
        return 0;
    }

    if (p->conquistas > 0xffu || p->comprados > 0xffffu) {
        return 0;
    }

    if (p->alimento > PET_STAT_MAX || p->higiene > PET_STAT_MAX ||
        p->energia > PET_STAT_MAX || p->feliz > PET_STAT_MAX) {
        return 0;
    }
    if (p->dormindo > 1u || p->opcoes > 7u) {
        return 0;
    }
    if (p->chapeu > 4u || p->lenco > 3u ||
        p->acessorio > 2u || p->decoracao > 1u) {
        return 0;
    }

    for (i = 0; i < 6; ++i) {
        if (p->estoque[i] > PET_ESTOQUE_MAX) {
            return 0;
        }
    }
    for (i = 0; i < 3; ++i) {
        if (p->recordes[i] > PET_MAX_RECORDE) {
            return 0;
        }
    }

    if ((p->fracoes >> 30) != 0u) {
        return 0;
    }
    for (i = 0; i < 5; ++i) {
        if (pet_fracao(p->fracoes, i) > 59u) {
            return 0;
        }
    }

    /* O carinho so pode ter cooldown ate o proximo minuto aberto. */
    if (p->prox_carinho > p->minutos + 1u) {
        return 0;
    }

    /* Costume padrao e implicito: cowboy, cachecol marrom, sem extras. */
    if (p->chapeu != 0u &&
        (p->comprados & (1u << (p->chapeu + 5u))) == 0u) {
        return 0;
    }
    if (p->lenco != 0u &&
        (p->comprados & (1u << (p->lenco + 9u))) == 0u) {
        return 0;
    }
    if (p->acessorio == 1u && (p->comprados & (1u << 13)) == 0u) {
        return 0;
    }
    if (p->acessorio == 2u && (p->comprados & (1u << 14)) == 0u) {
        return 0;
    }
    if (p->decoracao == 1u && (p->comprados & (1u << 15)) == 0u) {
        return 0;
    }

    return 1;
}

/* ---- catalogo ---- */

/* Indices: 0..5 comidas, 6..9 chapeus, 10..12 cachecois, 13..14 oculos,
 * 15 cacto de decoracao. Devolve "?" fora da faixa. */
static inline const char *pet_item_nome(int item)
{
    switch (item) {
    case 0:  return "Painco";
    case 1:  return "Milho";
    case 2:  return "Maca";
    case 3:  return "Cenoura";
    case 4:  return "Banana";
    case 5:  return "Girassol";
    case 6:  return "Xerife";
    case 7:  return "Sombrero";
    case 8:  return "Magico";
    case 9:  return "Coroa";
    case 10: return "Cachecol vermelho";
    case 11: return "Cachecol azul";
    case 12: return "Cachecol dourado";
    case 13: return "Oculos";
    case 14: return "Estrela";
    case 15: return "Cacto";
    default: return "?";
    }
}

/* Preco em moedas. Item 0 e livre; devolve -1 fora da faixa. */
static inline int pet_preco(int item)
{
    switch (item) {
    case 0:  return 0;
    case 1:  return 5;
    case 2:  return 8;
    case 3:  return 10;
    case 4:  return 12;
    case 5:  return 15;
    case 6:  return 150;
    case 7:  return 250;
    case 8:  return 400;
    case 9:  return 1000;
    case 10: return 50;
    case 11: return 50;
    case 12: return 300;
    case 13: return 200;
    case 14: return 350;
    case 15: return 120;
    default: return -1;
    }
}

/* ---- cuidados ---- */

static inline void pet_alimenta(Pet *p, int item)
{
    u32 comida = 0u;
    u32 alegria = 0u;

    switch (item) {
    case 0: comida = 10u; alegria = 1u;  break;
    case 1: comida = 20u; alegria = 3u;  break;
    case 2: comida = 25u; alegria = 5u;  break;
    case 3: comida = 30u; alegria = 4u;  break;
    case 4: comida = 35u; alegria = 8u;  break;
    case 5: comida = 20u; alegria = 15u; break;
    default: return;
    }

    p->alimento = pet_soma8(p->alimento, comida);
    p->feliz = pet_soma8(p->feliz, alegria);
}

/*
 * Alimenta com o item 0..5. O painco (0) e livre e nao gasta estoque.
 * Nao come dormindo nem com o papo cheio; assim o contador de refeicoes
 * nao pode ser farmado de graca. Cada refeicao aceita da PET_COMER_XP.
 * Devolve 1 se comeu, 0 se recusou.
 */
static inline int pet_comer(Pet *p, int food)
{
    if (!p || food < 0 || food > 5 || p->dormindo) {
        return 0;
    }
    if (p->alimento >= PET_STAT_MAX) {
        return 0;
    }
    if (food > 0 && p->estoque[food] == 0u) {
        return 0;
    }
    if (food > 0) {
        --p->estoque[food];
    }

    pet_alimenta(p, food);
    p->comidas = pet_soma(p->comidas, 1u, PET_MAX_CONT);
    pet_add_xp(p, PET_COMER_XP);
    return 1;
}

/*
 * Carinho: sempre conta e sempre sobe um pouco a alegria; o xp e limitado
 * a uma vez por minuto aberto (prox_carinho). Nao da moedas.
 */
static inline int pet_carinho(Pet *p)
{
    if (!p || p->dormindo) {
        return 0;
    }

    p->carinhos = pet_soma(p->carinhos, 1u, PET_MAX_CONT);
    p->feliz = pet_soma8(p->feliz, 3u);

    if (p->minutos >= p->prox_carinho) {
        pet_add_xp(p, PET_CARINHO_XP);
        p->prox_carinho = p->minutos + 1u;
    }
    return 1;
}

/* Banho so quando esta sujo; enche a higiene, conta e da PET_BANHO_XP. */
static inline int pet_banho(Pet *p)
{
    if (!p || p->dormindo || p->higiene >= PET_STAT_MAX) {
        return 0;
    }

    p->higiene = (u8)PET_STAT_MAX;
    p->banhos = pet_soma(p->banhos, 1u, PET_MAX_CONT);
    pet_add_xp(p, PET_BANHO_XP);
    return 1;
}

/* Alterna dormir/acordar. Ao mudar, zera a fracao de energia do sono. */
static inline void pet_dormir(Pet *p)
{
    if (!p) {
        return;
    }

    p->dormindo = p->dormindo ? 0u : 1u;
    p->fracoes = pet_fracao_post(p->fracoes, 4, 0u);
}

/*
 * Aplica minutos de app aberto. Acordado: -5 alimento, -3 higiene,
 * -4 energia e -3 feliz por hora. Dormindo: +15 energia por hora e os
 * outros stats ficam parados. Quando o sono leva a energia de <100 para
 * 100, paga PET_SONO_XP uma unica vez. As fracoes de 1/60 guardam os restos.
 * Nunca deixa stat negativo; a Katita nao morre.
 */
static inline u32 pet_desgasta(u32 f, int faixa, u32 taxa, u32 minutos, u8 *stat)
{
    u32 total = pet_fracao(f, faixa) + minutos * taxa;
    u32 perde = total / 60u;

    f = pet_fracao_post(f, faixa, total % 60u);
    if ((u32)*stat > perde) {
        *stat = (u8)((u32)*stat - perde);
    } else {
        *stat = 0u;
    }
    return f;
}

static inline void pet_minutos(Pet *p, u32 minutes)
{
    u32 falta;

    if (!p || minutes == 0u || p->minutos >= PET_MAX_MIN) {
        return;
    }

    falta = PET_MAX_MIN - p->minutos;
    if (minutes > falta) {
        minutes = falta;
    }
    if (minutes == 0u) {
        return;
    }

    if (p->dormindo) {
        u32 total = pet_fracao(p->fracoes, 4) + minutes * 15u;
        u32 ganho = total / 60u;

        p->fracoes = pet_fracao_post(p->fracoes, 4, total % 60u);
        if (p->energia < PET_STAT_MAX) {
            u32 e = (u32)p->energia + ganho;

            if (e >= PET_STAT_MAX) {
                p->energia = (u8)PET_STAT_MAX;
                p->fracoes = pet_fracao_post(p->fracoes, 4, 0u);
                pet_add_xp(p, PET_SONO_XP);
            } else {
                p->energia = (u8)e;
            }
        } else {
            p->fracoes = pet_fracao_post(p->fracoes, 4, 0u);
        }
    } else {
        p->fracoes = pet_desgasta(p->fracoes, 0, 5u, minutes, &p->alimento);
        p->fracoes = pet_desgasta(p->fracoes, 1, 3u, minutes, &p->higiene);
        p->fracoes = pet_desgasta(p->fracoes, 2, 4u, minutes, &p->energia);
        p->fracoes = pet_desgasta(p->fracoes, 3, 3u, minutes, &p->feliz);
    }

    p->minutos += minutes;
}

/* ---- loja e costume ---- */

/*
 * Compra um item. Comida (1..5) entra no estoque, com teto 99; se estiver
 * cheio, falha sem cobrar. Cosmetico (6..15) so pode ser comprado uma vez.
 * Item 0 (painco) e livre: devolve 1 sem cobrar nem mexer no estoque, para
 * a tela de compra nao mostrar erro. Devolve 1 se comprou, 0 se recusou.
 */
static inline int pet_comprar(Pet *p, int item)
{
    int preco;

    if (!p || item < 0 || item > 15) {
        return 0;
    }
    if (item == 0) {
        p->comprados |= 1u;
        return 1;
    }

    preco = pet_preco(item);
    if (preco < 0) {
        return 0;
    }

    if (item <= 5) {
        if (p->estoque[item] >= PET_ESTOQUE_MAX) {
            return 0;
        }
        if (p->moedas < (u32)preco) {
            return 0;
        }
        p->moedas -= (u32)preco;
        ++p->estoque[item];
        p->comprados |= 1u << item;
        return 1;
    }

    if ((p->comprados & (1u << item)) != 0u) {
        return 0;
    }
    if (p->moedas < (u32)preco) {
        return 0;
    }

    p->moedas -= (u32)preco;
    p->comprados |= 1u << item;
    return 1;
}

/*
 * Equipa um cosmetico possuido. Equipar o mesmo item de novo volta ao
 * padrao (chapeu cowboy, cachecol marrom, sem oculos/decoracao).
 * Devolve 1 se mudou, 0 se nao possui ou o indice e invalido.
 */
static inline int pet_equipar(Pet *p, int item)
{
    if (!p || item < 6 || item > 15) {
        return 0;
    }
    if ((p->comprados & (1u << item)) == 0u) {
        return 0;
    }

    if (item <= 9) {
        u8 novo = (u8)(item - 5);
        p->chapeu = p->chapeu == novo ? 0u : novo;
    } else if (item <= 12) {
        u8 novo = (u8)(item - 9);
        p->lenco = p->lenco == novo ? 0u : novo;
    } else if (item == 13) {
        p->acessorio = p->acessorio == 1u ? 0u : 1u;
    } else if (item == 14) {
        p->acessorio = p->acessorio == 2u ? 0u : 2u;
    } else {
        p->decoracao = p->decoracao ? 0u : 1u;
    }
    return 1;
}

/* ---- partidas e conquistas ---- */

/*
 * Registra o fim de uma partida (game 0..2). Nota negativa vale 0 para
 * premio, mas a partida conta em jogos. O recorde e o maior valor nao
 * negativo, sem o corte do premio. A recompensa e normalizada por jogo:
 *   0: moedas = s*2, xp = s>0 ? 5 + s/2 : 0
 *   1: moedas = s*4, xp = s>0 ? 5 + s   : 0
 *   2: moedas = s/10, xp = s>0 ? 5 + s/20 : 0
 * s e limitado a PET_PREMIO_TETO antes da conta; depois moedas e xp sao
 * limitados a PET_PREMIO_MOEDA e PET_PREMIO_XP. Zero/negativo nao paga.
 * Nao paga conquistas; chame pet_conquistas() depois.
 */
static inline void pet_premio(Pet *p, int game, int score)
{
    u32 s;
    u32 premio;

    if (!p || game < 0 || game > 2) {
        return;
    }

    s = score < 0 ? 0u : (u32)score;
    s = pet_limite(s, PET_MAX_RECORDE);
    if (s > p->recordes[game]) {
        p->recordes[game] = s;
    }

    p->jogos = pet_soma(p->jogos, 1u, PET_MAX_CONT);

    premio = s > PET_PREMIO_TETO ? PET_PREMIO_TETO : s;
    {
        u32 moedas;
        u32 xp;

        /* premio <= 10000: as multiplicacoes abaixo cabem em u32. */
        if (game == 0) {
            moedas = premio * 2u;
            xp = premio > 0u ? 5u + premio / 2u : 0u;
        } else if (game == 1) {
            moedas = premio * 4u;
            xp = premio > 0u ? 5u + premio : 0u;
        } else {
            moedas = premio / 10u;
            xp = premio > 0u ? 5u + premio / 20u : 0u;
        }

        if (moedas > PET_PREMIO_MOEDA) {
            moedas = PET_PREMIO_MOEDA;
        }
        if (xp > PET_PREMIO_XP) {
            xp = PET_PREMIO_XP;
        }
        pet_add_moedas(p, moedas);
        pet_add_xp(p, xp);
        p->ganhas = pet_soma(p->ganhas, moedas, PET_MAX_CONT);
    }
}

/*
 * Confere as oito conquistas, paga 50 moedas + 50 xp por cada nova e
 * devolve a mascara das que acabaram de ser pagas (0 se nenhuma).
 * Pode desbloquear em cadeia (xp sobe o nivel, moedas sobem "ganhas").
 *
 * bit 0 primeira refeicao       bit 4 cinco cosmeticos
 * bit 1 primeiro banho          bit 5 1000 moedas ganhas
 * bit 2 100 carinhos            bit 6 nivel 20
 * bit 3 100 refeicoes           bit 7 100 partidas
 */
static inline int pet_conquistas(Pet *p)
{
    u32 pagas = 0u;
    int volta;

    if (!p) {
        return 0;
    }

    for (volta = 0; volta < 8; ++volta) {
        u32 pode = 0u;
        u32 novos;
        u32 cosmeticos = p->comprados & 0xffc0u;
        int n = 0;
        int i;

        if (p->comidas >= 1u)   pode |= 1u << 0;
        if (p->banhos >= 1u)    pode |= 1u << 1;
        if (p->carinhos >= 100u) pode |= 1u << 2;
        if (p->comidas >= 100u) pode |= 1u << 3;

        while (cosmeticos != 0u) {
            n += (int)(cosmeticos & 1u);
            cosmeticos >>= 1;
        }
        if (n >= 5) {
            pode |= 1u << 4;
        }

        if (p->ganhas >= 1000u) pode |= 1u << 5;
        if (pet_nivel(p) >= 20) pode |= 1u << 6;
        if (p->jogos >= 100u)   pode |= 1u << 7;

        novos = pode & ~p->conquistas;
        if (novos == 0u) {
            break;
        }

        for (i = 0; i < 8; ++i) {
            if ((novos & (1u << i)) != 0u) {
                p->conquistas |= 1u << i;
                pet_add_moedas(p, PET_CONQUISTA_PREMIO);
                pet_add_xp(p, PET_CONQUISTA_PREMIO);
                p->ganhas = pet_soma(p->ganhas, PET_CONQUISTA_PREMIO,
                                     PET_MAX_CONT);
            }
        }
        pagas |= novos;
    }

    return (int)pagas;
}

#endif

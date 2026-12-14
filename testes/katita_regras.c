/* Teste freestanding das regras da Katita, no mesmo alvo dos jogos.
 * Compile com arm-none-eabi-gcc e rode a funcao testar() (ver testes/logica.py). */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
#include "../jogos/katita/regras.h"

#define EXIGE(x) do { if (!(x)) return __LINE__; } while (0)

static int basico(void)
{
    Pet p;
    int nivel = 0;

    pet_novo(&p);
    EXIGE(pet_valido(&p));
    EXIGE(!pet_valido(0));
    EXIGE(p.moedas == 100u);
    EXIGE(p.estoque[0] == 0u && p.estoque[1] == 3u && p.estoque[2] == 2u);
    EXIGE(p.alimento >= 80u && p.alimento <= 100u);
    EXIGE(p.higiene >= 80u && p.higiene <= 100u);
    EXIGE(p.energia >= 80u && p.energia <= 100u);
    EXIGE(p.feliz >= 80u && p.feliz <= 100u);
    EXIGE(p.opcoes == 3u);
    EXIGE(p.chapeu == 0u && p.lenco == 0u);
    EXIGE(p.acessorio == 0u && p.decoracao == 0u);
    EXIGE(p.dormindo == 0u && p.comprados == 0u && p.conquistas == 0u);
    EXIGE(sizeof(Pet) <= 256u);
    EXIGE(pet_nivel(&p) == 1);

    EXIGE(pet_preco(0) == 0);
    EXIGE(pet_preco(1) == 5 && pet_preco(2) == 8 && pet_preco(3) == 10);
    EXIGE(pet_preco(4) == 12 && pet_preco(5) == 15);
    EXIGE(pet_preco(6) == 150 && pet_preco(7) == 250);
    EXIGE(pet_preco(8) == 400 && pet_preco(9) == 1000);
    EXIGE(pet_preco(10) == 50 && pet_preco(11) == 50 && pet_preco(12) == 300);
    EXIGE(pet_preco(13) == 200 && pet_preco(14) == 350 && pet_preco(15) == 120);
    EXIGE(pet_preco(-1) == -1 && pet_preco(16) == -1);

    EXIGE(pet_item_nome(0)[0] == 'P');
    EXIGE(pet_item_nome(15)[0] == 'C');
    EXIGE(pet_item_nome(16)[0] == '?');
    EXIGE(pet_item_nome(-1)[0] == '?');

    for (u32 xp = 0; xp <= PET_MAX_XP; xp += 137u) {
        p.xp = xp;
        int n = pet_nivel(&p);
        EXIGE(n >= 1 && n <= 50 && n >= nivel);
        nivel = n;
    }
    p.xp = PET_MAX_XP;
    EXIGE(pet_nivel(&p) == 50);
    p.xp = (u32)(20 - 1) * PET_XP_NIVEL;
    EXIGE(pet_nivel(&p) == 20);
    return 0;
}

static int comidas(void)
{
    Pet p;

    pet_novo(&p);
    EXIGE(pet_comer(&p, 0) == 1);
    EXIGE(p.alimento == 90u && p.feliz == 86u && p.comidas == 1u);
    EXIGE(p.estoque[0] == 0u && p.estoque[1] == 3u);
    EXIGE(p.xp == PET_COMER_XP);

    EXIGE(pet_comer(&p, 1) == 1);
    EXIGE(p.alimento == 100u && p.feliz == 89u && p.comidas == 2u);
    EXIGE(p.estoque[1] == 2u && p.xp == 2u * PET_COMER_XP);

    /* Papo cheio: nao come, nao gasta estoque e nao da xp. */
    EXIGE(pet_comer(&p, 2) == 0);
    EXIGE(p.estoque[2] == 2u && p.comidas == 2u);
    EXIGE(p.xp == 2u * PET_COMER_XP);

    p.alimento = 0u;
    p.feliz = 0u;
    EXIGE(pet_comer(&p, 1) == 1);
    EXIGE(p.estoque[1] == 1u && p.alimento == 20u && p.feliz == 3u);
    EXIGE(pet_comer(&p, 1) == 1);
    EXIGE(p.estoque[1] == 0u && p.alimento == 40u && p.feliz == 6u);
    EXIGE(pet_comer(&p, 1) == 0);
    EXIGE(p.alimento == 40u && p.comidas == 4u);
    EXIGE(p.xp == 4u * PET_COMER_XP);

    EXIGE(pet_comer(&p, -1) == 0);
    EXIGE(pet_comer(&p, 6) == 0);
    p.dormindo = 1u;
    EXIGE(pet_comer(&p, 0) == 0);
    EXIGE(p.xp == 4u * PET_COMER_XP);
    p.dormindo = 0u;

    /* Painco e livre, mas respeita o papo cheio. */
    p.alimento = 0u;
    p.estoque[0] = 0u;
    EXIGE(pet_comer(&p, 0) == 1);
    EXIGE(p.alimento == 10u && p.estoque[0] == 0u);
    EXIGE(p.xp == 5u * PET_COMER_XP);
    return 0;
}

static int carinho_e_banho(void)
{
    Pet p;

    pet_novo(&p);
    EXIGE(pet_carinho(&p) == 1);
    EXIGE(p.carinhos == 1u && p.xp == PET_CARINHO_XP);
    EXIGE(p.feliz == 88u);

    /* Mesmo minuto: conta o carinho, mas nao repete o xp. */
    EXIGE(pet_carinho(&p) == 1);
    EXIGE(p.carinhos == 2u && p.xp == PET_CARINHO_XP);
    EXIGE(p.feliz == 91u);

    pet_minutos(&p, 1u);
    u32 xp = p.xp;
    EXIGE(pet_carinho(&p) == 1);
    EXIGE(p.carinhos == 3u && p.xp == xp + PET_CARINHO_XP);

    p.dormindo = 1u;
    EXIGE(pet_carinho(&p) == 0);
    p.dormindo = 0u;

    pet_novo(&p);
    EXIGE(pet_banho(&p) == 1);
    EXIGE(p.higiene == 100u && p.banhos == 1u);
    EXIGE(p.xp == PET_BANHO_XP);
    EXIGE(pet_banho(&p) == 0);
    EXIGE(p.banhos == 1u && p.xp == PET_BANHO_XP);
    p.dormindo = 1u;
    p.higiene = 50u;
    EXIGE(pet_banho(&p) == 0);
    EXIGE(p.xp == PET_BANHO_XP);
    return 0;
}

static int tempo(void)
{
    Pet p;

    pet_novo(&p);
    pet_minutos(&p, 60u);
    EXIGE(p.minutos == 60u);
    EXIGE(p.alimento == 75u && p.higiene == 77u);
    EXIGE(p.energia == 86u && p.feliz == 82u);

    /* Um minuto nao fecha a hora; as fracoes guardam o resto. */
    pet_minutos(&p, 1u);
    EXIGE(p.alimento == 75u && p.higiene == 77u);
    EXIGE(p.energia == 86u && p.feliz == 82u);

    /* Com 11 min o alimento fecha a hora; os outros ainda nao. */
    pet_minutos(&p, 11u);
    EXIGE(p.minutos == 72u);
    EXIGE(p.alimento == 74u && p.higiene == 77u);
    EXIGE(p.energia == 86u && p.feliz == 82u);

    /* Aos 80 min cada stat ja perdeu uma unidade. */
    pet_minutos(&p, 8u);
    EXIGE(p.minutos == 80u);
    EXIGE(p.alimento == 74u && p.higiene == 76u);
    EXIGE(p.energia == 85u && p.feliz == 81u);

    /* Dormindo: so energia sobe, e os outros stats ficam parados. */
    p.alimento = 50u;
    p.higiene = 50u;
    p.feliz = 50u;
    p.energia = 0u;
    pet_dormir(&p);
    EXIGE(p.dormindo == 1u);
    pet_minutos(&p, 60u);
    EXIGE(p.alimento == 50u && p.higiene == 50u && p.feliz == 50u);
    EXIGE(p.energia == 15u && p.xp == 0u);
    pet_minutos(&p, 4u);
    EXIGE(p.energia == 16u && p.xp == 0u);
    pet_dormir(&p);
    EXIGE(p.dormindo == 0u);

    /* Soneca que enche a energia paga PET_SONO_XP uma unica vez. */
    pet_novo(&p);
    p.energia = 99u;
    pet_dormir(&p);
    pet_minutos(&p, 4u);
    EXIGE(p.energia == 100u && p.xp == PET_SONO_XP);
    pet_minutos(&p, 60u);
    EXIGE(p.energia == 100u && p.xp == PET_SONO_XP);
    pet_dormir(&p);
    EXIGE(p.dormindo == 0u);

    /* Nunca morre: stats param em zero. */
    p.alimento = 0u;
    p.higiene = 0u;
    p.energia = 0u;
    p.feliz = 0u;
    pet_minutos(&p, 600u);
    EXIGE(p.alimento == 0u && p.higiene == 0u);
    EXIGE(p.energia == 0u && p.feliz == 0u);

    /* Teto de minutos e entrada enorme nao estouram. */
    pet_novo(&p);
    pet_minutos(&p, 0xffffffffu);
    EXIGE(p.minutos == PET_MAX_MIN);
    EXIGE(pet_valido(&p));
    pet_minutos(&p, 100u);
    EXIGE(p.minutos == PET_MAX_MIN);
    return 0;
}

static int loja(void)
{
    Pet p;

    pet_novo(&p);
    EXIGE(pet_comprar(&p, 1) == 1);
    EXIGE(p.moedas == 95u && p.estoque[1] == 4u);
    EXIGE((p.comprados & (1u << 1)) != 0u);
    EXIGE(pet_comprar(&p, 1) == 1);
    EXIGE(p.moedas == 90u && p.estoque[1] == 5u);

    p.moedas = 4u;
    EXIGE(pet_comprar(&p, 1) == 0);
    EXIGE(p.moedas == 4u && p.estoque[1] == 5u);

    p.moedas = 100u;
    p.estoque[1] = PET_ESTOQUE_MAX;
    EXIGE(pet_comprar(&p, 1) == 0);
    EXIGE(p.moedas == 100u && p.estoque[1] == PET_ESTOQUE_MAX);

    EXIGE(pet_comprar(&p, 0) == 1);
    EXIGE((p.comprados & 1u) != 0u);
    EXIGE(p.moedas == 100u && p.estoque[0] == 0u);
    EXIGE(pet_comprar(&p, -1) == 0);
    EXIGE(pet_comprar(&p, 16) == 0);

    pet_novo(&p);
    EXIGE(pet_comprar(&p, 10) == 1);
    EXIGE(p.moedas == 50u && (p.comprados & (1u << 10)) != 0u);
    EXIGE(pet_comprar(&p, 10) == 0);
    EXIGE(p.moedas == 50u);

    p.moedas = 49u;
    EXIGE(pet_comprar(&p, 11) == 0);
    EXIGE(p.moedas == 49u && (p.comprados & (1u << 11)) == 0u);
    EXIGE(pet_valido(&p));
    return 0;
}

static int costumes(void)
{
    Pet p;

    pet_novo(&p);
    EXIGE(pet_equipar(&p, 6) == 0);
    EXIGE(pet_equipar(&p, 5) == 0);
    EXIGE(pet_equipar(&p, 16) == 0);

    p.comprados |= 1u << 6;
    EXIGE(pet_equipar(&p, 6) == 1);
    EXIGE(p.chapeu == 1u && pet_valido(&p));
    EXIGE(pet_equipar(&p, 6) == 1);
    EXIGE(p.chapeu == 0u && pet_valido(&p));

    p.comprados |= 1u << 7;
    EXIGE(pet_equipar(&p, 7) == 1);
    EXIGE(p.chapeu == 2u && pet_valido(&p));

    p.comprados |= 1u << 10;
    EXIGE(pet_equipar(&p, 10) == 1);
    EXIGE(p.lenco == 1u && pet_valido(&p));

    p.comprados |= 1u << 13;
    EXIGE(pet_equipar(&p, 13) == 1);
    EXIGE(p.acessorio == 1u && pet_valido(&p));

    p.comprados |= 1u << 14;
    EXIGE(pet_equipar(&p, 14) == 1);
    EXIGE(p.acessorio == 2u && pet_valido(&p));

    p.comprados |= 1u << 15;
    EXIGE(pet_equipar(&p, 15) == 1);
    EXIGE(p.decoracao == 1u && pet_valido(&p));
    EXIGE(pet_equipar(&p, 15) == 1);
    EXIGE(p.decoracao == 0u && pet_valido(&p));
    return 0;
}

static int premios(void)
{
    Pet p;
    u32 moedas;

    /* Pega Milho: 1, 10 e 30 pontos. */
    pet_novo(&p);
    moedas = p.moedas;
    pet_premio(&p, 0, 1);
    EXIGE(p.recordes[0] == 1u);
    EXIGE(p.moedas == moedas + 2u);
    EXIGE(p.ganhas == 2u && p.xp == 5u && p.jogos == 1u);

    pet_premio(&p, 0, 10);
    EXIGE(p.recordes[0] == 10u);
    EXIGE(p.moedas == moedas + 2u + 20u);
    EXIGE(p.ganhas == 22u && p.xp == 5u + 10u && p.jogos == 2u);

    pet_premio(&p, 0, 30);
    EXIGE(p.recordes[0] == 30u);
    EXIGE(p.moedas == moedas + 2u + 20u + 60u);
    EXIGE(p.ganhas == 82u && p.xp == 5u + 10u + 20u && p.jogos == 3u);

    /* Nota menor mantem o recorde, mas ainda paga a partida. */
    pet_premio(&p, 0, 10);
    EXIGE(p.recordes[0] == 30u);
    EXIGE(p.moedas == moedas + 82u + 20u);
    EXIGE(p.xp == 35u + 10u && p.jogos == 4u);
    EXIGE(pet_valido(&p));

    /* Voo no Deserto: 1, 10 e 30 pontos. */
    pet_novo(&p);
    moedas = p.moedas;
    pet_premio(&p, 1, 1);
    EXIGE(p.recordes[1] == 1u);
    EXIGE(p.moedas == moedas + 4u);
    EXIGE(p.ganhas == 4u && p.xp == 6u && p.jogos == 1u);

    pet_premio(&p, 1, 10);
    EXIGE(p.recordes[1] == 10u);
    EXIGE(p.moedas == moedas + 4u + 40u);
    EXIGE(p.ganhas == 44u && p.xp == 6u + 15u && p.jogos == 2u);

    pet_premio(&p, 1, 30);
    EXIGE(p.recordes[1] == 30u);
    EXIGE(p.moedas == moedas + 4u + 40u + 120u);
    EXIGE(p.ganhas == 164u && p.xp == 6u + 15u + 35u && p.jogos == 3u);
    EXIGE(pet_valido(&p));

    /* Memoria Western: 380 pontos e notas sem premio. */
    pet_novo(&p);
    moedas = p.moedas;
    pet_premio(&p, 2, 380);
    EXIGE(p.recordes[2] == 380u);
    EXIGE(p.moedas == moedas + 38u);
    EXIGE(p.ganhas == 38u && p.xp == 24u && p.jogos == 1u);

    pet_premio(&p, 2, 0);
    pet_premio(&p, 2, -5);
    EXIGE(p.recordes[2] == 380u);
    EXIGE(p.moedas == moedas + 38u && p.xp == 24u && p.jogos == 3u);

    /* Tetos: nota enorme nao passa de 1000 moedas / 500 xp. */
    pet_premio(&p, 2, 1000000);
    EXIGE(p.recordes[2] == PET_MAX_RECORDE);
    EXIGE(p.moedas == moedas + 38u + PET_PREMIO_MOEDA);
    EXIGE(p.xp == 24u + PET_PREMIO_XP);
    EXIGE(p.ganhas == 38u + PET_PREMIO_MOEDA);
    EXIGE(pet_valido(&p));

    pet_novo(&p);
    pet_premio(&p, 0, 1000000);
    EXIGE(p.moedas == 100u + PET_PREMIO_MOEDA && p.xp == PET_PREMIO_XP);
    pet_novo(&p);
    pet_premio(&p, 1, 1000000);
    EXIGE(p.moedas == 100u + PET_PREMIO_MOEDA && p.xp == PET_PREMIO_XP);
    pet_novo(&p);
    pet_premio(&p, 2, 1000000);
    EXIGE(p.moedas == 100u + PET_PREMIO_MOEDA && p.xp == PET_PREMIO_XP);

    /* Zero/negativo nao paga e jogo invalido nao conta. */
    pet_novo(&p);
    pet_premio(&p, 0, 0);
    pet_premio(&p, 1, -1);
    EXIGE(p.moedas == 100u && p.xp == 0u && p.ganhas == 0u);
    EXIGE(p.jogos == 2u && p.recordes[0] == 0u && p.recordes[1] == 0u);
    pet_premio(&p, 3, 10);
    pet_premio(&p, -1, 10);
    EXIGE(p.jogos == 2u);
    EXIGE(pet_valido(&p));
    return 0;
}

static int conquistas(void)
{
    Pet p;
    int n;

    /* Primeira refeicao: +XP da comida e +50 da conquista. */
    pet_novo(&p);
    EXIGE(pet_conquistas(&p) == 0);
    EXIGE(pet_comer(&p, 0) == 1);
    n = pet_conquistas(&p);
    EXIGE(n == 1);
    EXIGE(p.conquistas == 1u);
    EXIGE(p.moedas == 150u && p.xp == PET_COMER_XP + 50u && p.ganhas == 50u);
    EXIGE(pet_conquistas(&p) == 0);
    EXIGE(p.moedas == 150u && p.xp == PET_COMER_XP + 50u && p.ganhas == 50u);

    /* Primeiro banho: +XP do banho e +50 da conquista. */
    pet_novo(&p);
    EXIGE(pet_banho(&p) == 1);
    EXIGE(pet_conquistas(&p) == 2);
    EXIGE(p.moedas == 150u && p.xp == PET_BANHO_XP + 50u && p.ganhas == 50u);

    /* 100 carinhos. */
    pet_novo(&p);
    for (int i = 0; i < 100; ++i) {
        EXIGE(pet_carinho(&p) == 1);
    }
    EXIGE(pet_conquistas(&p) == 4);
    EXIGE(p.moedas == 150u && p.xp == 50u + PET_CARINHO_XP);

    /* 100 refeicoes tambem desbloqueia a primeira. */
    pet_novo(&p);
    p.comidas = 100u;
    EXIGE(pet_conquistas(&p) == (1 | 8));
    EXIGE(p.moedas == 200u && p.xp == 100u && p.ganhas == 100u);

    /* Cinco cosmeticos. */
    pet_novo(&p);
    p.moedas = 5000u;
    EXIGE(pet_comprar(&p, 6) == 1);
    EXIGE(pet_comprar(&p, 7) == 1);
    EXIGE(pet_comprar(&p, 8) == 1);
    EXIGE(pet_comprar(&p, 9) == 1);
    EXIGE(pet_comprar(&p, 10) == 1);
    EXIGE(pet_conquistas(&p) == 16);
    EXIGE(p.moedas == 5000u - 1850u + 50u);
    EXIGE(p.ganhas == 50u && pet_valido(&p));

    /* 1000 moedas ganhas. */
    pet_novo(&p);
    p.ganhas = 1000u;
    EXIGE(pet_conquistas(&p) == 32);
    EXIGE(p.ganhas == 1050u && p.moedas == 150u && p.xp == 50u);

    /* Nivel 20. */
    pet_novo(&p);
    p.xp = (u32)(20 - 1) * PET_XP_NIVEL;
    EXIGE(pet_conquistas(&p) == 64);
    EXIGE(p.xp == 7600u + 50u && p.moedas == 150u);

    /* 100 partidas. */
    pet_novo(&p);
    p.jogos = 100u;
    EXIGE(pet_conquistas(&p) == 128);
    EXIGE(p.moedas == 150u && p.xp == 50u);

    /* Todas de uma vez, pagas uma unica vez. */
    pet_novo(&p);
    p.moedas = 5000u;
    p.comidas = 100u;
    p.banhos = 1u;
    p.carinhos = 100u;
    p.ganhas = 1000u;
    p.xp = (u32)(20 - 1) * PET_XP_NIVEL;
    p.jogos = 100u;
    p.comprados = 0xffc0u;
    EXIGE(pet_conquistas(&p) == 0xff);
    EXIGE(p.conquistas == 0xffu);
    EXIGE(p.moedas == 5000u + 8u * PET_CONQUISTA_PREMIO);
    EXIGE(p.ganhas == 1000u + 8u * PET_CONQUISTA_PREMIO);
    EXIGE(p.xp == 7600u + 8u * PET_CONQUISTA_PREMIO);
    EXIGE(pet_valido(&p));
    u32 moedas = p.moedas;
    u32 xp = p.xp;
    u32 ganhas = p.ganhas;
    EXIGE(pet_conquistas(&p) == 0);
    EXIGE(p.moedas == moedas && p.xp == xp && p.ganhas == ganhas);
    return 0;
}

static int validacao(void)
{
    Pet p;

    pet_novo(&p);
    EXIGE(pet_valido(&p));

    p.moedas = PET_MAX_MOEDAS + 1u;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.xp = PET_MAX_XP + 1u;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.minutos = PET_MAX_MIN + 1u;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.comidas = PET_MAX_CONT + 1u;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.banhos = PET_MAX_CONT + 1u;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.carinhos = PET_MAX_CONT + 1u;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.jogos = PET_MAX_CONT + 1u;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.ganhas = PET_MAX_CONT + 1u;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.alimento = 101u;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.higiene = 101u;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.energia = 101u;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.feliz = 101u;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.dormindo = 2u;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.opcoes = 8u;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.chapeu = 5u;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.lenco = 4u;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.acessorio = 3u;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.decoracao = 2u;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.estoque[0] = 100u;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.recordes[0] = PET_MAX_RECORDE + 1u;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.conquistas = 0x100u;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.comprados = 0x10000u;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.fracoes = 1u << 30;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.fracoes = 60u;
    EXIGE(!pet_valido(&p)); pet_novo(&p);
    p.prox_carinho = 2u;
    EXIGE(!pet_valido(&p));
    p.prox_carinho = 1u;
    EXIGE(pet_valido(&p));

    /* Costume equipado sem posse e invalido; com posse e valido. */
    p.chapeu = 1u;
    EXIGE(!pet_valido(&p));
    p.comprados = 1u << 6;
    EXIGE(pet_valido(&p));
    p.chapeu = 0u;
    p.lenco = 1u;
    EXIGE(!pet_valido(&p));
    p.comprados |= 1u << 10;
    EXIGE(pet_valido(&p));
    p.lenco = 0u;
    p.acessorio = 2u;
    EXIGE(!pet_valido(&p));
    p.comprados |= 1u << 14;
    EXIGE(pet_valido(&p));
    p.acessorio = 0u;
    p.decoracao = 1u;
    EXIGE(!pet_valido(&p));
    p.comprados |= 1u << 15;
    EXIGE(pet_valido(&p));

    /* Bits de comida em comprados sao aceitos. */
    pet_novo(&p);
    p.comprados = 1u << 1;
    EXIGE(pet_valido(&p));
    p.conquistas = 0xffu;
    EXIGE(pet_valido(&p));
    p.estoque[5] = 99u;
    p.recordes[2] = PET_MAX_RECORDE;
    EXIGE(pet_valido(&p));
    return 0;
}

int testar(void)
{
    int erro = basico();
    if (erro) return erro;
    erro = comidas();
    if (erro) return erro;
    erro = carinho_e_banho();
    if (erro) return erro;
    erro = tempo();
    if (erro) return erro;
    erro = loja();
    if (erro) return erro;
    erro = costumes();
    if (erro) return erro;
    erro = premios();
    if (erro) return erro;
    erro = conquistas();
    if (erro) return erro;
    return validacao();
}

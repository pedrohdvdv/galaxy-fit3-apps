/* Logica do jogo 2048 - freestanding C para ARM Cortex-M4.
   Tabuleiro: vetor de 16 u8, linha a linha (4x4). Celula 0 = vazia;
   outros valores sao expoentes de 2: 1 = 2, 2 = 4, ... 11 = 2048.
   Sem libc, sem malloc, sem floats e sem globais mutaveis.
   Os tipos u8 e u32 sao definidos pelo chamador. */

#ifndef JOGOS_2048_LOGICA_H
#define JOGOS_2048_LOGICA_H

/* Indice da celula k da linha i, k na ordem do movimento
   (0 = mais perto da borda de destino). */
static int indice_celula(int dir, int i, int k)
{
    switch (dir) {
    case 1:  return i * 4 + k;                 /* esquerda */
    case 2:  return i * 4 + (3 - k);           /* direita  */
    case 4:  return k * 4 + i;                 /* cima     */
    case 8:  return (3 - k) * 4 + i;           /* baixo    */
    default: return -1;
    }
}

/* Desliza e combina pares de uma linha de 4 celulas ja ordenada na
   direcao do movimento. Cada peca combina no maximo uma vez por jogada.
   Devolve 1 se a linha mudou. */
static int combinar_linha(u8 *l, u32 *ganho)
{
    u8 orig[4], res[4] = {0}, funde[4] = {0};
    int i, n = 0, mudou = 0;

    for (i = 0; i < 4; i++)
        orig[i] = l[i];

    for (i = 0; i < 4; i++) {
        u8 t = orig[i];
        if (t == 0)
            continue;
        /* t < 11: dois 2048 nao combinam, o tabuleiro para em 2048. */
        if (n > 0 && !funde[n - 1] && res[n - 1] == t && t < 11) {
            res[n - 1] = (u8)(t + 1);         /* dobra o valor */
            funde[n - 1] = 1;
            *ganho += (u32)1 << (t + 1);      /* soma o valor criado */
        } else {
            res[n] = t;
            funde[n] = 0;
            n++;
        }
    }

    for (i = 0; i < 4; i++) {
        u8 novo = (i < n) ? res[i] : (u8)0;
        if (novo != l[i])
            mudou = 1;
        l[i] = novo;
    }
    return mudou;
}

/* Move e combina pares uma unica vez, sem gerar peca nova.
   dir: 1 esquerda, 2 direita, 4 cima, 8 baixo.
   Devolve 1 se o tabuleiro alterou, 0 senao.
   *ganho recebe a soma dos valores criados (0 se nada). */
static int deslizar(u8 *b, int dir, u32 *ganho)
{
    u8 l[4];
    int i, k, p, mudou = 0;

    *ganho = 0;
    if (dir != 1 && dir != 2 && dir != 4 && dir != 8)
        return 0;

    for (i = 0; i < 4; i++) {
        for (k = 0; k < 4; k++)
            l[k] = b[indice_celula(dir, i, k)];
        if (combinar_linha(l, ganho))
            mudou = 1;
        for (k = 0; k < 4; k++) {
            p = indice_celula(dir, i, k);
            b[p] = l[k];
        }
    }
    return mudou;
}

/* Insere um 2 (90%) ou um 4 (10%) em uma casa vazia, usando o valor
   aleatorio sorte. Nao faz nada se o tabuleiro estiver cheio. */
static void inserir(u8 *b, u32 sorte)
{
    u8 casa[16];
    int n = 0, i, pos;

    for (i = 0; i < 16; i++) {
        if (b[i] == 0) {
            casa[n] = (u8)i;
            n++;
        }
    }
    if (n == 0)
        return;

    pos = (int)((sorte / 10u) % (u32)n);                 /* sorteio da casa */
    b[casa[pos]] = ((sorte % 10u) < 9u) ? (u8)1 : (u8)2; /* 90% = 2, 10% = 4 */
}

/* 0 = jogo segue, 1 = ganhou (alguma 2048 ou maior), 2 = perdeu. */
static int situacao(const u8 *b)
{
    int i, c, l, cheio = 1;

    for (i = 0; i < 16; i++) {
        if (b[i] >= 11)
            return 1;
        if (b[i] == 0)
            cheio = 0;
    }
    if (!cheio)
        return 0;

    for (i = 0; i < 16; i++) {
        c = i % 4;
        l = i / 4;
        if (c < 3 && b[i] == b[i + 1] && b[i] < 11)
            return 0;
        if (l < 3 && b[i] == b[i + 4] && b[i] < 11)
            return 0;
    }
    return 2;
}

#endif /* JOGOS_2048_LOGICA_H */

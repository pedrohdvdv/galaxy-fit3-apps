/* Teste freestanding: o proprio codigo Cortex-M4 percorre as combinacoes. */
typedef unsigned char u8;
typedef unsigned int u32;
#include "../jogos/2048/logica.h"
#include "../jogos/jogo_velha/logica.h"

#define EXIGE(x) do { if (!(x)) return __LINE__; } while (0)

static int fusoes(void) {
    static const int direcoes[] = {1, 2, 4, 8};
    static const int inicio[] = {0, 3, 0, 12};
    static const int passo[] = {1, -1, 4, -4};
    /* Referencia: compactar primeiro, depois consumir um ou dois por vez. */
    for (int k = 0; k < 14641; k++) {
        u8 src[4], compacto[4], fim[4];
        int n = 0, p = 0, codigo = k;
        u32 pontos = 0;
        for (int j = 0; j < 4; j++) {
            src[j] = codigo % 11;
            codigo /= 11;
            if (src[j]) compacto[n++] = src[j];
        }
        for (int j = 0; j < n; j++) {
            int valor = compacto[j];
            if (j + 1 < n && compacto[j + 1] == valor) {
                pontos += 1u << ++valor;
                j++;
            }
            fim[p++] = valor;
        }
        while (p < 4) fim[p++] = 0;
        int mudou = 0;
        for (int j = 0; j < 4; j++) mudou |= fim[j] != src[j];
        for (int d = 0; d < 4; d++) {
            u8 b[16];
            int lateral = d < 2 ? 4 : 1;
            for (int i = 0; i < 4; i++)
                for (int j = 0; j < 4; j++)
                    b[inicio[d] + j * passo[d] + i * lateral] = src[j];
            u32 ganho = 42;
            EXIGE(deslizar(b, direcoes[d], &ganho) == mudou);
            EXIGE(ganho == 4 * pontos);
            for (int i = 0; i < 4; i++)
                for (int j = 0; j < 4; j++)
                    EXIGE(b[inicio[d] + j * passo[d] + i * lateral] == fim[j]);
        }
    }
    u8 b[] = {1,2,1,2, 2,1,2,1, 1,2,1,2, 2,1,2,1};
    EXIGE(situacao(b) == 2);
    b[4] = 1;
    EXIGE(situacao(b) == 0);
    b[4] = 11;
    EXIGE(situacao(b) == 1);
    int quatros = 0;
    for (u32 i = 0; i < 10000; i++) {
        b[4] = 0;
        inserir(b, i * 2654435761u);
        EXIGE(b[4] == 1 || b[4] == 2);
        quatros += b[4] == 2;
    }
    EXIGE(quatros >= 900 && quatros <= 1100);
    return 0;
}

static int venceu(u32 m) {
    static const u32 v[] = {7, 56, 448, 73, 146, 292, 273, 84};
    for (int i = 0; i < 8; i++) if ((m & v[i]) == v[i]) return 1;
    return 0;
}

/* Explora todas as respostas possiveis de X, inclusive aberturas nos cantos. */
static int invencivel(u8 *b, u32 x, u32 o, u32 sorte) {
    EXIGE(!venceu(x));
    if (venceu(o) || (x | o) == 511) return 0;
    for (int i = 0; i < 9; i++) {
        if (b[i]) continue;
        b[i] = 1;
        u32 nx = x | (1u << i);
        EXIGE(!venceu(nx));
        int j = jogada_cpu(b, 3, sorte);
        if ((nx | o) == 511) EXIGE(j == -1);
        else {
            EXIGE(j >= 0 && j < 9 && !b[j]);
            b[j] = 2;
            int erro = invencivel(b, nx, o | (1u << j), sorte);
            if (erro) return erro;
            b[j] = 0;
        }
        b[i] = 0;
    }
    return 0;
}

static int tabuleiros(void) {
    u8 b[9];
    for (int k = 0; k < 19683; k++) {
        u32 x = 0, o = 0, linha = 0;
        int codigo = k, saldo = 0;
        for (int j = 0; j < 9; j++) {
            b[j] = codigo % 3;
            codigo /= 3;
            if (b[j] == 1) { x |= 1u << j; saldo++; }
            if (b[j] == 2) { o |= 1u << j; saldo--; }
        }
        if (saldo < 0 || saldo > 1 || (venceu(x) && venceu(o))) continue;
        int fim = venceu(x) ? 1 : venceu(o) ? 2 : (x | o) == 511 ? 3 : 0;
        EXIGE(resultado(b, &linha) == fim);
        if (fim == 1 || fim == 2) {
            u32 m = fim == 1 ? x : o;
            EXIGE(venceu(linha) && (linha & m) == linha);
        } else EXIGE(linha == 0);
        if (saldo != 1) continue;
        for (int nivel = 1; nivel <= 2; nivel++) {
            int j = jogada_cpu(b, nivel, k * 2654435761u);
            if (fim) { EXIGE(j == -1); continue; }
            EXIGE(j >= 0 && j < 9 && !b[j]);
            if (nivel == 2 && !venceu(o | (1u << j))) {
                for (int i = 0; i < 9; i++) if (!b[i]) {
                    EXIGE(!venceu(o | (1u << i)));
                    if (venceu(x | (1u << i))) EXIGE(venceu(x | (1u << j)));
                }
            }
        }
    }
    for (int i = 0; i < 9; i++) b[i] = 0;
    for (int i = 0; i < 4; i++) {
        int erro = invencivel(b, 0, 0, i * 0x55555555u);
        if (erro) return erro;
    }
    return 0;
}

int testar(void) {
    int erro = fusoes();
    return erro ? erro : tabuleiros();
}

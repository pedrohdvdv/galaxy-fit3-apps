/* Imagem LVGL I4. Os pixels logicos viram pares de pixels na tela. */
#include "sprites.h"
enum { L = 128, ALT = 96, CX = L/2, CY = ALT/2, FOCAL = 84 };
static const u32 cores[16] = {
    0xff090812, 0xff211d31, 0xff48445a, 0xff89869b,
    0xfffff6d8, 0xff831936, 0xfff03932, 0xffff892a,
    0xffffdc55, 0xff24376c, 0xff308aff, 0xff5dfaff,
    0xff46ef97, 0xff923ec9, 0xffff6aba, 0xff67313a
};

typedef struct {
    u32 pal[16];
    u8 px[];
} Tela;

/* A cena e composta diretamente em I4, dois pixels por byte. */
static inline void pixel(Tela *t, int x, int y, int c) {
    u8 *p = t->px + (y*L+x)/2;
    *p = x&1 ? (*p & 0xf0) | c : (*p & 15) | (c<<4);
}

/* Cada painel usa coordenadas de textura de 0 a 31. */
static int painel(char bloco, int u, int v, int escuro) {
    int borda = min_i(u, 31-u);
    if (bloco == 'D' || bloco == 'E') {
        int luz = bloco == 'D' ? 8 : 12;
        if (borda < 3) return borda == 1 ? luz : 0;
        if (v < 4 || v > 27) return (u+v)&4 ? 0 : luz;
        if (bloco == 'E') return ((v+borda/2)&7) == 0 ? 11 : 9;
        if (borda > 11 && v > 10 && v < 21) return v < 16 || borda > 13 ? luz : 0;
        return borda == 15 || v % 6 == 0 ? 0 : 2;
    }
    if (v == 0 || v == 31 || borda == 0) return 0;
    if (v == 3 || v == 27) return 0;
    if (v < 3 || v > 27) return v == 28 || v == 1 ? 2 : 1;
    if (borda <= 3) return borda == 2 ? (escuro ? 2 : 3) : 1;
    if (borda <= 5) return v > 6 && v < 23 ? (borda == 4 ? 7 : 6) : 0;
    if (v == 5 || v == 25) return 0;
    if (v == 6) return escuro ? 1 : 3;
    if (v >= 21 && v <= 24) return (u+v)&4 ? 0 : (escuro ? 15 : 7);
    if (bloco == 'S' && abs_i(u-16)+abs_i(v-14) < 4) return 13;
    if (borda > 8 && v >= 9 && v < 18) return v&1 ? 0 : (escuro ? 1 : 2);
    return escuro ? 1 : 2;
}

static void fundo(Tela *t, Jogo *j, int vx, int vy) {
    for (int y = 0; y < CY; y++) {
        int z = FOCAL*128/(CY-y);
        int dx = -vy*z/FOCAL, dy = vx*z/FOCAL;
        int a = j->x*256 + vx*z - CX*dx, b = j->y*256 + vy*z - CX*dy;
        for (int x = 0; x < L; x++, a += dx, b += dy) {
            int u = (a>>11)&31, v = (b>>11)&31;
            int chao = ((a^b)>>16)&1 ? 1 : 2;
            if (z > 660) chao = 1;
            if (!u || !v) chao = 0;
            if ((u == 2 || u == 29) && v > 5 && v < 25) chao = z > 700 ? 5 : 6;
            pixel(t, x, ALT-1-y, chao);
            int teto = (u < 2 || v < 2) ? 0 : 1;
            if (u > 11 && u < 20 && v > 4 && v < 27)
                teto = u == 12 || u == 19 ? 6 : (z < 650 ? 8 : 7);
            pixel(t, x, y, teto);
        }
    }
}

/* DDA: a distancia e a profundidade na direcao da camera, sem olho de peixe. */
static void paredes(Tela *t, Jogo *j, int vx, int vy, u16 *prof) {
    for (int x = 0; x < L; x++) {
        int rx = vx - vy*(x-CX)/FOCAL, ry = vy + vx*(x-CX)/FOCAL;
        int a = j->x>>8, b = j->y>>8;
        int sx = rx < 0 ? -1 : 1, sy = ry < 0 ? -1 : 1;
        int tx = rx ? 65536/abs_i(rx) : 0x100000;
        int ty = ry ? 65536/abs_i(ry) : 0x100000;
        int ax = rx ? (rx < 0 ? j->x&255 : 256-(j->x&255))*tx/256 : tx;
        int ay = ry ? (ry < 0 ? j->y&255 : 256-(j->y&255))*ty/256 : ty;
        int lado, z;
        do {
            lado = ax >= ay;
            if (lado) { z = ay; ay += ty; b += sy; }
            else { z = ax; ax += tx; a += sx; }
        } while (j->piso[b][a] == '.');
        int u = ((lado ? j->x + rx*z/256 : j->y + ry*z/256)>>3)&31;
        prof[x] = z = max_i(z, 1);
        int h = max_i(1, FOCAL*128/z);
        int dv = 4096/h, v = max_i(h-CY, 0)*dv;
        for (int y = max_i(CY-h, 0); y < min_i(CY+h, ALT); y++, v += dv) {
            int cor = painel(j->piso[b][a], u, v>>8, lado || z > 880);
            pixel(t, x, y, cor);
        }
    }
}

static void objetos(Tela *t, Jogo *j, int vx, int vy, const u16 *prof) {
    /* Ordena do fundo para frente; a parede ainda recorta cada coluna. */
    struct Item { int z, lado, i; } fila[MAX_ENT];
    int n = 0;
    for (int i = 0; i < j->n; i++) {
        Entidade *e = &j->ent[i];
        if (!e->vida && !e->brilho) continue;
        int dx = e->x-j->x, dy = e->y-j->y;
        int z = (dx*vx + dy*vy)>>8, lado = (dy*vx - dx*vy)>>8;
        if (z < 48 || abs_i(lado) > z + 128) continue;
        int k = n++;
        while (k && fila[k-1].z < z) {
            fila[k] = fila[k-1];
            k--;
        }
        fila[k].z = z;
        fila[k].lado = lado;
        fila[k].i = i;
    }
    for (int k = 0; k < n; k++) {
        Entidade *e = &j->ent[fila[k].i];
        int z = fila[k].z, h = FOCAL*(e->tipo <= CHEFE ? 218 : 112)/z;
        int a = CX + FOCAL*fila[k].lado/z - h/2, b = CY + FOCAL*112/z - h;
        for (int x = max_i(0, a); x < min_i(L, a+h); x++) {
            if (z >= prof[x]) continue;
            int u = (x-a)*16/h;
            for (int y = max_i(0, b); y < min_i(ALT, b+h); y++) {
                int v = (y-b)*16/h;
                char c = sprites[e->tipo][v][u];
                if (c == '.') continue;
                int cor = c >= 'A' ? c-'A'+10 : c-'0';
                if (e->brilho) cor = e->vida ? 4 : (x^y)&1 ? 8 : 7;
                pixel(t, x, y, cor);
            }
        }
    }
}

static void efeitos(Tela *t, Jogo *j) {
    /* Cristal de energia entre duas manoplas. */
    int osc = seno(j->passo*4)/80;
    for (int y = 0; y < 30; y++) for (int x = -26; x <= 26; x++) {
        int d = abs_i(x);
        int c = -1;
        if (y < 12 && d < 16+y) c = (d+y)%6 < 2 ? 0 : 1;
        if (d > 6 + y/3 && d < 24-y/3 && y < 21) {
            c = y == 20 || d == 23-y/3 ? 0 : d < 12+y/4 ? 3 : 2;
            if (y == 15 || y == 5) c = 0;
            if (y > 7 && y < 12) c = j->carga ? 8 : 10;
        }
        if (d*2 + abs_i(y-15-osc) <= 12)
            c = d < 2 ? 4 : j->carga ? (x > 0 ? 7 : 8) : (x > 0 ? 10 : 11);
        if (c >= 0) pixel(t, CX+x+osc, ALT-1-y, c);
    }
    if (j->pulso >= 2) for (int y = CY; y < 78; y++) {
        int r = (y-CY)/6;
        for (int x = -r; x <= r; x++)
            pixel(t, CX+x, y, abs_i(x) == r ? 11 : 4);
    }
    for (int d = 3; d < 6; d++) {
        pixel(t, CX-d, CY, 4);
        pixel(t, CX+d, CY, 4);
        pixel(t, CX, CY-d, 4);
        pixel(t, CX, CY+d, 4);
    }
    if (j->dano) for (int y = 0; y < ALT; y++) for (int x = 0; x < L; x++)
        if (min_i(x,L-1-x) < j->dano || min_i(y,ALT-1-y) < j->dano) pixel(t, x, y, 6);
}

static void planta(Tela *t, Jogo *j, int vx, int vy) {
    fill8(t->px, 0, L*ALT/2);
    for (int b = 0; b < 16; b++) for (int a = 0; a < 16; a++) {
        char c = j->piso[b][a];
        int cor = c == '.' ? 1 : c == 'D' ? 7 : c == 'E' ? 12 : 2;
        for (int y = 0; y < 6; y++) for (int x = 0; x < 6; x++)
            pixel(t, 16+a*6+x, b*6+y, cor);
    }
    for (int i = 0; i < j->n; i++) {
        Entidade *e = &j->ent[i];
        if (!e->vida) continue;
        int cor = e->tipo == CHAVE ? 8 : e->tipo <= CHEFE ? 6 : 3;
        for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++)
            pixel(t, 16+(e->x*6>>8)+x, (e->y*6>>8)+y, cor);
    }
    int a = 16+(j->x*6>>8), b = j->y*6>>8;
    for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++)
        pixel(t, a+x, b+y, 11);
    for (int i = 0; i <= 6; i++) pixel(t, a+vx*i/256, b+vy*i/256, 4);
}

static void desenhar(Tela *t, Jogo *j, int escala, u16 *prof) {
    int vx = seno(j->ang+16), vy = seno(j->ang);
    if (j->modo == PAUSA) planta(t, j, vx, vy);
    else {
        fundo(t, j, vx, vy);
        paredes(t, j, vx, vy, prof);
        objetos(t, j, vx, vy, prof);
        efeitos(t, j);
    }
    /* Expansao de tras para frente, sem segundo framebuffer. */
    if (escala == 2) {
        for (int y = ALT-1; y >= 0; y--) for (int x = L-2; x >= 0; x -= 2) {
            int i = 2*y*L+x;
            u8 c = t->px[(y*L+x)/2];
            t->px[i] = t->px[i+L] = (c>>4)*17;
            t->px[i+1] = t->px[i+L+1] = (c&15)*17;
        }
    }
}

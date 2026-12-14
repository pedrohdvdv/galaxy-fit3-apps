/* Coordenadas em 1/256 de bloco. O angulo cresce no sentido horario. */
#include "mapas.h"

enum { ESQ, FRENTE, DIR, MAPA, RE, PULSO, BOTOES };
enum { JOGANDO, PAUSA, VITORIA, DERROTA };
enum { RUBI, GELO, CHEFE, CURA, ENERGIA, ESCUDO, CHAVE };
enum { MAX_ENT = 18 };

typedef struct {
    u16 x, y;
    u8 tipo, vida, brilho, espera;
} Entidade;

typedef struct {
    char piso[16][16];
    Entidade ent[MAX_ENT];
    int x, y, ang, n, vida, escudo, chave, carga, faltam;
    int modo, ativo, passo, dano, pulso, aviso;
    const char *msg;
} Jogo;

static int abs_i(int x) { return x < 0 ? -x : x; }
static int min_i(int a, int b) { return a < b ? a : b; }
static int max_i(int a, int b) { return a > b ? a : b; }
static int seno(int a) {
    static const u16 s[] = {0,25,50,74,98,121,142,162,181,198,213,226,237,245,251,255,256};
    int i = a & 15;
    return (a & 32 ? -1 : 1) * s[a & 16 ? 16-i : i];
}

static void avisar(Jogo *j, const char *msg) {
    j->msg = msg;
    j->aviso = 24;
}

static void iniciar(Jogo *j) {
    fill8(j, 0, sizeof *j);
    j->vida = 100;
    for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
        char c = mapa[y][x];
        int cx = x*256 + 128, cy = y*256 + 128;
        if (c == '@') {
            j->x = cx;
            j->y = cy;
            c = '.';
        }
        int tipo = c == 'm' ? RUBI : c == 'r' ? GELO : c == 'B' ? CHEFE :
                   c == 'h' ? CURA : c == 'a' ? ENERGIA : c == 'p' ? ESCUDO :
                   c == 'k' ? CHAVE : -1;
        if (tipo >= 0 && j->n < MAX_ENT) {
            Entidade *e = &j->ent[j->n++];
            e->tipo = tipo;
            e->x = cx;
            e->y = cy;
            e->vida = tipo == RUBI ? 2 : 1;
            if (tipo <= CHEFE) j->faltam++;
            c = '.';
        }
        j->piso[y][x] = c;
    }
}

static int livre(Jogo *j, int x, int y, int raio) {
    for (int b = (y-raio)>>8; b <= (y+raio)>>8; b++)
        for (int a = (x-raio)>>8; a <= (x+raio)>>8; a++)
            if (j->piso[b][a] != '.') return 0;
    return 1;
}

static int visivel(Jogo *j, int dx, int dy) {
    int passos = (max_i(abs_i(dx), abs_i(dy)) >> 5) + 1;
    for (int i = 1; i < passos; i++) {
        int x = (j->x + dx*i/passos) >> 8, y = (j->y + dy*i/passos) >> 8;
        if (j->piso[y][x] != '.') return 0;
    }
    return 1;
}

static int passagem(Jogo *j, int x, int y) {
    if (!livre(j, x, y, 42)) return 0;
    for (int i = 0; i < j->n; i++) {
        Entidade *e = &j->ent[i];
        if (e->vida && e->tipo <= CHEFE &&
            abs_i(x-e->x) < 155 && abs_i(y-e->y) < 155) return 0;
    }
    return 1;
}

static void mover(Jogo *j, int dx, int dy) {
    char *c = &j->piso[(j->y + dy*2)>>8][(j->x + dx*2)>>8];
    if (*c == 'E') {
        j->modo = VITORIA;
        motor_once(4, 1);
        return;
    }
    if (*c == 'S' || (*c == 'D' && j->chave)) {
        avisar(j, *c == 'S' ? "Segredo encontrado!" : "Porta aberta");
        *c = '.';
        motor_once(1, 1);
    } else if (*c == 'D') avisar(j, "Falta a chave");
    if (passagem(j, j->x + dx, j->y)) j->x += dx;
    if (passagem(j, j->x, j->y + dy)) j->y += dy;
    j->passo++;
    for (int i = 0; i < j->n; i++) {
        Entidade *e = &j->ent[i];
        if (!e->vida || e->tipo <= CHEFE || abs_i(e->x-j->x) > 128 || abs_i(e->y-j->y) > 128) continue;
        if (e->tipo == CHAVE) {
            j->chave = 1;
            avisar(j, "Chave adquirida");
        } else if (e->tipo == CURA) {
            j->vida = min_i(100, j->vida + 40);
            avisar(j, "Vida restaurada");
        } else if (e->tipo == ESCUDO) {
            j->escudo = 40;
            avisar(j, "Escudo +40");
        } else {
            j->carga = 8;
            avisar(j, "8 pulsos duplos");
        }
        e->vida = 0;
        motor_once(1, 1);
    }
}

static void emitir(Jogo *j, int vx, int vy) {
    int perto = 8192;
    Entidade *alvo = 0;
    for (int i = 0; i < j->n; i++) {
        Entidade *e = &j->ent[i];
        if (!e->vida || e->tipo > CHEFE) continue;
        int x = e->x - j->x, y = e->y - j->y;
        int z = (vx*x + vy*y) >> 8, lado = (vx*y - vy*x) >> 8;
        if (z > 0 && z < perto && abs_i(lado) < 90 + z/9 && visivel(j, x, y)) {
            perto = z;
            alvo = e;
        }
    }
    j->pulso = 4;
    if (alvo) {
        alvo->brilho = 3;
        alvo->vida = max_i(0, alvo->vida - (j->carga ? 2 : 1));
        if (!alvo->vida) {
            j->faltam--;
            motor_once(1, 1);
        }
    }
    if (j->carga) j->carga--;
}

static void agir(Jogo *j, int tecla) {
    j->ativo = 1;
    int vx = seno(j->ang + 16), vy = seno(j->ang);
    if (tecla == ESQ || tecla == DIR) j->ang = (j->ang + (tecla == ESQ ? 63 : 1)) & 63;
    if (tecla == FRENTE || tecla == RE) {
        int d = tecla == RE ? -4 : 4;
        mover(j, vx/d, vy/d);
    }
    if (tecla == PULSO && !j->pulso) emitir(j, vx, vy);
}

/* Sem mudanca visivel, o LVGL pode manter o quadro anterior. */
static int atualizar(Jogo *j) {
    int mudou = j->aviso == 1 || j->pulso || j->dano;
    if (j->aviso) j->aviso--;
    if (j->pulso) j->pulso--;
    if (j->dano) j->dano--;
    for (int i = 0; i < j->n; i++) {
        Entidade *e = &j->ent[i];
        if (e->brilho) {
            e->brilho--;
            mudou = 1;
        }
        if (!e->vida || e->tipo > CHEFE) continue;
        if (e->espera) e->espera--;
        int dx = j->x - e->x, dy = j->y - e->y;
        int dist = max_i(abs_i(dx), abs_i(dy));
        if (dist > 1500 || !visivel(j, -dx, -dy)) continue;
        if (dist > 176) {
            int v = e->tipo == GELO ? 12 : 8;
            int x = e->x + dx*v/dist, y = e->y + dy*v/dist;
            if (livre(j, x, e->y, 40)) e->x = x;
            if (livre(j, e->x, y, 40)) e->y = y;
            mudou = 1;
        } else if (!e->espera) {
            e->espera = 25;
            int defesa = min_i(8, j->escudo);
            j->escudo -= defesa;
            j->vida = max_i(0, j->vida - (8-defesa));
            j->dano = 4;
            mudou = 1;
            if (!j->vida) {
                j->modo = DERROTA;
                break;
            }
        }
    }
    return mudou;
}

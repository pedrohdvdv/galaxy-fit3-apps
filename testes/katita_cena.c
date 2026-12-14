/* Compara os pixels 1x/2x e as sentinelas do compositor no ARM. */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int i32;
#define F3_UI_H
#define H static __attribute__((unused))
#include "../jogos/katita/regras.h"
#include "../jogos/katita/mini.h"
enum { RANCHO, COZINHA, BANHO, QUARTO, LOJA, SALOON, MENU, ROUPA,
       PERFIL, CONQUISTAS, AJUSTES, MINI, MAIS, CONFIRMAR, RELOGIO };
#include "../jogos/katita/cena.h"
static u32 memoria[(16+64+24576+16)/4];
static u8 pequeno[6144];
#define VER(v) do { if(!(v)) return __LINE__; } while(0)
static int pixel(const u8 *b, int w, int x, int y) {
    int k=y*w+x;
    return (b[k/2]>>(k&1?0:4))&15;
}
int testar(void) {
    Tela *t=(Tela *)((u8 *)memoria+16);
    Pet p;
    Mini m;
    pet_novo(&p);
    p.higiene=10; p.energia=10; p.feliz=10;
    p.chapeu=4; p.lenco=2; p.acessorio=1; p.decoracao=1;
    for(int v=0;v<18;v++) {
        int view=v<15?v:MINI, tipo=v<15?2:v-15, efeito=v%4;
        p.dormindo=(v==QUARTO);
        mini_novo(&m,tipo,34);
        if(tipo==2) m.abertas=255;
        m.y=tipo==0?0:48;
        for(u32 n=0;n<sizeof memoria;n++) ((u8 *)memoria)[n]=0xa5;
        cena(t,&p,&m,view,0,v%6,efeito,1);
        for(int n=0;n<6144;n++) pequeno[n]=t->px[n];
        for(int n=0;n<16;n++) VER(((u8 *)memoria)[n]==0xa5);
        for(int n=6144;n<24576+16;n++) VER(t->px[n]==0xa5);
        cena(t,&p,&m,view,0,v%6,efeito,2);
        for(int y=0;y<192;y++)
            for(int x=0;x<256;x++)
                VER(pixel(t->px,256,x,y)==pixel(pequeno,128,x/2,y/2));
        for(int n=0;n<16;n++) {
            VER(((u8 *)memoria)[n]==0xa5);
            VER(t->px[24576+n]==0xa5);
        }
    }
    return 0;
}

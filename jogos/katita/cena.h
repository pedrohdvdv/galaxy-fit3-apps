/* Compositor I4: pixel art 128x96; escala inteira 2x sem suavizacao. */
#ifndef KATITA_CENA_H
#define KATITA_CENA_H
#include "arte.h"
typedef struct { u32 pal[16]; u8 px[]; } Tela;
enum { CENA_W = 128, CENA_H = 96 };
H void px(Tela *t, int x, int y, int c) {
    if ((u32)x >= CENA_W || (u32)y >= CENA_H) return;
    u8 *b = &t->px[(y*CENA_W+x)/2];
    *b = x&1 ? (*b & 240) | c : (*b & 15) | (c<<4);
}
H void ret(Tela *t, int x, int y, int w, int h, int c) {
    for (int v = y; v < y+h; v++)
        for (int u = x; u < x+w; u++) px(t, u, v, c);
}
H void blit(Tela *t, const u8 *s, int w, int h, int x, int y) {
    for (int v = 0; v < h; v++)
        for (int u = 0; u < w; u++) {
            int k = v*w+u, c = (s[k/2] >> (k&1 ? 0 : 4)) & 15;
            if (c) px(t, x+u, y+v, c);
        }
}
H void item(Tela *t, int k, int x, int y) {
    blit(t, katita_itens[k], 16, 16, x, y);
}
H void moldura(Tela *t, int x, int y, int w, int h) {
    ret(t,x,y,w,h,1); ret(t,x+1,y+1,w-2,h-2,3);
    ret(t,x+2,y+2,w-4,1,5); ret(t,x+2,y+3,w-4,h-5,2);
    for (int k=0;k<4;k++) {
        int a=x+(k&1 ? w-4 : 1), b=y+(k&2 ? h-4 : 1);
        ret(t,a,b,3,3,5); px(t,a+1,b+1,6);
    }
}
H void deserto(Tela *t) {
    ret(t,0,0,128,64,12); ret(t,0,64,128,32,4);
    ret(t,102,8,12,12,5); ret(t,100,10,16,8,5);
    for (int x=0;x<128;x++) {
        int h=16-((x/2+9)%27);
        if (h<0) h=-h;
        ret(t,x,61-h,1,3+h,13);
    }
    ret(t,0,65,128,2,5);
    for (int y=71;y<96;y+=9)
        for (int x=(y*7)%17;x<128;x+=19) ret(t,x,y,3,1,3);
    item(t,8,8,54); item(t,8,105,47);
}
H void quarto(Tela *t, int noite) {
    ret(t,0,0,128,70,noite ? 2 : 4);
    for (int x=0;x<128;x+=16) {
        ret(t,x,0,1,70,3); ret(t,x+1,0,1,70,noite ? 3 : 5);
        for (int y=12;y<64;y+=22) ret(t,x+8,y,3,1,3);
    }
    ret(t,0,70,128,26,3);
    for (int y=72;y<96;y+=8) {
        ret(t,0,y,128,1,2);
        for (int x=(y&8)?8:32;x<128;x+=36) ret(t,x,y,1,8,2);
    }
    moldura(t,7,14,30,34);
    ret(t,11,18,22,26,noite?13:12);
    ret(t,11,37,22,7,4);
    ret(t,21,18,2,26,2); ret(t,11,29,22,2,2);
    if (noite) { px(t,14,22,6); px(t,28,25,6); ret(t,26,20,3,3,5); }
    else ret(t,27,20,4,4,5);
    ret(t,92,26,25,3,2); ret(t,95,29,2,7,2);
    ret(t,98,15,8,11,3); ret(t,99,16,6,6,noite?2:5);
    ret(t,100,13,4,2,1); ret(t,100,25,4,2,1);
}
H void roupa(Tela *t, const Pet *p, int x, int y) {
    /* Os contornos e a pena do chapeu original permanecem visiveis. */
    if (p->chapeu) {
        int c=p->chapeu==1?5:p->chapeu==2?14:p->chapeu==3?15:5;
        ret(t,x+13,y+7,22,4,c);
        if (p->chapeu==4) {
            for(int i=0;i<3;i++) ret(t,x+14+i*8,y+2,3,8,5);
        }
        if(p->chapeu==1) item(t,7,x+17,y+3);
        if(p->chapeu==3) { ret(t,x+18,y+1,13,8,15); ret(t,x+14,y+9,23,3,1); }
    }
    if(p->lenco) ret(t,x+18,y+37,12,3,p->lenco==1?14:p->lenco==2?13:5);
    if(p->acessorio==1) {
        ret(t,x+13,y+25,10,4,1); ret(t,x+25,y+25,10,4,1); ret(t,x+22,y+26,4,1,1);
    } else if(p->acessorio==2) item(t,7,x+22,y+40);
}
H void cena(Tela *t, const Pet *p, const Mini *m, int view,
            int fase, int escolha, int efeito, int escala) {
    int game=view==MINI;
    if(game && m->tipo<2) deserto(t);
    else quarto(t,view==QUARTO && p->dormindo);
    if (view==COZINHA) {
        ret(t,5,56,30,6,2); ret(t,7,57,26,3,5);
        ret(t,8,62,3,18,2); ret(t,29,62,3,18,2);
        item(t,escolha?escolha-1:4,13,41);
        ret(t,90,40,30,24,3); ret(t,92,42,26,2,5);
        ret(t,92,45,26,1,2); ret(t,102,45,1,18,2);
    }
    if(view==QUARTO) {
        ret(t,24,70,81,12,1); ret(t,27,68,75,11,13);
        ret(t,28,68,20,6,6); ret(t,50,68,52,11,15);
        ret(t,25,62,3,24,2); ret(t,102,62,3,24,2);
    }
    if (game) {
        if(m->tipo==0) {
            int x=21+40*m->x;
            blit(t,katita_sprites[0],48,64,x-24,31);
            item(t,0,13+40*m->obstaculo,m->y-8);
            ret(t,x-11,84,22,7,2); ret(t,x-9,85,18,3,5);
        } else if(m->tipo==1) {
            ret(t,m->obstaculo,0,13,m->gap-16,10);
            ret(t,m->obstaculo,m->gap+16,13,96-m->gap-16,10);
            ret(t,m->obstaculo-1,m->gap-19,15,3,11);
            ret(t,m->obstaculo-1,m->gap+16,15,3,11);
            /* Passarinho compacto: silhueta propria com chapeu. */
            ret(t,19,m->y-4,11,8,6); ret(t,17,m->y-5,9,2,2);
            ret(t,20,m->y-8,5,4,3); ret(t,29,m->y-1,3,2,1);
            px(t,27,m->y-3,1); ret(t,17,m->y+1,8,2,8);
        } else {
            for(int k=0;k<8;k++) {
                int x=5+(k%4)*30,y=19+(k/4)*35;
                moldura(t,x,y,27,31);
                if(m->abertas & (1<<k)) item(t,m->cartas[k],x+5,y+7);
                else { ret(t,x+11,y+8,5,9,5); ret(t,x+13,y+19,1,2,5); }
            }
        }
    } else {
        int pose=p->dormindo && view==QUARTO?3:efeito?efeito==2?2:1:0;
        int y=19+((p->opcoes&2) && (fase%12==0) && !p->dormindo?1:0);
        blit(t,katita_sprites[pose],48,64,40,y);
        roupa(t,p,40,y);
        if(!efeito && !p->dormindo && (p->opcoes&2) && fase%31==0)
            ret(t,55,y+25,19,1,8);
        if(p->higiene<30) { ret(t,62,73,3,2,3); ret(t,54,64,2,3,3); }
        if(p->energia<20 || p->feliz<20) ret(t,60,y+32,6,1,1);
        if(p->decoracao) item(t,8,100,65);
        if(efeito==1) item(t,6,78,24);
        if(efeito==2) {
            item(t,escolha?escolha-1:4,73,54);
            for(int k=0;k<4;k++) px(t,71+k*3,66+(k&1)*3,5);
        }
        if(view==BANHO) {
            ret(t,29,73,71,14,13); ret(t,28,72,73,3,6);
            ret(t,33,87,4,3,2); ret(t,92,87,4,3,2);
            ret(t,33,76,62,2,12); item(t,5,7,60);
            if(efeito==3) for(int k=0;k<7;k++) ret(t,39+k*7,69-(k&1)*3,5,5,7);
        }
        if(view==LOJA || view==ROUPA) {
            moldura(t,90,52,28,30);
            int k=escolha<6?escolha?escolha-1:4:escolha==15?8:7;
            item(t,k,96,59);
        }
        if(view==CONQUISTAS) item(t,7,94,51);
    }
    /* Borda western com cantos de metal, compartilhada por todos os cenarios. */
    ret(t,0,0,128,2,2); ret(t,0,94,128,2,2);
    ret(t,0,0,2,96,2); ret(t,126,0,2,96,2);
    for(int k=0;k<4;k++) {
        int x=k&1?123:2,y=k&2?91:2;
        ret(t,x,y,3,3,5); px(t,x+1,y+1,6);
    }
    if(escala==2) {
        /* Expansao de tras para frente no mesmo buffer: 1 nibble -> quadrado2x2. */
        for(int y=95;y>=0;y--)
            for(int x=127;x>=0;x--) {
                int k=y*128+x,c=(t->px[k/2] >> (k&1?0:4))&15;
                t->px[y*256+x]=t->px[y*256+x+128]=(u8)(c*17);
            }
    }
}
#endif

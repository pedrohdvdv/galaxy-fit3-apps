/* Testes de flash em RAM, apenas no executavel de testes, nunca no .f3x. */
typedef unsigned char u8;
typedef unsigned int u32;
typedef int i32;
#define H static inline
#include "../jogos/katita/regras.h"
static u8 arquivos[2][128];
static int tamanhos[2], falha;
static u32 tick;
static u32 rtcvalor, leituras;
H u32 rtc_agora(void) { leituras++; return rtcvalor; }
H void fill8(void *d, int v, u32 n) {
    u8 *b=d;
    while(n--) *b++=(u8)v;
}
H void mcopy(void *d, const void *s, u32 n) {
    u8 *a=d; const u8 *b=s;
    while(n--) *a++=*b++;
}
H int iguais(const void *a, const void *b, u32 n) {
    const u8 *x=a,*y=b;
    while(n--) if(*x++!=*y++) return 0;
    return 1;
}
H u32 lv_tick_get(void) { return tick; }
H u32 crc32_update(u32 crc, const u8 *b, u32 n) {
    crc=~crc;
    while(n--) {
        crc^=*b++;
        for(int k=0;k<8;k++) crc=(crc>>1)^((0-(crc&1))&0xedb88320u);
    }
    return ~crc;
}
H int slot(const char *p) { return p[13]=='b'; }
H i32 f_open(const char *p, const char *mode) {
    int k=slot(p);
    if(*mode=='w') {
        if(falha==1) return -1;
        tamanhos[k]=0;
    } else if(!tamanhos[k]) return -1;
    return k;
}
H i32 f_write(i32 fd, const void *p, u32 n) {
    if(falha==2) n=0;
    if(falha==3) n/=2;
    mcopy(arquivos[fd],p,n);
    tamanhos[fd]=(int)n;
    return n;
}
H void f_close(i32 fd) { (void)fd; }
H int blob_load(const char *p, void *dst, u32 n) {
    int k=slot(p);
    if(tamanhos[k]!=(int)n) return 0;
    mcopy(dst,arquivos[k],n);
    return 1;
}
#include "../jogos/katita/save.h"
#define VER(v) do { if(!(v)) return __LINE__; } while(0)
int testar(void) {
    Pet p,q;
    Disco d,e;
    Registro original, outro, r;
    fill8(arquivos,0,sizeof arquivos);
    tamanhos[0]=tamanhos[1]=falha=0; tick=1000;
    rtcvalor=leituras=0;
    VER(sizeof(Registro)<128);
    VER(slot("/user/katita.sav")==0 && slot("/user/katita.bak")==1);
    VER(save_abrir(&d,&p)==0);
    VER(d.sujo && p.moedas==100);
    VER(save_gravar(&d,&p));
    VER(d.slot==0 && d.sequencia==1 && !d.sujo);
    p.moedas=75; save_sujar(&d);
    VER(save_gravar(&d,&p));
    VER(d.slot==1 && d.sequencia==2);
    VER(save_abrir(&e,&q)==1 && q.moedas==75);
    VER(!leituras);
    mcopy(&original,arquivos[1],sizeof original);
    mcopy(&outro,arquivos[0],sizeof outro);
    /* Toda gravacao interrompida e todo bit alterado rejeitam o registro. */
    for(u32 n=0;n<sizeof original;n++) {
        tamanhos[1]=n;
        VER(save_abrir(&e,&q)==1 && q.moedas==100);
    }
    tamanhos[1]=sizeof original;
    for(u32 n=0;n<sizeof original*8;n++) {
        mcopy(arquivos[1],&original,sizeof original);
        arquivos[1][n/8]^=(u8)(1u<<(n%8));
        VER(!save_ler(1,&r));
        VER(save_abrir(&e,&q)==1 && q.moedas==100);
    }
    mcopy(arquivos[1],&original,sizeof original);
    for(falha=1;falha<=3;falha++) {
        tamanhos[1]=sizeof original;
        mcopy(arquivos[0],&outro,sizeof outro);
        tamanhos[0]=sizeof outro;
        VER(save_abrir(&e,&q)==1);
        q.moedas=60; save_sujar(&e);
        VER(!save_gravar(&e,&q) && e.sujo && e.erro && e.slot==1);
        VER(iguais(arquivos[1],&original,sizeof original));
        VER(save_abrir(&e,&q)==1 && q.moedas==75);
    }
    falha=0;
    mcopy(arquivos[0],&outro,sizeof outro); tamanhos[0]=sizeof outro;
    VER(save_abrir(&e,&q)==1);
    VER(save_restaurar(&e,&q) && q.moedas==100 && e.sequencia==3);
    VER(save_abrir(&d,&p)==1 && p.moedas==100);
    /* Versao futura e dados quebrados ficam intocados. */
    original.versao=2;
    original.crc=crc32_update(0,(const u8 *)&original,sizeof original-4);
    mcopy(arquivos[0],&original,sizeof original);
    mcopy(arquivos[1],&original,sizeof original);
    VER(save_abrir(&e,&q)==-1 && e.bloqueado);
    save_sujar(&e); VER(!save_gravar(&e,&q));
    VER(iguais(arquivos[0],&original,sizeof original));
    VER(iguais(arquivos[1],&original,sizeof original));
    VER(save_recente(0,0xffffffffu) && !save_recente(0xffffffffu,0));
    VER(!save_recente(4,4));
    /* Tempo offline so depois de confirmacao, nunca negativo. */
    tamanhos[0]=tamanhos[1]=0;
    VER(save_abrir(&d,&p)==0);
    d.relogio=1; rtcvalor=100001;
    VER(save_gravar(&d,&p));
    rtcvalor=107201;
    VER(save_abrir(&e,&q)==1 && q.minutos==120 && q.alimento==70);
    VER(e.sujo && q.energia==82);
    rtcvalor=99001;
    VER(save_abrir(&e,&q)==1 && q.minutos==0 && q.alimento==80);
    VER(!e.sujo);
    rtcvalor=0;
    VER(save_abrir(&e,&q)==1 && q.minutos==0 && q.alimento==80);
    rtcvalor=4000000;
    VER(save_abrir(&e,&q)==1 && q.minutos==10080 && q.alimento==0);
    VER(pet_valido(&q));
    /* Sono recupera energia e paga XP uma unica vez. */
    rtcvalor=100001;
    VER(save_abrir(&d,&p)==1);
    pet_dormir(&p); save_sujar(&d);
    VER(save_gravar(&d,&p));
    rtcvalor=103601;
    VER(save_abrir(&e,&q)==1 && q.dormindo && q.energia==100);
    VER(q.xp==10 && q.alimento==80);
    VER(save_gravar(&e,&q));
    rtcvalor=107201;
    VER(save_abrir(&e,&q)==1 && q.xp==10 && q.energia==100);
    return 0;
}

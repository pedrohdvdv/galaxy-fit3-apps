/* Katita: um pequeno rancho de bolso. Codigo e pixel art originais. */
#include "../comum.h"
#include "regras.h"
#include "mini.h"
#include "rtc.h"
#include "save.h"
enum { RANCHO, COZINHA, BANHO, QUARTO, LOJA, SALOON, MENU, ROUPA,
       PERFIL, CONQUISTAS, AJUSTES, MINI, MAIS, CONFIRMAR, RELOGIO };
#include "cena.h"

typedef struct {
    Pet pet;
    Disco disco;
    Mini mini;
    lv_timer_t *timer;
    lv_obj_t *img, *titulo, *saldo, *info, *detalhe, *aviso;
    lv_obj_t *barras[4], *valor[4], *botao[6], *legenda[6], *card[8], *carinho;
    char cache[11][TXT_MAX];
    Icon quadro;
    u32 ultimo, acumulado, efeito_ate;
    Hora hora;
    int hora_ok;
    int tela, escolha, categoria, fase, efeito, escala, premio, confirmar, passo;
    int redesenhar, mensagem_ate;
    char mensagem[TXT_MAX];
} Katita;

static void mostrar(Katita *k);
static void ir(Katita *k, int tela) {
    k->tela = tela;
    k->redesenhar = 1;
    k->efeito = 0;
    if(tela==RELOGIO) k->hora_ok=rtc_ler(&k->hora);
}
static void aviso(Katita *k, const char *s) {
    put(k->mensagem, s);
    k->mensagem_ate = k->fase+35;
    k->redesenhar = 1;
}
static void mudou(Katita *k) {
    pet_conquistas(&k->pet);
    save_sujar(&k->disco);
    k->redesenhar = 1;
}
static void animar(Katita *k, int tipo) {
    k->efeito = tipo;
    k->efeito_ate = lv_tick_get()+1400;
    if(k->pet.opcoes&1) motor_once(1,1);
    mudou(k);
}
static void botao(Katita *k, int n, const char *s) {
    if(*s) lv_obj_clear_flag(k->botao[n],FL_HIDDEN);
    else lv_obj_add_flag(k->botao[n],FL_HIDDEN);
    lv_label_set_text(k->legenda[n],s);
}
static void botoes(Katita *k, const char *a, const char *b, const char *c,
                   const char *d, const char *e, const char *f) {
    botao(k,0,a); botao(k,1,b); botao(k,2,c);
    botao(k,3,d); botao(k,4,e); botao(k,5,f);
}
static char *numero(char *s, u32 n) {
    if(n<10000) return putn(s,n,1);
    return put(putn(s,n/1000,1),"k");
}
static void mostrar(Katita *k) {
    Pet *p=&k->pet;
    static const char titulos[][13]={"KATITA","Cozinha","Banheiro","Quarto","Armazem",
        "Saloon","Menu","Roupas","Perfil","Conquistas","Ajustes",
        "Minijogo","Mais ajustes","Confirmar","Relogio"};
    static const char jogo_nome[][16]={"Pega Milho","Voo no Deserto","Memoria Western"};
    static const char jogo_titulo[][11]={"Pega Milho","Voo","Memoria"};
    char a[TXT_MAX], b[TXT_MAX], *q;
    set_txt(k->titulo,k->cache[0],k->tela==MINI?jogo_titulo[k->mini.tipo]:titulos[k->tela]);
    q=put(numero(a,p->moedas),"$ N"); putn(q,pet_nivel(p),1);
    set_txt(k->saldo,k->cache[1],a);
    u8 stats[4]={p->alimento,p->higiene,p->energia,p->feliz};
    static const char sigla[4][3]={"F ","H ","E ","A "};
    for(int i=0;i<4;i++) {
        putn(put(a,sigla[i]),stats[i],1);
        set_txt(k->valor[i],k->cache[2+i],a);
        lv_obj_set_width(k->barras[i],stats[i]?stats[i]*56/100+1:1);
        set_bg_color(k->barras[i],stats[i]<25?RGB(0xbc5543):RGB(0x9bc56d));
    }
    a[0]=b[0]=0;
    switch(k->tela) {
    case RANCHO:
        put(a,p->dormindo?"Katita esta dormindo":"Toque para fazer carinho");
        put(b,"Seu pequeno rancho");
        botoes(k,"Comida","Banho","Quarto","Jogos","Menu","Roupa"); break;
    case COZINHA:
        put(a,pet_item_nome(k->escolha));
        q=put(b,"Estoque: ");
        if(!k->escolha) put(q,"gratis");
        else putn(q,p->estoque[k->escolha],1);
        botoes(k,"<",">","Comer","Compra","Loja","Voltar"); break;
    case BANHO:
        put(a,"Sabao, espuma e carinho"); put(b,"Toque em Lavar");
        botoes(k,"","Lavar","","","Quarto","Voltar"); break;
    case QUARTO:
        put(a,p->dormindo?"Bons sonhos, Katita!":"Um descanso no rancho");
        put(b,p->dormindo?"Sono salvo ao fechar":"A energia volta ao dormir");
        botoes(k,"",p->dormindo?"Acordar":"Dormir","","","Banho","Voltar"); break;
    case LOJA:
    case ROUPA:
        put(a,pet_item_nome(k->escolha));
        if(k->escolha<6) {
            q=put(b,"Preco "); q=put(numero(q,pet_preco(k->escolha)),"$  Tem ");
            if(!k->escolha) put(q,"--"); else putn(q,p->estoque[k->escolha],1);
        } else if(p->comprados & (1u<<k->escolha)) put(b,"Seu: pode equipar");
        else put(numero(put(b,"Preco "),pet_preco(k->escolha))," moedas");
        if(k->tela==LOJA) botoes(k,"<",">","Compra","Aba","Roupa","Voltar");
        else botoes(k,"<",">","Vestir","Padrao","Loja","Voltar");
        break;
    case SALOON:
        put(a,jogo_nome[k->escolha%3]);
        putn(put(b,"Recorde: "),p->recordes[k->escolha%3],1);
        botoes(k,"<",">","Jogar","","Perfil","Voltar"); break;
    case MENU:
        put(a,"Bem-vindo ao seu rancho"); put(b,"Seu progresso fica salvo");
        botoes(k,"Loja","Roupa","Perfil","Trofeus","Ajustes","Rancho"); break;
    case PERFIL:
        q=numero(put(a,"XP "),p->xp); putn(put(q," N"),pet_nivel(p),1);
        if(!k->escolha) {
            q=numero(put(b,"Comidas "),p->comidas);
            numero(put(q," Banhos "),p->banhos);
        } else if(k->escolha==1) {
            q=numero(put(b,"Carinhos "),p->carinhos);
            numero(put(q," Jogos "),p->jogos);
        } else numero(put(b,"Minutos juntos: "),p->minutos);
        botoes(k,"<",">","","Trofeus","Jogos","Voltar"); break;
    case CONQUISTAS: {
        static const char nomes[][24]={"Primeira refeicao","Primeiro banho","100 carinhos",
          "100 refeicoes","5 acessorios","1000 moedas ganhas","Nivel 20","100 minijogos"};
        put(a,nomes[k->escolha%8]);
        put(b,p->conquistas & (1u<<(k->escolha%8))?"Conquista desbloqueada!":"+50 moedas e +50 XP");
        botoes(k,"<",">","","Perfil","","Voltar"); break;
    }
    case AJUSTES:
        put(a,"Preferencias salvas");
        q=put(b,p->opcoes&1?"Vib ON ":"Vib OFF ");
        put(q,p->opcoes&2?"Anim ON":"Anim OFF");
        botoes(k,"Vibrar","Animar","Poupar","Salvar","Mais","Voltar"); break;
    case MAIS:
        put(a,k->disco.bloqueado?"Save invalido: preservado":"Backup: estado anterior");
        put(b,"Reset: confirmar 2 vezes");
        botoes(k,"Backup","Reset","Sair","Relogio","Ajustes","Voltar"); break;
    case RELOGIO: {
        Hora h=k->hora;
        if(k->hora_ok) {
            q=putn(a,h.dia,2); q=putn(put(q,"/"),h.mes,2);
            q=putn(put(q,"/"),h.ano,4);
            q=putn(put(q," "),h.hora,2); putn(put(q,":"),h.minuto,2);
            put(b,k->disco.relogio?"Tempo offline: LIGADO":"Confira com a pulseira");
            botoes(k,"",k->disco.relogio?"Desliga":"Ativar","","","Atualiza","Voltar");
        } else {
            put(a,"Data/hora indisponivel");
            put(b,"Sem avancar por relogio");
            botoes(k,"",k->disco.relogio?"Desliga":"","","","Atualiza","Voltar");
        }
        break;
    }
    case CONFIRMAR:
        put(a,k->confirmar==1?"Restaurar o backup?":k->passo==1?"Apagar TODOS os dados?":"Tem certeza absoluta?");
        put(b,k->confirmar==1?"Volta ao estado anterior":"Esta acao reinicia Katita");
        botoes(k,"","Sim","","","Cancela",""); break;
    case MINI:
        if(k->mini.fim) {
            put(a,"Fim de jogo!");
            putn(put(b,"Pontos: "),k->mini.pontos,1);
            botoes(k,"","Repetir","","","Saloon","Voltar");
        } else {
            if(k->mini.tipo==0) {
                putn(put(a,"Milhos: "),k->mini.pontos,1);
                putn(put(b,"Vidas: "),k->mini.vidas,1);
                botoes(k,"<",""," >","","","Voltar");
            } else if(k->mini.tipo==1) {
                putn(put(a,"Pontos: "),k->mini.pontos,1);
                put(b,"Toque em Voar");
                botoes(k,"","Voar","","","","Voltar");
            } else {
                put(a,"Encontre os quatro pares");
                putn(put(b,"Tentativas: "),k->mini.tentativas,1);
                botoes(k,"","","","","","Voltar");
            }
        }
        break;
    }
    set_txt(k->info,k->cache[6],a);
    set_txt(k->detalhe,k->cache[7],b);
    const char *status=k->mensagem_ate>k->fase?k->mensagem:
        k->disco.erro?"ERRO no save: Ajustes":k->disco.sujo?"Salvando em instantes...":"Progresso salvo";
    set_txt(k->aviso,k->cache[8],status);
    for(int i=0;i<8;i++) {
        if(k->tela==MINI && k->mini.tipo==2 && !k->mini.fim)
            lv_obj_clear_flag(k->card[i],FL_HIDDEN);
        else lv_obj_add_flag(k->card[i],FL_HIDDEN);
    }
    cena((Tela *)(k+1),p,&k->mini,k->tela,k->fase,k->escolha,k->efeito,k->escala);
    lv_img_set_src(k->img,&k->quadro);
    k->redesenhar=0;
}
static void premiar(Katita *k) {
    if(k->tela==MINI && k->mini.fim && !k->premio) {
        pet_premio(&k->pet,k->mini.tipo,k->mini.pontos);
        k->premio=1; mudou(k);
        aviso(k,k->mini.pontos>0?"Premio no seu cofrinho!":"Rodada concluida!");
    }
}
static void novo_mini(Katita *k, int tipo) {
    mini_novo(&k->mini,tipo,lv_tick_get());
    k->premio=0;
    k->mensagem_ate=0;
    ir(k,MINI);
}
static void selecionar(Katita *k, int direcao, int max) {
    k->escolha=(k->escolha+direcao+max)%max;
    k->redesenhar=1;
}
static void agir(Katita *k, int n) {
    Pet *p=&k->pet;
    int t=k->tela;
    if(n==5 && t!=RANCHO && t!=MENU && t!=CONFIRMAR) {
        if(t==MINI) { ir(k,SALOON); k->escolha=k->mini.tipo; }
        else ir(k,RANCHO);
        return;
    }
    if(t==RANCHO) {
        static const u8 telas[6]={COZINHA,BANHO,QUARTO,SALOON,MENU,ROUPA};
        k->escolha=n==5?6:0; ir(k,telas[n]);
    } else if(t==MENU) {
        static const u8 telas[6]={LOJA,ROUPA,PERFIL,CONQUISTAS,AJUSTES,RANCHO};
        k->escolha=n==1?6:0; ir(k,telas[n]);
    } else if(t==COZINHA) {
        if(n<2) selecionar(k,n?1:-1,6);
        if(n==2) {
            if(pet_comer(p,k->escolha)) animar(k,2);
            else aviso(k,p->dormindo?"Acorde Katita primeiro":p->alimento==100?"Katita ja esta satisfeita":"Compre na loja primeiro");
        }
        if(n==3) {
            if(pet_comprar(p,k->escolha)) { mudou(k); aviso(k,"Comida no inventario"); }
            else aviso(k,"Saldo/estoque esgotado");
        }
        if(n==4) ir(k,LOJA);
    } else if(t==BANHO) {
        if(n==1) {
            if(pet_banho(p)) animar(k,3);
            else aviso(k,p->dormindo?"Acorde Katita primeiro":"Katita ja esta limpinha");
        }
        if(n==4) ir(k,QUARTO);
    } else if(t==QUARTO) {
        if(n==1) { pet_dormir(p); mudou(k); }
        if(n==4) ir(k,BANHO);
    } else if(t==LOJA || t==ROUPA) {
        if(n<2) {
            if(t==ROUPA) {
                k->escolha=6+(k->escolha-6+(n?1:-1)+10)%10;
                k->redesenhar=1;
            } else selecionar(k,n?1:-1,16);
        }
        if(n==2) {
            int ok=t==LOJA?pet_comprar(p,k->escolha):pet_equipar(p,k->escolha);
            if(ok) { mudou(k); aviso(k,t==LOJA?"Compra guardada!":"Visual atualizado!"); }
            else aviso(k,t==LOJA?"Sem saldo ou ja e seu":"Compre na loja primeiro");
        }
        if(n==3 && t==LOJA) {
            k->categoria=(k->categoria+1)%4;
            static const u8 inicio[4]={0,6,10,13};
            k->escolha=inicio[k->categoria]; k->redesenhar=1;
        } else if(n==3) {
            p->chapeu=p->lenco=p->acessorio=p->decoracao=0; mudou(k);
        }
        if(n==4) { k->escolha=6; ir(k,t==LOJA?ROUPA:LOJA); }
    } else if(t==SALOON) {
        if(n<2) selecionar(k,n?1:-1,3);
        if(n==2) {
            if(p->dormindo) aviso(k,"Acorde Katita primeiro");
            else novo_mini(k,k->escolha%3);
        }
        if(n==4) { k->escolha=0; ir(k,PERFIL); }
    } else if(t==PERFIL || t==CONQUISTAS) {
        if(n<2) selecionar(k,n?1:-1,t==PERFIL?3:8);
        if(n==3) { k->escolha=0; ir(k,t==PERFIL?CONQUISTAS:PERFIL); }
        if(n==4 && t==PERFIL) { k->escolha=0; ir(k,SALOON); }
    } else if(t==AJUSTES) {
        if(n<3) { p->opcoes^=1u<<n; mudou(k); }
        if(n==3) aviso(k,save_gravar(&k->disco,p)?"Salvo e verificado!":"Falha: backup preservado");
        if(n==4) ir(k,MAIS);
    } else if(t==MAIS) {
        if(n<2) { k->confirmar=n+1; k->passo=1; ir(k,CONFIRMAR); }
        if(n==2) { save_gravar(&k->disco,p); wm_open(3,-1,0,BACK_ANIM); }
        if(n==3) ir(k,RELOGIO);
        if(n==4) ir(k,AJUSTES);
    } else if(t==RELOGIO) {
        if(n==1) {
            u32 agora=rtc_agora();
            if(k->disco.relogio || agora) {
                k->disco.relogio=!k->disco.relogio;
                k->disco.instante=k->disco.relogio?agora:0;
                mudou(k);
                aviso(k,save_gravar(&k->disco,p)?"Preferencia salva":"Falha: backup preservado");
            }
        }
        if(n==4) { k->hora_ok=rtc_ler(&k->hora); k->redesenhar=1; }
    } else if(t==CONFIRMAR) {
        if(n==4) ir(k,MAIS);
        if(n==1) {
            if(k->confirmar==1) {
                aviso(k,save_restaurar(&k->disco,p)?"Backup restaurado":"Backup nao disponivel");
                ir(k,MAIS);
            } else if(k->passo==1) { k->passo=2; k->redesenhar=1; }
            else {
                pet_novo(p); k->disco.bloqueado=0;
                k->disco.relogio=k->disco.instante=0; mudou(k);
                if(save_gravar(&k->disco,p)) {
                    save_sujar(&k->disco); save_gravar(&k->disco,p);
                    aviso(k,"Um novo comeco!");
                } else aviso(k,"Falha ao salvar novo jogo");
                ir(k,RANCHO);
            }
        }
    } else if(t==MINI) {
        if(k->mini.fim) {
            if(n==1) novo_mini(k,k->mini.tipo);
            if(n==4) { k->escolha=k->mini.tipo; ir(k,SALOON); }
        } else if(k->mini.tipo==0 && (n==0 || n==2)) mini_acao(&k->mini,n==0?0:1);
        else if(k->mini.tipo==1 && n==1) mini_acao(&k->mini,2);
        k->redesenhar=1;
    }
}
static void toque(lv_event_t *evt) {
    Katita *k=lv_event_get_user_data(evt);
    lv_obj_t *alvo=lv_event_get_target(evt);
    if(lv_event_get_code(evt)!=EV_CLICKED) return;
    int i;
    for(i=0;i<6;i++) if(alvo==k->botao[i]) break;
    if(i<6) agir(k,i);
    else if(alvo==k->carinho) {
        if(k->tela==RANCHO) {
            if(pet_carinho(&k->pet)) animar(k,1);
            else aviso(k,k->pet.dormindo?"Bons sonhos!":"Katita gostou do carinho!");
        } else if(k->tela==COZINHA) agir(k,2);
        else if(k->tela==BANHO) agir(k,1);
    } else if(k->tela==MINI && k->mini.tipo==2) {
        for(i=0;i<8;i++) if(alvo==k->card[i]) break;
        if(i<8) { mini_acao(&k->mini,i); k->redesenhar=1; premiar(k); }
    }
    if(k->redesenhar) mostrar(k);
}
static void relogio(lv_timer_t *timer) {
    Katita *k=timer_user_data(timer);
    u32 agora=lv_tick_get(),delta=agora-k->ultimo;
    k->ultimo=agora;
    if(delta>60000) delta=60000;
    k->acumulado+=delta; k->fase++;
    if(k->acumulado>=60000) {
        pet_minutos(&k->pet,k->acumulado/60000);
        k->acumulado%=60000; mudou(k);
    }
    if(k->efeito && (i32)(agora-k->efeito_ate)>=0) {
        k->efeito=0; k->redesenhar=1;
    }
    if(k->tela==MINI && !k->mini.fim) {
        mini_passo(&k->mini); k->redesenhar=1; premiar(k);
    } else if((k->pet.opcoes&2) && !(k->pet.opcoes&4) && k->fase%4==0)
        k->redesenhar=1;
    if(k->fase==k->mensagem_ate) k->redesenhar=1;
    if(k->disco.sujo && !k->disco.bloqueado &&
       (agora-k->disco.alterado>=3000 || agora-k->disco.salvo>=60000)) {
        /* Em erro, no maximo uma tentativa automatica por minuto. */
        if(!k->disco.erro || agora-k->disco.salvo>=60000) {
            save_gravar(&k->disco,&k->pet); k->disco.salvo=agora;
            k->redesenhar=1;
        }
    }
    if(k->redesenhar) mostrar(k);
}
static void *criar(lv_obj_t *root) {
    int escala=2;
    Katita *k=app_malloc(sizeof *k+64+128*96*2);
    if(!k) { escala=1; k=app_malloc(sizeof *k+64+128*96/2); }
    if(!k) return 0;
    fill8(k,0,sizeof *k);
    k->escala=escala;
    int carregou=save_abrir(&k->disco,&k->pet);
    k->ultimo=lv_tick_get();
    k->timer=lv_timer_create(relogio,100,k);
    if(!k->timer) { app_free(k); return 0; }
    set_bg_color(root,RGB(0x241816));
    k->img=lv_img_create(root);
    lv_obj_set_pos(k->img,(256-128*escala)/2,78+(192-96*escala)/2);
    Tela *t=(Tela *)(k+1);
    mcopy(t->pal,katita_cores,64);
    t->pal[0]=0xff241816; /* Fundo opaco; zero e transparente so no blit. */
    k->quadro.hdr=ICON_HDR_I4(128*escala,96*escala);
    k->quadro.data=t; k->quadro.data_size=64+128*96*escala*escala/2;
    k->titulo=texto(root,5,5,130,PEQUENA,RGB(0xedbd66),"");
    k->saldo=texto(root,136,5,116,PEQUENA,RGB(0xfff5d6),"");
    for(int i=0;i<4;i++) {
        k->valor[i]=texto(root,4+i*64,34,60,PEQUENA,RGB(0xfff5d6),"");
        lv_obj_t *base=mk_box(root,4+i*64,60,57,6,0,RGB(0x533322));
        lv_obj_clear_flag(base,FL_CLICKABLE);
        k->barras[i]=mk_box(base,0,0,1,6,0,RGB(0x9bc56d));
        lv_obj_clear_flag(k->barras[i],FL_CLICKABLE);
    }
    k->carinho=mk_box(root,0,78,256,192,0,C_BLACK);
    set_bg_opa(k->carinho,0);
    lv_obj_add_event_cb(k->carinho,toque,EV_CLICKED,k);
    k->info=texto(root,3,82,250,PEQUENA,RGB(0xfff5d6),"");
    k->detalhe=texto(root,3,247,250,PEQUENA,RGB(0xfff5d6),"");
    k->aviso=texto(root,3,273,250,PEQUENA,RGB(0xedbd66),"");
    for(int i=0;i<6;i++) {
        lv_obj_t *b=mk_box(root,5+i%3*84,304+i/3*46,78,40,3,RGB(0x855432));
        k->botao[i]=b;
        k->legenda[i]=texto(b,0,8,78,PEQUENA,RGB(0xfff5d6),"");
        lv_obj_add_event_cb(b,toque,EV_CLICKED,k);
    }
    for(int i=0;i<8;i++) {
        int x=(256-128*escala)/2+(5+i%4*30)*escala;
        int y=78+(192-96*escala)/2+(19+i/4*35)*escala;
        lv_obj_t *c=mk_box(root,x,y,27*escala,31*escala,0,C_BLACK);
        set_bg_opa(c,0); k->card[i]=c;
        lv_obj_add_event_cb(c,toque,EV_CLICKED,k);
    }
    if(carregou==0) {
        save_gravar(&k->disco,&k->pet);
        if(!k->disco.erro) { save_sujar(&k->disco); save_gravar(&k->disco,&k->pet); }
        aviso(k,"Ola! Eu sou a Katita!");
    } else if(carregou<0) aviso(k,"Save invalido: Ajustes");
    mostrar(k);
    return k;
}
static int voltar(void *estado) {
    Katita *k=estado;
    if(k->tela==RANCHO) return 0;
    if(k->tela==MINI) { k->escolha=k->mini.tipo; ir(k,SALOON); }
    else ir(k,RANCHO);
    mostrar(k);
    return 1;
}
static void fechar(void *estado) {
    Katita *k=estado;
    lv_timer_del(k->timer);
    save_gravar(&k->disco,&k->pet);
    app_free(k);
}
APP_EXPORT(katita,"Katita",0,criar,voltar,fechar)

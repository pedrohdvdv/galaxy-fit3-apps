/* Dois registros pequenos e alternados. Nunca apaga o ultimo valido. */
#ifndef KATITA_SAVE_H
#define KATITA_SAVE_H
enum { SAVE_ID = 0x4b415431, SAVE_VERSAO = 1 };
typedef struct {
    u32 id, versao, sequencia;
    Pet pet;
    u32 instante, relogio;
    u32 crc;
} Registro;
typedef struct {
    u32 sequencia;
    int slot, sujo, erro, bloqueado;
    u32 alterado, salvo;
    u32 instante, relogio;
} Disco;

H const char *save_path(int slot) {
    return slot ? "/user/katita.bak" : "/user/katita.sav";
}
H int save_ler(int slot, Registro *r) {
    return blob_load(save_path(slot), r, sizeof *r) &&
        r->id == SAVE_ID && r->versao == SAVE_VERSAO &&
        r->crc == crc32_update(0, (const u8 *)r, sizeof *r - 4) &&
        pet_valido(&r->pet) && r->relogio <= 1;
}
H int save_recente(u32 a, u32 b) { return (i32)(a-b) > 0; }
H void save_sujar(Disco *d) {
    d->sujo = 1;
    d->alterado = lv_tick_get();
}
H int save_gravar(Disco *d, const Pet *p) {
    Registro r, prova;
    if (d->bloqueado) { d->erro = 1; return 0; }
    if (!d->sujo) return !d->erro;
    fill8(&r, 0, sizeof r);
    r.id = SAVE_ID;
    r.versao = SAVE_VERSAO;
    r.sequencia = d->sequencia + 1;
    mcopy(&r.pet, p, sizeof *p);
    r.relogio = d->relogio;
    r.instante = d->relogio ? rtc_agora() : 0;
    r.crc = crc32_update(0, (const u8 *)&r, sizeof r - 4);
    int alvo = 1-d->slot;
    i32 fd = f_open(save_path(alvo), "w");
    if (fd < 0) { d->erro = 1; return 0; }
    i32 n = f_write(fd, &r, sizeof r);
    f_close(fd);
    if (n != sizeof r || !save_ler(alvo, &prova) ||
        prova.sequencia != r.sequencia || prova.crc != r.crc) {
        d->erro = 1;
        return 0;
    }
    d->sequencia = r.sequencia;
    d->slot = alvo;
    d->instante = r.instante;
    d->sujo = d->erro = 0;
    d->salvo = lv_tick_get();
    return 1;
}
/* 1: carregado; 0: primeiro uso; -1: arquivos existem, mas nao recuperaveis. */
H int save_abrir(Disco *d, Pet *p) {
    Registro a, b;
    fill8(d, 0, sizeof *d);
    d->slot = 1;
    d->salvo = lv_tick_get();
    int va = save_ler(0, &a), vb = save_ler(1, &b);
    if (va || vb) {
        int k = !va || (vb && save_recente(b.sequencia, a.sequencia));
        Registro *r = k ? &b : &a;
        d->slot = k;
        d->sequencia = r->sequencia;
        mcopy(p, &r->pet, sizeof *p);
        d->relogio = r->relogio;
        d->instante = r->instante;
        if (d->relogio) {
            u32 agora = rtc_agora();
            /* Relogio atrasado/invalido nao cria passagem de tempo.
             * Limita saltos a sete dias; Katita nunca morre. */
            if (agora && d->instante && agora > d->instante) {
                u32 minutos = (agora-d->instante)/60;
                if (minutos > 10080) minutos = 10080;
                if (minutos) {
                    pet_minutos(p, minutos);
                    pet_conquistas(p);
                    save_sujar(d);
                }
            }
            d->instante = agora;
        }
        return 1;
    }
    /* Nao sobrescreve silenciosamente um save danificado ou de versao futura. */
    for (int k = 0; k < 2; k++) {
        i32 fd = f_open(save_path(k), "r");
        if (fd >= 0) {
            f_close(fd);
            d->erro = d->bloqueado = 1;
        }
    }
    pet_novo(p);
    if (d->bloqueado) return -1;
    save_sujar(d);
    return 0;
}
H int save_restaurar(Disco *d, Pet *p) {
    Registro r;
    if (!save_ler(1-d->slot, &r)) return 0;
    mcopy(p, &r.pet, sizeof *p);
    save_sujar(d);
    return save_gravar(d, p);
}
#endif

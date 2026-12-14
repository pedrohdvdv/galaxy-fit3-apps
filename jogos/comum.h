#ifndef JOGOS_COMUM_H
#define JOGOS_COMUM_H
#include "ui.h"

/* RGB565, como as cores do firmware. */
#define RGB(c) ((((c) >> 8) & 0xf800) | (((c) >> 5) & 0x07e0) | (((c) >> 3) & 31))
#define MENTA RGB(0x61f4ce)
#define LILAS RGB(0xc3a4ff)
#define NOITE RGB(0x171d2b)
#define AZUL RGB(0x3449bf)
#define NEVOA RGB(0xabbad1)
#define PEQUENA ROBOTO_MEDIUM(10)

H u32 proxima(u32 *semente) {
    u32 x = *semente ^ lv_tick_get();
    if (!x) x = 0x9e3779b9u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *semente = x;
    return x;
}

static lv_obj_t *texto(lv_obj_t *pai, int x, int y, int largura,
                       const void *fonte, u16 cor, const char *valor) {
    lv_obj_t *l = mk_text(pai, x, y, largura, fonte, cor, ALIGN_CENTER, valor);
    lv_obj_clear_flag(l, FL_CLICKABLE);
    return l;
}

/* Somente o ultimo campo do registro e o CRC. O identificador inclui a versao. */
H int carregar(const char *path, void *dados, u32 n, u32 id) {
    u32 *crc = (u32 *)((u8 *)dados + n - 4);
    if (blob_load(path, dados, n) && *crc == crc32_update(id, dados, n - 4)) return 1;
    fill8(dados, 0, n);
    return 0;
}

H void gravar(const char *path, void *dados, u32 n, u32 id) {
    u32 *crc = (u32 *)((u8 *)dados + n - 4);
    *crc = crc32_update(id, dados, n - 4);
    blob_save(path, dados, n);
}
#endif

"""Gera o pixel art do Katita: sprites, ícones e PNGs.

Formas desenhadas à mão (retângulos, elipses, polígonos, linhas e
corridas de pixels) — nada de arte aleatória. Saída sem antialias:
grade de índices de paleta, depois I4 (2 pixels por byte).
"""
from pathlib import Path
from PIL import Image
import math

RAIZ = Path(__file__).resolve().parent.parent
SAIDA = RAIZ / "jogos" / "katita"
W, H = 48, 64

# 0 transparente | 1 contorno | 2 marrom escuro | 3 marrom madeira | 4 bege
# 5 ouro | 6 marfim | 7 branco | 8 cinza sombra | 9 laranja | 10 verde
# 11 verde claro | 12 azul céu | 13 azul | 14 vermelho | 15 roxo
HEX = [0x00000000, 0xFF241816, 0xFF533322, 0xFF855432, 0xFFB78049,
       0xFFEDBD66, 0xFFFFF5D6, 0xFFFFFFFF, 0xFFB6C0BD, 0xFFF78C3D,
       0xFF548447, 0xFF9BC56D, 0xFF7FBAD0, 0xFF3E718B, 0xFFBC5543,
       0xFF956E9C]


class G:
    """Grade de índices de paleta."""

    def __init__(self, w, h):
        self.w, self.h = w, h
        self.d = [[0] * w for _ in range(h)]

    def px(self, x, y, c):
        if c and 0 <= x < self.w and 0 <= y < self.h:
            self.d[int(y)][int(x)] = c

    def clr(self, x, y):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.d[int(y)][int(x)] = 0

    def ret(self, x0, y0, x1, y1, c):
        for y in range(int(y0), int(y1) + 1):
            for x in range(int(x0), int(x1) + 1):
                self.px(x, y, c)

    def eli(self, cx, cy, rx, ry, c):
        for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
            for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
                if ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1.0:
                    self.px(x, y, c)

    def lin(self, x0, y0, x1, y1, c, w=1):
        dx, dy = x1 - x0, y1 - y0
        n = dx * dx + dy * dy or 1
        r = max(w / 2.0, 0.55)
        for y in range(int(min(y0, y1)) - 2, int(max(y0, y1)) + 3):
            for x in range(int(min(x0, x1)) - 2, int(max(x0, x1)) + 3):
                t = max(0.0, min(1.0, ((x - x0) * dx + (y - y0) * dy) / n))
                if (x - (x0 + t * dx)) ** 2 + (y - (y0 + t * dy)) ** 2 <= r * r:
                    self.px(x, y, c)

    def trx(self, pts, c, w=1):
        for i in range(len(pts) - 1):
            self.lin(pts[i][0], pts[i][1], pts[i + 1][0], pts[i + 1][1], c, w)

    def pol(self, pts, c):
        ys = [p[1] for p in pts]
        for y in range(int(min(ys)), int(max(ys)) + 1):
            xs = []
            n = len(pts)
            for i in range(n):
                x1, y1 = pts[i]
                x2, y2 = pts[(i + 1) % n]
                if (y1 <= y < y2) or (y2 <= y < y1):
                    xs.append(x1 + (y - y1) * (x2 - x1) / (y2 - y1))
            xs.sort()
            for i in range(0, len(xs) - 1, 2):
                for x in range(int(math.ceil(xs[i])), int(math.floor(xs[i + 1])) + 1):
                    self.px(x, y, c)

    def borda(self, pts, c):
        n = len(pts)
        for i in range(n):
            x1, y1 = pts[i]
            x2, y2 = pts[(i + 1) % n]
            self.lin(x1, y1, x2, y2, c, 1)

    def copia(self, out, ox, oy):
        for y in range(self.h):
            for x in range(self.w):
                if self.d[y][x]:
                    out.px(x + ox, y + oy, self.d[y][x])


def contorno(g):
    """Contorno preto de 1px ao redor da silhueta."""
    base = [r[:] for r in g.d]
    for y in range(g.h):
        for x in range(g.w):
            if not base[y][x]:
                continue
            fora = ((x == 0 or not base[y][x - 1]) or (x == g.w - 1 or not base[y][x + 1])
                    or (y == 0 or not base[y - 1][x]) or (y == g.h - 1 or not base[y + 1][x]))
            if fora:
                g.d[y][x] = 1


# ---------------------------------------------------------------- corpo
def cauda(g):
    g.pol([(13, 49), (6, 56), (9, 60), (16, 54)], 6)
    g.lin(12, 51, 8, 57, 8, 1)


def pernas(g, juntos=False):
    alas = ((18, 20), (29, 31)) if juntos else ((17, 19), (30, 32))
    for a, b in alas:
        g.ret(a, 55, b, 59, 9)
    for a, b in alas:
        c = (a + b) / 2.0
        g.lin(c, 59, c - 3, 62, 1, 2)
        g.lin(c, 59, c, 62, 1, 2)
        g.lin(c, 59, c + 3, 62, 1, 2)


def corpo(g, rx=13):
    g.eli(24, 45, rx, 13, 8)
    g.eli(23, 44, rx - 1, 12, 6)


def cabeca(g):
    g.eli(24, 27, 12, 10, 8)
    g.eli(23, 26, 11, 9, 6)


def asa(g, pts, linhas):
    g.pol(pts, 6)
    for a, b in linhas:
        g.lin(a[0], a[1], b[0], b[1], 8, 1)
    g.borda(pts, 1)


def elir(g, cx, cy, rx, ry, c, y0, y1):
    """Elipse recortada às linhas y0..y1 (pálpebra, miolo do olho)."""
    for y in range(int(y0), int(y1) + 1):
        for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
            if ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1.0:
                g.px(x, y, c)


def anel(g, cx, cy, rx, ry, c):
    """Aro de 1px ao redor de uma elipse preenchida."""
    for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
        for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
            fora = ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 > 1.0
            miolo = ((x - cx) / (rx - 0.9)) ** 2 + ((y - cy) / (ry - 0.9)) ** 2 <= 1.0
            if not fora and not miolo:
                g.px(x, y, c)


def bochecha(g, cx, cy, rx=2.5, ry=2.5):
    g.eli(cx, cy, rx, ry, 9)
    anel(g, cx, cy, rx, ry, 1)


def olho(g, cx, cy, rx=3, ry=3.5):
    g.eli(cx, cy, rx, ry, 1)
    g.ret(cx - 2, cy - 2, cx - 1, cy - 1, 7)


def bico(g, dy=0, aberto=False, risonho=False):
    if aberto:
        cima = [(21, 32 + dy), (25, 32 + dy), (26, 34 + dy), (21, 34 + dy)]
        g.pol(cima, 2)
        g.borda(cima, 1)
        g.pol([(21, 34 + dy), (26, 34 + dy), (25, 37 + dy), (22, 37 + dy)], 1)
        baixo = [(22, 36 + dy), (26, 36 + dy), (25, 38 + dy), (23, 38 + dy)]
        g.pol(baixo, 2)
        g.borda(baixo, 1)
        return
    if risonho:
        cima = [(21, 32 + dy), (26, 32 + dy), (26, 34 + dy), (21, 34 + dy)]
        g.pol(cima, 2)
        g.borda(cima, 1)
        g.pol([(21, 34 + dy), (26, 34 + dy), (25, 37 + dy), (22, 37 + dy)], 1)
        g.pol([(22, 36 + dy), (25, 36 + dy), (24, 37 + dy), (23, 37 + dy)], 14)
        return
    pts = [(21, 32 + dy), (26, 32 + dy), (26, 34 + dy), (23, 36 + dy),
           (20, 34 + dy)]
    g.pol(pts, 2)
    g.ret(22, 33 + dy, 24, 33 + dy, 3)
    g.borda(pts, 1)


# ------------------------------------------------------------- chapéu
def chapeu(g):
    """Coroa com vinco (topo em y2), aba de pontas levantadas e pena branca."""
    coroa = [(16, 20), (16, 12), (18, 7), (21, 4), (24, 2),
             (27, 4), (30, 7), (32, 12), (32, 20)]
    g.pol(coroa, 3)
    g.lin(24, 5, 24, 12, 2, 1)
    g.ret(16, 13, 32, 15, 2)
    g.ret(23, 13, 25, 15, 5)
    # pena branca saindo do barrete, atrás da aba
    g.trx([(16, 17), (13, 12), (11, 8), (10, 4)], 7, 5)
    g.trx([(13, 12), (11, 8), (10, 4)], 7, 3)
    g.trx([(15, 15), (12, 10), (10, 5)], 8, 1)
    brim = [(4, 15), (14, 17), (24, 18), (34, 17), (44, 15),
            (45, 19), (34, 21), (24, 22), (14, 21), (3, 19)]
    g.pol(brim, 3)
    g.borda(brim, 1)


def bandana(g):
    """Lenço marrom atado no peito, entre a cabeça e o corpo."""
    pts = [(17, 37), (31, 37), (30, 40), (24, 42), (18, 40)]
    g.pol(pts, 3)
    g.borda(pts, 1)
    for x, y in ((20, 39), (24, 40), (28, 39)):
        g.px(x, y, 4)
    g.eli(33, 41, 2, 2, 3)
    anel(g, 33, 41, 2, 2, 1)
    g.px(33, 41, 4)


# ---------------------------------------------------------------- poses
def base(juntos=False, rx=13):
    g = G(W, H)
    cauda(g)
    pernas(g, juntos)
    corpo(g, rx)
    cabeca(g)
    return g


def limpa_fundo(g):
    """Mantém a silhueta dentro da grade: pés em y62, topo do chapéu em y2."""
    for x in range(W):
        g.clr(x, 0)
        g.clr(x, 1)
        g.clr(x, 63)
    for y in range(H):
        g.clr(0, y)
        g.clr(W - 1, y)


def pose_onda():
    """0 - acenando, asa direita erguida, olhos abertos."""
    g = base()
    asa(g, [(20, 38), (16, 41), (14, 47), (16, 53), (20, 54), (23, 47), (23, 41)],
        [((18, 42), (19, 51)), ((20, 43), (21, 50))])
    asa_dir = [(30, 43), (38, 27), (42, 25), (45, 29), (42, 34),
               (37, 39), (35, 47), (31, 48)]
    g.pol(asa_dir, 6)
    g.trx([(33, 44), (40, 31), (43, 29)], 8, 1)
    g.trx([(36, 46), (42, 36)], 8, 1)
    g.borda(asa_dir, 1)
    bandana(g)
    chapeu(g)
    bochecha(g, 16, 32)
    bochecha(g, 31, 32)
    olho(g, 18, 27)
    olho(g, 28, 27)
    bico(g)
    limpa_fundo(g)
    contorno(g)
    return g


def pose_feliz():
    """1 - feliz, olhos fechados em arco, asas abertas, boca sorrindo."""
    g = base()
    for pts, linhas in (
            ([(21, 40), (15, 35), (10, 34), (6, 36), (7, 40), (11, 43), (19, 45)],
             [((19, 41), (11, 36)), ((17, 44), (10, 41))]),
            ([(27, 40), (33, 35), (38, 34), (42, 36), (41, 40), (37, 43), (29, 45)],
             [((29, 41), (37, 36)), ((31, 44), (38, 41))])):
        asa(g, pts, linhas)
    bandana(g)
    chapeu(g)
    bochecha(g, 16, 32)
    bochecha(g, 31, 32)
    g.trx([(15, 28), (17, 26), (19, 25), (21, 26), (23, 28)], 1, 2)
    g.trx([(25, 28), (27, 26), (29, 25), (31, 26), (33, 28)], 1, 2)
    bico(g, risonho=True)
    limpa_fundo(g)
    contorno(g)
    return g


def pose_comendo():
    """2 - milho segurado diante do peito, bico aberto, pálpebras meiuzinhas."""
    g = base()
    asa(g, [(28, 38), (32, 41), (34, 47), (32, 53), (28, 54), (25, 47), (25, 41)],
        [((29, 42), (31, 51)), ((31, 43), (32, 50))])
    bandana(g)
    g.eli(19, 39, 3.5, 4.5, 5)
    for x, y in ((18, 37), (20, 37), (17, 39), (19, 39), (21, 39),
                 (18, 41), (20, 41)):
        g.px(x, y, 3)
    mao = [(14, 44), (19, 43), (21, 47), (17, 51), (12, 50), (11, 46)]
    g.pol(mao, 6)
    g.trx([(13, 47), (18, 45)], 8, 1)
    g.borda(mao, 1)
    chapeu(g)
    for cx in (18, 28):
        elir(g, cx, 27, 3, 3, 6, 24, 25)
        elir(g, cx, 27, 3, 3, 1, 26, 30)
    bochecha(g, 16, 32)
    bochecha(g, 31, 32)
    bico(g, aberto=True)
    limpa_fundo(g)
    contorno(g)
    return g


def pose_dormindo():
    """3 - dormindo de pé, cabeça pousada, olhos fechados, corpo arrepiado."""
    g = base(juntos=True, rx=14)
    asa(g, [(20, 38), (16, 41), (14, 47), (16, 53), (20, 54), (23, 47), (23, 41)],
        [((18, 42), (19, 51)), ((20, 43), (21, 50))])
    asa(g, [(28, 38), (32, 41), (34, 47), (32, 53), (28, 54), (25, 47), (25, 41)],
        [((29, 42), (31, 51)), ((31, 43), (32, 50))])
    bandana(g)
    chapeu(g)
    bochecha(g, 16, 32)
    bochecha(g, 31, 32)
    g.trx([(15, 27), (18, 28), (21, 29)], 1, 2)
    g.trx([(25, 27), (28, 28), (31, 29)], 1, 2)
    bico(g, dy=1)
    for cx, cy in ((40, 6), (44, 11)):
        for dx, dy in ((0, -1), (-1, 0), (0, 0), (1, 0), (0, 1)):
            g.px(cx + dx, cy + dy, 15)
    limpa_fundo(g)
    contorno(g)
    return g


POSES = (pose_onda, pose_feliz, pose_comendo, pose_dormindo)


# --------------------------------------------------------------- ícones
def ic_milho():
    g = G(16, 16)
    g.eli(8, 7, 3, 5, 5)
    for x, y in ((7, 4), (9, 4), (6, 6), (8, 6), (10, 6),
                 (7, 8), (9, 8), (6, 10), (8, 10), (10, 10)):
        g.px(x, y, 3)
    g.pol([(4, 11), (2, 15), (6, 15), (7, 11)], 10)
    g.pol([(12, 11), (14, 15), (10, 15), (9, 11)], 11)
    contorno(g)
    return g


def ic_maca():
    g = G(16, 16)
    g.eli(8, 9, 5, 4.5, 14)
    g.ret(8, 2, 9, 4, 3)
    g.pol([(10, 3), (14, 4), (11, 6)], 10)
    g.ret(5, 6, 6, 7, 7)
    contorno(g)
    return g


def ic_cenoura():
    g = G(16, 16)
    g.pol([(4, 4), (12, 4), (8, 15)], 9)
    g.lin(6, 7, 7, 9, 2, 1)
    g.lin(9, 7, 10, 9, 2, 1)
    g.lin(7, 11, 8, 13, 2, 1)
    g.lin(6, 4, 4, 1, 10, 2)
    g.lin(8, 4, 8, 1, 10, 2)
    g.lin(10, 4, 12, 1, 10, 2)
    contorno(g)
    return g


def ic_banana():
    g = G(16, 16)
    g.trx([(3, 6), (5, 10), (9, 11), (13, 9), (14, 5)], 5, 4)
    g.trx([(5, 8), (8, 10), (12, 9)], 3, 1)
    for x, y in ((3, 6), (4, 7), (14, 5), (13, 6)):
        g.px(x, y, 2)
    contorno(g)
    return g


def ic_girassol():
    g = G(16, 16)
    g.lin(8, 11, 8, 15, 10, 2)
    g.pol([(9, 13), (12, 14), (9, 15)], 11)
    for cx, cy in ((8, 3), (8, 13), (3, 8), (13, 8),
                   (5, 5), (11, 5), (5, 11), (11, 11)):
        g.eli(cx, cy, 1.8, 1.8, 5)
    g.eli(8, 8, 3, 3, 1)
    g.eli(8, 8, 2, 2, 2)
    contorno(g)
    return g


def ic_sabao():
    g = G(16, 16)
    g.pol([(3, 8), (13, 8), (13, 13), (11, 15), (5, 15), (3, 13)], 12)
    g.ret(4, 9, 12, 10, 7)
    g.ret(5, 14, 11, 14, 13)
    for cx, cy in ((4, 4), (8, 2), (12, 5)):
        g.eli(cx, cy, 2.5, 2.5, 7)
        for y in range(cy - 2, cy + 3):
            for x in range(cx - 2, cx + 3):
                if ((x - cx) / 1.5) ** 2 + ((y - cy) / 1.5) ** 2 <= 1.0:
                    g.clr(x, y)
    contorno(g)
    return g


def ic_coracao():
    g = G(16, 16)
    pts = [(8, 15), (3, 10), (3, 7), (5, 5), (7, 5), (8, 7),
           (9, 5), (11, 5), (13, 7), (13, 10)]
    g.pol(pts, 14)
    g.ret(5, 7, 6, 8, 7)
    contorno(g)
    return g


def ic_estrela():
    g = G(16, 16)
    pts = []
    for i in range(10):
        a = math.radians(-90 + i * 36)
        r = 7 if i % 2 == 0 else 3
        pts.append((8 + r * math.cos(a), 8 + r * math.sin(a)))
    g.pol(pts, 5)
    g.ret(7, 4, 8, 5, 7)
    contorno(g)
    return g


def ic_cacto():
    g = G(16, 16)
    g.ret(7, 2, 10, 12, 10)
    g.ret(5, 6, 7, 7, 10)
    g.ret(5, 4, 6, 6, 10)
    g.ret(10, 5, 12, 6, 10)
    g.ret(11, 3, 12, 5, 10)
    g.lin(8, 3, 8, 11, 11, 1)
    for x, y in ((6, 5), (9, 7), (6, 7), (11, 4)):
        g.px(x, y, 7)
    g.ret(3, 11, 13, 12, 2)
    g.pol([(4, 13), (12, 13), (11, 15), (5, 15)], 3)
    contorno(g)
    return g


ITENS = (ic_milho, ic_maca, ic_cenoura, ic_banana, ic_girassol,
         ic_sabao, ic_coracao, ic_estrela, ic_cacto)


# ----------------------------------------------------- ícone 64x64
def closeup():
    """Rosto + chapéu do Katita em 32x32, ampliado 2x (vizinho mais próximo)."""
    g = G(32, 32)
    g.eli(16, 22, 12, 9, 8)
    g.eli(15, 21, 11, 8, 6)
    # chapéu
    g.eli(16, 8, 9, 6, 3)
    g.ret(9, 10, 23, 11, 2)
    g.ret(15, 10, 16, 11, 5)
    g.trx([(11, 11), (8, 7), (6, 3)], 7, 4)
    g.trx([(10, 10), (6, 3)], 8, 1)
    g.eli(16, 15, 15, 3, 3)
    for x, y0, y1 in ((1, 14, 17), (2, 13, 18), (3, 12, 18), (4, 13, 18)):
        g.ret(x, y0, x, y1, 3)
    for x, y0, y1 in ((30, 14, 17), (29, 13, 18), (28, 12, 18), (27, 13, 18)):
        g.ret(x, y0, x, y1, 3)
    # rosto voltado à esquerda
    olho(g, 10, 21, 3, 3)
    olho(g, 21, 21, 3, 3)
    bochecha(g, 7, 27)
    bochecha(g, 23, 27)
    pts = [(13, 25), (18, 25), (18, 28), (16, 31), (13, 30), (12, 27)]
    g.pol(pts, 2)
    g.ret(14, 25, 17, 26, 3)
    g.borda(pts, 1)
    contorno(g)
    return g


# ------------------------------------------------------------ saída
def rgba(c):
    return ((c >> 16) & 255, (c >> 8) & 255, c & 255, c >> 24)


def para_imagem(g, escala=1):
    im = Image.new("RGBA", (g.w * escala, g.h * escala))
    px = im.load()
    for y in range(g.h):
        for x in range(g.w):
            c = HEX[g.d[y][x]]
            if not c:
                continue
            r, gr, b, a = rgba(c)
            for j in range(escala):
                for i in range(escala):
                    px[x * escala + i, y * escala + j] = (r, gr, b, a)
    return im


def empacota(g):
    """I4: nibble alto = pixel da esquerda, 2 pixels por byte."""
    out = bytearray()
    for y in range(g.h):
        for x in range(0, g.w, 2):
            out.append(((g.d[y][x] & 15) << 4) | (g.d[y][x + 1] & 15))
    return bytes(out)


FONTE = {
    "K": ("X..X.", "X.X..", "XX...", "X.X..", "X..X."),
    "A": (".XXX.", "X...X", "XXXXX", "X...X", "X...X"),
    "T": ("XXXXX", "..X..", "..X..", "..X..", "..X.."),
    "I": ("XXXXX", "..X..", "..X..", "..X..", "XXXXX"),
}


def legenda(g, texto, ox, oy, cor=7):
    x = ox
    for ch in texto:
        mapa = FONTE[ch]
        for j, linha in enumerate(mapa):
            for i, c in enumerate(linha):
                if c == "X":
                    g.px(x + i + 1, oy + j + 1, 1)
                    g.px(x + i, oy + j, cor)
        x += 6
    return x


def folha(poses):
    esc = 2
    larg, alt = W * esc, H * esc
    marg, esp, topo = 8, 8, 24
    im = Image.new("RGBA", (marg * 2 + 4 * larg + 3 * esp, topo + alt + marg),
                   rgba(HEX[8]))
    px = im.load()
    for i, g in enumerate(poses):
        ox = marg + i * (larg + esp)
        for y in range(g.h):
            for x in range(g.w):
                c = HEX[g.d[y][x]]
                if not c:
                    continue
                cor = rgba(c)
                for j in range(esc):
                    for k in range(esc):
                        px[ox + x * esc + k, topo + y * esc + j] = cor
    leg = G(im.width, im.height)
    legenda(leg, "KATITA", marg, 8)
    for y in range(leg.h):
        for x in range(leg.w):
            if leg.d[y][x]:
                px[x, y] = rgba(HEX[leg.d[y][x]])
    return im


def hexlin(dados, por_linha=48):
    linhas = []
    for i in range(0, len(dados), por_linha):
        linhas.append("    " + ", ".join("0x%02X" % b
                                         for b in dados[i:i + por_linha]) + ",")
    return "\n".join(linhas)


def cabecalho(poses, itens):
    p = [empacota(g) for g in poses]
    it = [empacota(g) for g in itens]
    assert all(len(x) == 1536 for x in p) and all(len(x) == 128 for x in it)
    total = sum(len(x) for x in p) + sum(len(x) for x in it)
    assert total < 8192, total
    cores = ",\n    ".join(
        ", ".join("0x%08X" % c for c in HEX[i:i + 4]) for i in range(0, 16, 4))
    nomes = ("KAT_CORN, KAT_APPLE, KAT_CARROT, KAT_BANANA, KAT_SUNFLOWER,\n"
             "    KAT_SOAP, KAT_HEART, KAT_STAR, KAT_CACTUS")
    txt = """#ifndef JOGOS_KATITA_ARTE_H
#define JOGOS_KATITA_ARTE_H
/* Katita: calopsita branca de chapéu de cowboy. Pixel art proprio,
   gerado por testes/arte_katita.py (sem antialias, sem emoji).
   I4: 2 pixels por byte, nibble alto = pixel da esquerda; 0 = transparente. */
enum { KAT_W = 48, KAT_H = 64, KAT_POSES = 4 };

/* 0xAARRGGBB (BGRA little endian na memoria); indice 0 = transparente.
   1 contorno | 2 marrom escuro | 3 marrom madeira | 4 bege | 5 ouro
   6 marfim | 7 branco | 8 cinza sombra | 9 laranja | 10 verde
   11 verde claro | 12 azul ceu | 13 azul | 14 vermelho | 15 roxo */
static const u32 katita_cores[16] = {
    %s
};

/* 4 poses de 48x64 (onda, feliz com olhos fechados, comendo, dormindo). */
static const u8 katita_sprites[4][1536] = {
%s
};

/* Itens de 16x16 na ordem: milho, maca, cenoura, banana, girassol,
   sabao, coracao, estrela, cactus. */
enum { %s,
    KAT_ITENS = 9, KAT_ITEM_COUNT = KAT_ITENS };
static const u8 katita_itens[9][128] = {
%s
};
#endif
""" % (cores,
       "\n".join("  { /* %d */\n%s\n  }," % (i, hexlin(b))
                 for i, b in enumerate(p)),
       nomes,
       "\n".join("  { /* %d */\n%s\n  }," % (i, hexlin(b, 32))
                 for i, b in enumerate(it)))
    return txt, total


def main():
    SAIDA.mkdir(parents=True, exist_ok=True)
    poses = [f() for f in POSES]
    itens = [f() for f in ITENS]
    for i, g in enumerate(poses):
        linhas = sum(1 for y in range(H) if g.d[y][0] or g.d[y][W - 1])
        topo = min(y for y in range(H) if any(g.d[y]))
        base = max(y for y in range(H) if any(g.d[y]))
        assert topo == 2 and base == 62, (i, topo, base)
    texto, total = cabecalho(poses, itens)
    (SAIDA / "arte.h").write_text(texto, encoding="utf-8")
    para_imagem(closeup(), 2).save(SAIDA / "icone.png")
    folha(poses).save(SAIDA / "sprites.png")
    print("arte.h %d bytes de arte binaria; pngs gravados em %s"
          % (total, SAIDA))


if __name__ == "__main__":
    main()




"""Desenha os ícones originais em alta resolução e reduz para o Hub."""
from pathlib import Path
from PIL import Image, ImageDraw

RAIZ = Path(__file__).resolve().parents[1]
MENTA, LILAS, NOITE = "#61f4ce", "#c3a4ff", "#171d2b"


def icone(nome):
    im = Image.new("RGBA", (512, 512))
    d = ImageDraw.Draw(im)
    d.ellipse((1, 1, 510, 510), NOITE)
    if nome == "2048":
        for i, cor in enumerate((MENTA, "#62d9ff", LILAS, "#ffdd75")):
            x, y = 89 + (i % 2) * 178, 89 + (i // 2) * 178
            d.rounded_rectangle((x, y, x + 155, y + 155), 44, cor)
            if i == 3:
                d.polygon([(x+78, y+14), (x+98, y+58), (x+141, y+78),
                           (x+98, y+98), (x+78, y+141), (x+58, y+98),
                           (x+14, y+78), (x+58, y+58)], NOITE)
    elif nome == "doom":
        d.ellipse((1, 1, 510, 510), "#310f22")
        for raio, cor in ((224, "#ec3934"), (198, "#6e1632")):
            d.ellipse((256-raio, 256-raio, 256+raio, 256+raio), cor)
        d.polygon([(256, 39), (294, 167), (406, 100), (361, 240), (476, 228),
                   (256, 492), (36, 228), (151, 240), (106, 100), (218, 167)], "#190e24")
        for lado in (1, -1):
            def face(pontos, cor):
                d.polygon([(256 + lado*x, y) for x, y in pontos], cor)
            face([(0, 92), (38, 224), (115, 160), (87, 270), (167, 264),
                  (0, 446)], "#ff842b" if lado == 1 else "#ff3e36")
            face([(0, 178), (43, 285), (97, 265), (0, 409)], "#ffde5b")
            face([(0, 234), (31, 311), (0, 376)], "#ffffda")
    else:
        d.line((103, 412, 411, 104), "#495676", 17)
        for x, y in ((99, 100), (269, 270)):
            d.line((x, y, x+139, y+139), MENTA, 40)
            d.line((x+139, y, x, y+139), MENTA, 40)
        d.ellipse((261, 91, 422, 252), outline=LILAS, width=40)
        d.ellipse((90, 260, 251, 421), outline=LILAS, width=40)
    im.resize((64, 64), Image.Resampling.LANCZOS).save(RAIZ / "jogos" / nome / "icone.png")


if __name__ == "__main__":
    for jogo in ("2048", "jogo_velha", "doom"):
        icone(jogo)

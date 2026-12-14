"""Testes do ARM real de Katita. Firmware/LVGL/flash simulados, nao hardware."""
from pathlib import Path
import struct
import sys
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parent))
from pulseira import Fit, HEAP

SAV = "/user/katita.sav"
BAK = "/user/katita.bak"


def click(f, n):
    f.evento_em(44+n % 3*84, 324+n//3*46)


def clock_screen(f):
    click(f, 4)  # menu
    click(f, 4)  # ajustes
    click(f, 4)  # mais
    click(f, 3)  # relogio


def newer(files):
    return max(files.values(), key=lambda b: struct.unpack_from("<I", b, 8)[0])


def coin(files):
    return struct.unpack_from("<I", newer(files), 12)[0]


def valid(b):
    assert struct.unpack_from("<II", b) == (0x4b415431, 1)
    assert zlib.crc32(b[:-4]) == struct.unpack_from("<I", b, len(b)-4)[0]


class FaultFit(Fit):
    fail_write = False
    fail_open = False
    partial = False

    def api(self, cpu, addr, tamanho, dados):
        from pulseira import API, REGS
        from unicorn.arm_const import UC_ARM_REG_R0
        fn = API[addr]
        a, b, c, d = (cpu.reg_read(r) for r in REGS)
        if fn == "f_open" and self.fail_open and self.string(b) == "w":
            cpu.reg_write(UC_ARM_REG_R0, 0xffffffff)
            return
        if fn == "f_write" and (self.fail_write or self.partial):
            self.escritas += 1
            n = c//2 if self.partial else 0
            self.arquivos[self.path] = bytes(cpu.mem_read(b, n))
            cpu.reg_write(UC_ARM_REG_R0, n)
            return
        super().api(cpu, addr, tamanho, dados)


def main():
    f = Fit("katita")
    assert "KATITA" in f.textos()
    assert set(f.arquivos) == {SAV, BAK}
    for b in f.arquivos.values():
        valid(b)
        assert len(b) < 512
    assert coin(f.arquivos) == 100
    assert not f.leituras_rtc, "RTC desativado nao deve ser chamado"
    f.previa()
    # O primeiro estado tambem deve ser identico apos realocacao do ARM.
    relocated = Fit("katita", dict(f.arquivos), base=0x20168000)
    pet = newer(f.arquivos)[12:88]
    assert bytes(relocated.cpu.mem_read(HEAP, len(pet))) == pet
    assert "KATITA" in relocated.textos()
    relocated.fim()
    # Navega por todas as telas e registra previas.
    click(f, 0)  # cozinha
    click(f, 1)  # milho
    click(f, 3)  # comprar5
    f.avanca(3100)
    assert coin(f.arquivos) == 95
    click(f, 2)  # comer
    f.avanca(3100)
    f.previa("previa_cozinha")
    click(f, 5)
    click(f, 1)
    click(f, 1)
    f.avanca(3100)
    f.previa("previa_banho")
    click(f, 4)  # quarto
    click(f, 1)  # dormir
    f.avanca(3100)
    f.previa("previa_quarto")
    salvo = newer(f.arquivos)
    f.fim()
    files = dict(f.arquivos)
    g = Fit("katita", files)
    assert "Katita esta dormindo" in g.textos()
    assert newer(files) == salvo
    assert not g.escritas, "Abrir um save valido nao deve gastar flash"
    click(g, 2)
    click(g, 1)  # acordar
    click(g, 5)
    click(g, 4)  # menu
    g.previa("previa_menu")
    for n, tela in ((0, "loja"), (1, "roupa"), (2, "perfil"),
                    (3, "conquistas"), (4, "ajustes")):
        click(g, n)
        g.previa("previa_"+tela)
        click(g, 5)
        click(g, 4)
    click(g, 4)
    click(g, 0)  # vib
    click(g, 1)  # anim
    click(g, 2)  # economy
    click(g, 3)  # manual save
    assert "Salvo e verificado!" in g.textos()
    click(g, 4)
    click(g, 1)  # reset asks
    click(g, 1)  # first confirmation
    assert "Tem certeza absoluta?" in g.textos()
    click(g, 4)  # cancel preserves
    g.fim()
    # A recuperacao escolhe o valido mais novo, independentemente do nome.
    for which in (SAV, BAK):
        bad = dict(files)
        bad[which] = b"incompleto"
        expected = bad[BAK if which == SAV else SAV][12:88]
        h = Fit("katita", bad)
        assert bytes(h.cpu.mem_read(HEAP, len(expected))) == expected
        assert not h.escritas
        h.fim()
    # Nao sobrescreve arquivos danificados ou de versao desconhecida.
    bad = {SAV: b"quebrado", BAK: b"tambem"}
    h = Fit("katita", bad)
    click(h, 0)
    click(h, 2)
    h.avanca(61000)
    h.fim()
    # Relogio e passagem de tempo offline dependem de ativacao explicita.
    h = Fit("katita", rtc=(2026, 12, 14, 12, 0, 0))
    clock_screen(h)
    assert "14/12/2026 12:00" in h.textos()
    h.previa("previa_relogio")
    click(h, 1)  # ativa depois de conferir
    assert "Tempo offline: LIGADO" in h.textos()
    h.fim()
    timed = dict(h.arquivos)
    for rtc, alimento, minutos in (
        ((2026, 12, 14, 14, 0, 0), 70, 120),
        ((2026, 12, 14, 11, 0, 0), 80, 0),
        (None, 80, 0),
        ((2027, 12, 14, 12, 0, 0), 0, 10080),
    ):
        h = Fit("katita", dict(timed), rtc=rtc)
        assert h.cpu.mem_read(HEAP+40, 1)[0] == alimento
        assert struct.unpack("<I", h.cpu.mem_read(HEAP+8, 4))[0] == minutos
        h.fim()
    h = Fit("katita", dict(timed), rtc=(2026, 12, 14, 12, 0, 0))
    click(h, 2)  # quarto
    click(h, 1)  # dormir
    h.fim()
    h = Fit("katita", dict(h.arquivos), rtc=(2026, 12, 14, 13, 0, 0))
    assert h.cpu.mem_read(HEAP+42, 1)[0] == 100
    assert h.cpu.mem_read(HEAP+44, 1)[0] == 1
    h.fim()
    h = Fit("katita")
    clock_screen(h)
    assert "Data/hora indisponivel" in h.textos()
    assert "Ativar" not in h.textos()
    h.fim()
    assert bad == {SAV: b"quebrado", BAK: b"tambem"}
    # Compra, veste e reabre: posse e visual persistem, nao so as moedas.
    h = Fit("katita")
    click(h, 0)  # cozinha
    click(h, 2)  # primeira refeicao: conquista +50
    click(h, 5)
    click(h, 1)  # banho
    click(h, 1)  # primeira higiene: conquista +50
    click(h, 5)
    click(h, 4)  # menu
    click(h, 0)  # armazem
    click(h, 3)  # aba chapeus
    assert "Xerife" in h.textos()
    click(h, 2)  # compra150
    click(h, 4)  # roupas
    click(h, 2)  # veste
    assert h.cpu.mem_read(HEAP+45, 1)[0] == 1
    h.previa("previa_xerife")
    h.fim()
    h = Fit("katita", dict(h.arquivos))
    assert h.cpu.mem_read(HEAP+45, 1)[0] == 1
    assert struct.unpack("<I", h.cpu.mem_read(HEAP, 4))[0] == 50
    # O reset so acontece na segunda confirmacao e grava os dois slots.
    click(h, 4)
    click(h, 4)
    click(h, 4)
    click(h, 1)
    click(h, 1)
    assert h.cpu.mem_read(HEAP+45, 1)[0] == 1
    click(h, 1)
    assert h.cpu.mem_read(HEAP+45, 1)[0] == 0
    assert coin(h.arquivos) == 100
    for registro in h.arquivos.values():
        valid(registro)
        assert struct.unpack_from("<I", registro, 12)[0] == 100
    h.fim()
    # Falhas de abertura e gravacao preservam o outro slot.
    for failure in ("fail_open", "fail_write", "partial"):
        frozen = dict(files)
        h = FaultFit("katita", frozen)
        before = dict(frozen)
        setattr(h, failure, True)
        click(h, 0)
        click(h, 1)
        click(h, 3)
        h.avanca(3100)
        h.fim()
        assert any(frozen.get(p) == b for p, b in before.items())
        setattr(h, failure, False)
        recovered = Fit("katita", frozen)
        recovered.fim()
    # Os tres minijogos iniciam, atualizam, saem sem pagar abandono.
    h = Fit("katita")
    click(h, 3)
    for kind in range(3):
        click(h, 2)
        for _ in range(12):
            if kind == 2:
                h.evento_em(34, 140)
                h.evento_em(94, 140)
            else:
                click(h, 0 if kind == 0 else 1)
            h.avanca(100)
        h.previa("previa_mini"+str(kind))
        click(h, 5)
        if kind < 2:
            click(h, 1)
    h.fim()
    # Fallback de alocacao: composicao compacta ainda funcional.
    h = Fit("katita", limite=10000)
    h.previa("previa_compacta")
    h.fim()
    # Navegacao adversa, cuidados, cancelamentos e fechamento em qualquer tela.
    import random
    rng = random.Random(147)
    current = None
    for episode in range(6):
        h = Fit("katita", current)
        for _ in range(65):
            buttons = [(x+o["w"]//2,y+o["h"]//2)
                       for _, o, x, y in h.visiveis()
                       if o["flags"] & 2 and "cb" in o and y >= 304]
            h.evento_em(*rng.choice(buttons))
            if rng.randrange(4) == 0:
                h.avanca(rng.choice((100, 300, 3100)))
        h.fim()
        current = dict(h.arquivos)
        for data in current.values():
            valid(data)
    # Mostruario das telas, sem inventar capturas de hardware.
    from PIL import Image, ImageDraw, ImageFont
    raiz = Path(__file__).resolve().parents[1]
    telas = ("previa", "previa_cozinha", "previa_banho", "previa_quarto",
             "previa_loja", "previa_roupa", "previa_perfil", "previa_conquistas",
             "previa_ajustes", "previa_mini0", "previa_mini1", "previa_mini2")
    sheet = Image.new("RGB", (4*272, 3*442+36), "#241816")
    draw = ImageDraw.Draw(sheet)
    font = ImageFont.truetype("segoeuib.ttf", 18)
    draw.text((12, 6), "KATITA - previas simuladas (nao capturas da pulseira)", fill="#edbd66", font=font)
    for i, nome in enumerate(telas):
        x, y = (i % 4)*272+8, (i//4)*442+38
        sheet.paste(Image.open(raiz/"jogos"/"katita"/(nome+".png")), (x,y))
        label = nome.replace("previa_", "").replace("previa", "rancho")
        draw.text((x+6,y+407), label, fill="#fff5d6", font=font)
    sheet.save(raiz/"jogos"/"katita"/"telas.png")
    print("Katita: ARM, telas, saves CRC/backup, falhas de flash e 3 minijogos OK")


if __name__ == "__main__":
    main()

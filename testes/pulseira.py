"""Executa o ARM de cada .f3x. Simula apenas a fronteira com o firmware.
As imagens são prévias aproximadas com fonte local, não capturas do relógio.
"""
from pathlib import Path
import re
import struct
import sys
import zlib

from PIL import Image, ImageDraw, ImageFont
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS, UC_HOOK_CODE
from unicorn.arm_const import (UC_ARM_REG_LR, UC_ARM_REG_PC, UC_ARM_REG_R0,
                               UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3, UC_ARM_REG_SP)

RAIZ = Path(__file__).resolve().parents[1]
SDK = RAIZ / "fit3-toolkit" / "src"
sys.path.insert(0, str(SDK / "f3x"))
import f3x

REGS = (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3)
ROOT, HEAP, TIMER, RET = 0x20001000, 0x20008000, 0x20007000, 0x20003000
UI = (SDK / "watch" / "ui.h").read_text(encoding="utf8")
API = {int(addr, 16): name for name, addr in re.findall(r"#define (\w+)\(.*?\)\s+F\((0x\w+),", UI)}
for addr in re.findall(r"F\((0x2c27d5(?:00|0a|14|1e)),", UI):
    API[int(addr, 16)] = "set_pad_all"
API[0x2c0cb8f4] = "rtc_get_time"


def rgb(n):
    return ((n >> 11) * 255 // 31, (n >> 5 & 63) * 255 // 63, (n & 31) * 255 // 31)


class Fit:
    def __init__(self, nome, arquivos=None, base=0x20150000, limite=27000, rtc=None):
        self.nome = nome
        self.limite = limite
        self.arquivos = arquivos if arquivos is not None else {}
        self.cpu = cpu = Uc(UC_ARCH_ARM, UC_MODE_MCLASS | UC_MODE_THUMB)
        cpu.mem_map(0x20000000, 0x10000)
        cpu.mem_map(0x2010b000, 0x1000)
        cpu.mem_map(base, 0x8000)
        cpu.mem_map(0x2c000000, 0x300000)
        cpu.mem_write(0x2010b0e0, struct.pack("<11I", 86, 48, 44, 40, 36, 32, 30, 28, 24, 23, 20))
        dados = f3x.parse((RAIZ / "compilados" / (nome + ".f3x")).read_bytes())
        img = bytearray(dados["image"])
        for off in dados["relocs"]:
            v, = struct.unpack_from("<I", img, off)
            assert 0 <= v - f3x.LINK_BASE < len(img)
            struct.pack_into("<I", img, off, v + base - f3x.LINK_BASE)
        cpu.mem_write(base, bytes(img))
        nome_ptr, icone, criar, self.voltar, self.fechar = struct.unpack_from("<5I", img, dados["app_off"])
        assert not icone and self.string(nome_ptr) == dados["name"]
        assert all(base <= a < base + len(img) and a & 1 for a in (criar, self.voltar, self.fechar))
        self.obj = {ROOT: dict(x=0, y=0, w=256, h=402, flags=0, pai=0)}
        self.tempo, self.vibracoes, self.escritas, self.consumidos = 1000, [], 0, 0
        self.rtc, self.leituras_rtc = rtc, 0
        self.saiu = self.liberou = False
        self.timer = None
        cpu.hook_add(UC_HOOK_CODE, self.api, begin=0x2c000000, end=0x2c2fffff)
        for a in API:
            cpu.mem_write(a, b"\x70\x47")  # bx lr
        assert self.call(criar, ROOT) == HEAP

    def string(self, ptr):
        return bytes(self.cpu.mem_read(ptr, 64)).split(b"\0")[0].decode("ascii")

    def call(self, fn, arg):
        self.cpu.reg_write(UC_ARM_REG_SP, 0x2000ff00)
        self.cpu.reg_write(UC_ARM_REG_LR, RET | 1)
        self.cpu.reg_write(UC_ARM_REG_R0, arg)
        self.cpu.emu_start(fn, RET, count=4000000 if self.nome == "doom" else 2000000)
        assert self.cpu.reg_read(UC_ARM_REG_PC) == RET
        return self.cpu.reg_read(UC_ARM_REG_R0)

    def api(self, cpu, addr, tamanho, dados):
        fn = API[addr]
        a, b, c, d = (cpu.reg_read(r) for r in REGS)
        ret = 0
        if fn == "app_malloc":
            assert a <= (30000 if self.nome in ("doom", "katita") else 1024)
            if a <= self.limite:
                self.tamanho = a
                cpu.mem_write(HEAP, b"\xa5" * (a+16))
                ret = HEAP
        elif fn == "app_free":
            assert a == HEAP and not self.liberou
            assert bytes(cpu.mem_read(a + self.tamanho, 16)) == b"\xa5"*16
            self.liberou = True
        elif fn == "lv_tick_get":
            ret = self.tempo
        elif fn == "rtc_get_time":
            self.leituras_rtc += 1
            raw = [0]*12
            if self.rtc is not None:
                from datetime import datetime, timedelta
                now = datetime(*self.rtc)+timedelta(milliseconds=self.tempo-1000)
                raw[1:8] = (now.second, now.minute, now.hour,
                            now.day, now.month, now.year, now.weekday())
            cpu.mem_write(a, struct.pack("<12i", *raw))
        elif fn == "lv_timer_create":
            self.timer = a
            cpu.mem_write(TIMER + 12, struct.pack("<I", c))
            ret = TIMER
        elif fn == "lv_timer_del":
            assert a == TIMER
            self.timer = None
        elif fn in ("lv_obj_create", "lv_label_create", "lv_img_create"):
            ret = ROOT + 32 * len(self.obj)
            self.obj[ret] = dict(pai=a, flags=32768 | (2 if fn == "lv_obj_create" else 0))
        elif fn == "lv_img_set_src":
            cab, n, ptr, pad = struct.unpack("<4I", cpu.mem_read(b, 16))
            w, h = cab >> 10 & 2047, cab >> 21
            assert cab & 1023 == 9 and not pad and n == 64 + w*h//2
            assert HEAP <= ptr < ptr+n <= HEAP+self.tamanho
            self.obj[a].update(w=w, h=h, imagem=ptr)
        elif fn == "lv_obj_set_size":
            self.obj[a].update(w=b, h=c)
        elif fn == "lv_obj_set_width":
            self.obj[a]["w"] = b
        elif fn == "lv_obj_set_pos":
            self.obj[a].update(x=b, y=c)
        elif fn == "lv_obj_add_event_cb":
            self.obj[a].update(cb=b, evento=c, ud=d)
        elif fn == "lv_obj_add_flag":
            self.obj[a]["flags"] |= b
        elif fn == "lv_obj_clear_flag":
            self.obj[a]["flags"] &= ~b
        elif fn == "lv_label_set_text":
            self.obj[a]["texto"] = self.string(b)
        elif fn.startswith("set_"):
            self.obj[a][fn[4:]] = b
        elif fn == "lv_event_get_target":
            ret = self.alvo
        elif fn == "lv_event_get_code":
            ret = self.evento
        elif fn == "lv_event_get_user_data":
            ret = self.obj[self.alvo]["ud"]
        elif fn == "lv_indev_get_act":
            ret = 1
        elif fn == "lv_indev_get_gesture_dir":
            ret = self.dir
        elif fn == "ui_gesture_consume":
            self.consumidos += 1
        elif fn == "wm_open":
            assert (a, b, c, d) == (3, 0xffffffff, 0, 20)
            self.saiu = True
        elif fn == "motor_once":
            assert b == 1
            self.vibracoes.append(a)
        elif fn == "f_open":
            self.path = self.string(a)
            assert self.path in ("/user/fusao.sav", "/user/velha.sav",
                                 "/user/katita.sav", "/user/katita.bak")
            ret = 5 if self.string(b) == "w" or self.path in self.arquivos else 0xffffffff
            self.pos = 0
        elif fn == "f_read":
            bloco = self.arquivos[self.path][self.pos:self.pos+c]
            if bloco:
                cpu.mem_write(b, bloco)
            ret = len(bloco)
            self.pos += ret
        elif fn == "f_write":
            self.escritas += 1
            self.arquivos[self.path] = bytes(cpu.mem_read(b, c))
            ret = c
        elif fn != "f_close":
            raise AssertionError(fn)
        cpu.reg_write(UC_ARM_REG_R0, ret)

    def visiveis(self):
        coords = {0: (0, 0)}
        for ptr, o in self.obj.items():
            if o["flags"] & 1 or o["pai"] not in coords:
                continue
            x, y = coords[o["pai"]]
            x, y = coords[ptr] = (x + o["x"], y + o["y"])
            assert 0 <= x <= 256 - o["w"] and 0 <= y <= 402 - o.get("h", 0)
            yield ptr, o, x, y

    def textos(self):
        return [o["texto"] for _, o, _, _ in self.visiveis() if "texto" in o]

    def evento_em(self, x, y, dir=0, evento=7):
        for ptr, o, ox, oy in reversed(list(self.visiveis())):
            if o["flags"] & 2 and ox <= x < ox+o["w"] and oy <= y < oy+o["h"]:
                if dir:
                    while o["flags"] & 32768:
                        ptr = o["pai"]
                        o = self.obj[ptr]
                self.alvo, self.dir, self.evento = ptr, dir, 12 if dir else evento
                assert o["evento"] in (0, self.evento)
                self.call(o["cb"], 1)
                self.tempo += 100
                return
        raise AssertionError((x, y))

    def avanca(self, ms):
        self.tempo += ms
        self.call(self.timer, TIMER)

    def fim(self):
        self.call(self.fechar, HEAP)
        assert self.liberou and not self.timer

    def previa(self, arquivo="previa"):
        im = Image.new("RGB", (256, 402))
        d = ImageDraw.Draw(im)
        for _, o, x, y in self.visiveis():
            if "imagem" in o:
                ptr = o["imagem"]
                pal = Image.frombytes("RGBA", (16, 1), bytes(self.cpu.mem_read(ptr, 64)), "raw", "BGRA")
                pixels = bytes(self.cpu.mem_read(ptr+64, o["w"]*o["h"]//2))
                img = Image.frombytes("P", (o["w"], o["h"]), pixels, "raw", "P;4")
                img.putpalette(pal.convert("RGB").tobytes())
                im.paste(img, (x, y))
            if "bg_color" in o and o.get("bg_opa", 255):
                d.rounded_rectangle((x, y, x+o["w"]-1, y+o["h"]-1),
                                    min(o.get("radius", 0), o["h"]//2), fill=rgb(o["bg_color"]))
            if o.get("texto"):
                fonte = ImageFont.truetype("segoeuib.ttf", o["text_font"])
                t = o["texto"]
                assert fonte.getlength(t) <= o["w"], t
                d.text((x+o["w"]/2, y+o["text_font"]*0.83), t, font=fonte,
                       fill=rgb(o["text_color"]), anchor="ms")
        im.save(RAIZ / "jogos" / self.nome / (arquivo + ".png"))


def fusao():
    nome, path = "2048", "/user/fusao.sav"

    def abrir(casas):
        p = bytes(casas) + struct.pack("<II", 0, 0)
        return Fit(nome, {path: p + struct.pack("<I", zlib.crc32(p, 0x46555331))})

    f = Fit(nome)
    assert sum(t in ("2", "4") for t in f.textos()) == 2
    f.avanca(3100)
    assert f.escritas == 1
    f.fim()
    for dir, alvo in [(1, 0), (2, 3), (4, 0), (8, 12)]:
        f = abrir([1, 1, 0, 0, 1] + [0]*11)
        f.evento_em(34, 112, dir)
        assert f.consumidos == 1 and not f.saiu
        assert f.vibracoes == [1] and not f.escritas
        f.avanca(3200)
        salvo = f.arquivos[path]
        assert salvo[alvo] == 2 and struct.unpack_from("<II", salvo, 16) == (4, 4)
        f.fim()
    f = Fit(nome, f.arquivos, 0x20168000)
    assert f.textos()[2:4] == ["4", "4"]
    for dir in [4, 1, 8, 2, 8, 1] * 7:
        f.evento_em(122, 164, dir)
    f.previa()
    assert f.call(f.voltar, HEAP) == 1
    f.evento_em(60, 360)
    assert "Sim" in f.textos()
    f.avanca(3000)
    assert "Novo" in f.textos()
    f.evento_em(60, 360)
    f.evento_em(60, 360)
    assert f.textos()[2] == "0" and int(f.textos()[3]) >= 4
    f.evento_em(178, 362)
    assert f.saiu
    f.fim()
    for ruim in (b"parcial", b"\xff"*28):
        f = Fit(nome, {path: ruim})
        assert f.textos()[2:4] == ["0", "0"]
        f.fim()
    f = abrir([10, 10] + [0]*14)
    f.evento_em(70, 120, 4)
    f.avanca(3100)
    assert not f.escritas and not f.vibracoes
    f.evento_em(70, 120, 1)
    assert f.textos()[2:4] == ["2048", "2048"] and "2048! Voce venceu" in f.textos()
    f.fim()
    f = Fit(nome, f.arquivos)
    assert "2048! Voce venceu" in f.textos()
    f.evento_em(60, 360)
    assert f.textos()[2:4] == ["0", "2048"]
    f.fim()
    f = abrir([1, 2, 1, 2, 2, 1, 2, 1] * 2)
    assert "Sem jogadas" in f.textos()
    f.evento_em(60, 360)
    assert "Deslize para juntar" in f.textos()
    f.fim()
    print("Fusao: gestos, pontos, vibracao, recorde, salvamento e saida OK")


def velha():
    f = Fit("jogo_velha")
    f.evento_em(60, 360)
    f.previa("modos")
    assert f.call(f.voltar, HEAP) == 1
    for nivel in (1, 2, 3, 0):
        f.evento_em(60, 360)
        f.evento_em(128, 110 + nivel * 60)
        f.evento_em(40, 115)
        f.evento_em(40, 115)
        assert f.textos().count("X") == 1
        if nivel:
            f.evento_em(120, 115)
            assert "O" not in f.textos()
            f.avanca(500)
            assert f.textos().count("O") == 1
    for i in (4, 1, 8, 2):
        f.evento_em(40 + i % 3 * 82, 115 + i // 3 * 82)
    assert "X venceu!" in f.textos() and "X 1" in f.textos() and f.vibracoes[-1] == 4
    assert len({o["bg_color"] for _, o, _, y in f.visiveis() if y == 83}) == 1
    assert len({o["bg_color"] for _, o, _, y in f.visiveis() if y in (83, 165)}) == 2
    f.previa()
    f.evento_em(180, 360)
    for i in (0, 1, 2, 4, 3, 5, 7, 6, 8):
        f.evento_em(40 + i % 3 * 82, 115 + i // 3 * 82)
    assert "Empate" in f.textos() and "= 1" in f.textos()
    assert f.call(f.voltar, HEAP) == 0
    f.fim()
    f = Fit("jogo_velha", f.arquivos, 0x20168000)
    assert "X 1" in f.textos() and "= 1" in f.textos()
    f.fim()
    print("Velha: modos, CPU, toque, vitoria, linha, revanche, empate e placares OK")


def inferno():
    assert (RAIZ / "compilados/doom.f3x").stat().st_size < 32000

    def quadro(f):
        tela = next(o for o in f.obj.values() if "imagem" in o)
        w, h = tela["w"], tela["h"]
        dados = bytes(f.cpu.mem_read(tela["imagem"] + 64, w*h//2))
        return Image.frombytes("P", (w, h), dados, "raw", "P;4")

    f = Fit("doom")
    print(f"Inferno: {f.tamanho} bytes de heap do jogo, fora LVGL e codigo")
    assert "HP 100" in f.textos()
    inicio = quadro(f)
    assert inicio.size == (256, 192) and len(inicio.getcolors()) >= 8
    for _ in range(50):
        f.avanca(65)
    assert quadro(f).tobytes() == inicio.tobytes() and "HP 100" in f.textos()
    f.previa()

    def press(k, evento):
        f.evento_em(45 + 83*(k % 3), 290 + 61*(k // 3), evento=evento)

    def toque(k, n=1):
        for _ in range(n):
            for ev in (1, 7, 8):
                press(k, ev)

    def segurar(k, passos):
        press(k, 1)
        for _ in range(passos+1):
            f.avanca(65)
        press(k, 7)
        press(k, 8)
        f.avanca(65)

    esq, frente, direita, mapa, re, pulso = range(6)
    segurar(pulso, 7)
    assert f.vibracoes == [1]
    assert quadro(f).tobytes() != inicio.tobytes()
    toque(mapa)
    f.avanca(65)
    assert "Voltar" in f.textos()
    f.previa("mapa")
    pausado = quadro(f).tobytes()
    segurar(direita, 16)
    assert quadro(f).tobytes() == pausado
    assert f.call(f.voltar, HEAP) == 1
    # A porta bloqueia a passagem quando ainda nao ha chave.
    segurar(frente, 44)
    assert "Falta a chave" in f.textos()
    segurar(re, 44)
    # Reinicio limpo e caminho real ate a saida, apenas pelos controles.
    f.fim()
    f = Fit("doom", base=0x20168000, limite=7500)
    compacto = quadro(f)
    assert compacto.size == (128, 96)
    assert compacto.resize(inicio.size, Image.Resampling.NEAREST).tobytes() == inicio.tobytes()
    segurar(pulso, 7)
    segurar(direita, 19)  # solte um pouco depois do quarto de volta
    segurar(frente, 28)
    segurar(esq, 16)
    segurar(frente, 8)
    assert "Chave adquirida" in f.textos()
    segurar(re, 8)
    segurar(esq, 16)
    segurar(frente, 28)
    segurar(direita, 16)
    segurar(frente, 44)
    assert "Porta aberta" in f.textos()
    segurar(direita, 16)
    segurar(frente, 8)
    segurar(esq, 16)
    segurar(frente, 4)
    assert "Fuga concluida!" in f.textos()
    toque(pulso)
    f.avanca(65)
    assert "Segure PULSO" in f.textos() and "HP 100" in f.textos()
    segurar(frente, 12)
    for _ in range(340):
        f.avanca(65)
        if "Novo" in f.textos():
            break
    assert "Voce caiu!" in f.textos()
    assert not f.call(f.voltar, HEAP)
    f.fim()
    print("Inferno: dois tamanhos, combate, mapa, porta, chave, vitoria, reinicio e derrota OK")


if __name__ == "__main__":
    fusao()
    velha()
    inferno()

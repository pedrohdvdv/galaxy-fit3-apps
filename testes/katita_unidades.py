"""Testes de regras puras no processador alvo, sem firmware Samsung."""
from pathlib import Path
from subprocess import check_call, check_output
from tempfile import TemporaryDirectory
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS
from unicorn.arm_const import UC_ARM_REG_LR, UC_ARM_REG_PC, UC_ARM_REG_R0, UC_ARM_REG_SP

RAIZ = Path(__file__).resolve().parents[1]
TEMP = Path.home()/"AppData"/"Local"/"Temp"/"opencode"


def executar(nome):
    with TemporaryDirectory(prefix="katita_", dir=TEMP) as pasta:
        elf = Path(pasta)/"teste.elf"
        binario = elf.with_suffix(".bin")
        check_call(["arm-none-eabi-gcc", "-mcpu=cortex-m4", "-mthumb",
                    "-mfloat-abi=soft", "-ffreestanding", "-nostdlib", "-fno-builtin",
                    "-Wall", "-Wextra", "-Werror", "-Os",
                    "-Wl,-Ttext=0x10000,-e,testar", str(RAIZ/"testes"/nome),
                    "-o", str(elf)])
        check_call(["arm-none-eabi-objcopy", "-O", "binary", str(elf), str(binario)])
        simbolos = check_output(["arm-none-eabi-nm", str(elf)], text=True)
        inicio = next(int(l.split()[0], 16) for l in simbolos.splitlines()
                      if l.endswith(" T testar"))
        cpu = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
        cpu.mem_map(0x10000, 0x10000)
        cpu.mem_write(0x10000, binario.read_bytes())
        cpu.reg_write(UC_ARM_REG_SP, 0x20000)
        cpu.reg_write(UC_ARM_REG_LR, 0x1f001)
        cpu.emu_start(inicio | 1, 0x1f000, timeout=30000000)
        assert cpu.reg_read(UC_ARM_REG_PC) == 0x1f000, nome+": tempo excedido"
        erro = cpu.reg_read(UC_ARM_REG_R0)
        assert not erro, f"{nome}: falhou na linha {erro}"
        print(nome+": ARM OK")


if __name__ == "__main__":
    executar("katita_regras.c")
    executar("katita_mini.c")
    executar("katita_save.c")
    executar("katita_rtc.c")
    executar("katita_cena.c")

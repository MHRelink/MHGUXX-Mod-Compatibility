"""Exercise the release ARM bridge in memory. Requires Unicorn 2.x and the build tools."""

import argparse
import struct
import sys
import tempfile
import unittest
from pathlib import Path
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm_const import (
    UC_ARM_REG_LR,
    UC_ARM_REG_PC,
    UC_ARM_REG_SP,
    UC_ARM_REG_R0,
    UC_ARM_REG_R1,
    UC_ARM_REG_R2,
    UC_ARM_REG_R3,
)

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from build import controllers, toolchain

BASE = 0x1810000
GU = 0x2090000
REG = 0x3900000
STOP = REG + 0x8000
REGS = (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3)
SERVICES = (b"mhgu::StyleRegistryV4", b"mhgu::WeaponRegistryV9", b"mhgu::HunterHitV1")
MAGIC = (0x34475253, 0x394E5057, 0x31544948)
TABLE = REG + 0x600
FN = [REG + 0x1000 + 64 * i for i in range(7)]
STYLES = (*range(10, 18),)


class HitBridge(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with tempfile.TemporaryDirectory() as temp:
            raw, offsets = controllers.bridge(Path(temp))
        cls.raw = bytes(raw)
        cls.labels = {k: BASE + v for k, v in offsets.items()}

    def put(self, addr, *values):
        self.uc.mem_write(addr, struct.pack("<%dI" % len(values), *values))

    def words(self, addr, size):
        return struct.unpack("<%dI" % size, self.uc.mem_read(addr, size * 4))

    def setUp(self):
        cpu = self.uc = Uc(UC_ARCH_ARM, UC_MODE_ARM)
        cpu.mem_map(BASE, 0x10000)
        cpu.mem_write(BASE, self.raw)
        cpu.mem_map(REG, 0x10000)
        for addr in (GU + 0x7CBDB4, GU + 0x7AEF68):
            cpu.mem_map(addr & ~4095, 4096)
        self.events = []
        self.user = {}
        self.put(TABLE, *FN)
        for index, key in enumerate(MAGIC):
            self.put(REG + index * 64 + 32, key, TABLE)
        self.put(FN[1], 0xE5D23017)
        cpu.hook_add(UC_HOOK_CODE, self.stub)

    def stub(self, cpu, pc, size, ctx):
        if BASE <= pc < BASE + len(self.raw):
            return
        args = [cpu.reg_read(r) for r in REGS]
        if pc == GU + 0x7CBDB4:
            name = bytes(cpu.mem_read(args[0], 48)).split(b"\0", 1)[0]
            result = SERVICES.index(name) + 1
        elif pc == GU + 0x7AEF68:
            result = REG + 64 * (args[0] - 1)
        elif pc in self.user:
            result = self.user[pc](*args)
        elif pc == FN[0]:
            self.events.append((args[0], self.words(args[1], 21)))
            result = 1
        elif pc in FN[1:4]:
            index = FN.index(pc)
            n = 3 if index == 2 else 2
            args[n] = bytes(cpu.mem_read(args[n], 24))
            self.events.append((index, args))
            result = 0xF00000 + index
        else:
            self.fail(f"unexpected jump to {pc:#x}")
        cpu.reg_write(UC_ARM_REG_R0, result)
        cpu.reg_write(UC_ARM_REG_PC, cpu.reg_read(UC_ARM_REG_LR))

    def call(self, addr, *args):
        for reg, value in zip(REGS, args):
            self.uc.reg_write(reg, value)
        self.uc.reg_write(UC_ARM_REG_SP, REG + 0xFF00)
        self.uc.reg_write(UC_ARM_REG_LR, STOP)
        self.uc.emu_start(addr, STOP, count=20000)
        self.assertEqual(self.uc.reg_read(UC_ARM_REG_PC), STOP)
        return self.uc.reg_read(UC_ARM_REG_R0)

    def prepare(self, code=0xE5D23017):
        self.put(FN[1], code)
        result = self.call(self.labels["gu_prepare"], GU, 0)
        self.assertTrue(BASE < result < BASE + len(self.raw), hex(result))
        return self.words(self.labels["gu_hit"], 7)

    def test_typed_callbacks(self):
        entry = self.prepare()[0]
        self.assertEqual(self.call(entry, 0, REG + 0x400), 0)
        self.assertFalse(self.events)
        for index, sid in enumerate(STYLES):
            args = list(range(21))
            args[7] = REG + 0x3000 + 8 * index
            args[9] = args[7] + 4
            self.put(REG + 0x400, *args)
            self.assertEqual(self.call(entry, sid, REG + 0x400), 1)

            def target(out, actor, spawn, _, n=index):
                self.assertEqual((actor, spawn), (0x102, 0x204))
                self.put(out, 2, 0x80 + n)
                return 0

            def weight(kind, action, dmg, _, n=index):
                self.assertEqual((kind, action, dmg), (0, n + 0x40, 0x32))
                return 0x1264 + n

            self.user[args[7]] = target
            self.user[args[9]] = weight
        for i, (sid, hooks) in enumerate(self.events):
            self.assertEqual(sid, STYLES[i])
            self.assertTrue(all(hooks[k] == k for k in range(21) if k not in (7, 9)))
            self.assertEqual(self.call(hooks[7], 0x102, 0x204), 0x8002 + i * 256)
            self.assertEqual(self.call(hooks[9], (0x40 + i) * 256, 0x32), 0x1264 + i)
        self.assertEqual(self.words(TABLE, 7), tuple(FN))
        self.put(REG + 0x400, *([0] * 21))
        self.assertEqual(self.call(entry, STYLES[0], REG + 0x400), 1)
        self.assertFalse(any(self.events[-1][1]))

    def test_full_width_unchanged(self):
        self.assertEqual(self.prepare(0xE5D2102B), tuple(FN))

    def test_reject_unrecognized_and_empty_service(self):
        self.put(FN[1], 0xE5D23024)
        self.assertEqual(self.call(self.labels["gu_prepare"], GU, 0), 16)
        self.put(TABLE + 20, 0)
        self.assertEqual(self.call(self.labels["gu_prepare"], GU, 0), 15)
        self.put(REG + 128 + 32, 0)
        self.assertEqual(self.call(self.labels["gu_prepare"], GU, 0), 14)

    def test_hit_policy(self):
        entries = self.prepare()
        self.assertEqual(entries[4:], tuple(FN[4:]))
        for mask in range(16):
            bits = [(mask >> i) & 1 for i in range(4)]
            for callback in (0, 0xF1234480):
                # Deliberately make old +16 contain the first-hit crash address.
                source = bytearray([0x9D] * 44)
                struct.pack_into("<I", source, 0, 2)
                for off, active, value in zip([4, 12, 20, 28], bits, [0x3912, 0x70808, 0x66, 1]):
                    struct.pack_into("<II", source, off, active, value)
                struct.pack_into("<IHBB", source, 36, callback, 0xD240, 253, 1)
                self.uc.mem_write(REG + 0x300, bytes(source))
                a, b, c, d = bits
                expected = (2, a, 0x12 * a, 0x39 * a, b, 8 * b, c, 0x66 * c, d, d, callback, 0xD240, 253, 1)
                for k in (1, 2, 3):
                    args = [0x100, 0x200, 0x300, 0x400]
                    pos = 3 if k == 2 else 2
                    args[pos] = REG + 0x300
                    self.assertEqual(self.call(entries[k], *args), 0xF00000 + k)
                    route, got = self.events.pop()
                    self.assertEqual(k, route)
                    self.assertEqual(got[:pos], args[:pos])
                    if k == 3:
                        self.assertEqual(got[3], args[3])
                    self.assertEqual(struct.unpack("<I9B3xIHBB", got[pos]), expected)
                    self.assertEqual(self.uc.mem_read(REG + 0x300, 44), source)
        self.assertEqual(self.words(TABLE, 7), tuple(FN))


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("--llvm-bin", type=Path)
    toolchain(p.parse_args().llvm_bin)
    unittest.main(argv=[sys.argv[0]], verbosity=2)

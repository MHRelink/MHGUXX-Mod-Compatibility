"""Re-link only the eight retained controllers from the pinned local 2.0.0 player ZIP.

The old WASM is data, never executed. Its ARM section is already stripped, so
this input has a separate verification report and is never treated as an NRO.
"""
import csv
from hashlib import sha256
from io import BytesIO
import json
from struct import unpack_from
from zipfile import ZipFile

from .controllers import GAME, STYLES, require, store, word
from .inputs import NX, manifest
from .source_check import timeline, write_tracks

ZIP_SHA = "3dbb5768a4fbced4b36b6d73233d9ccecc215520186bc773f9219ba001868039"
WASM_SHA = "db82a35cec28da6d8e6092fd4e3b7544560c102590509eb99f63cfec32f5dd09"
PREFIX = "runtime_mods/frontier-five/"
# Only valid for WASM_SHA. Array offsets are in the file. Segment offsets and
# service addresses are relative to the start of its original guest image.
IMAGE = 0x109A1
SERVICES = {0: "gu_base", 16: "gu_level", 24: "gu_none", 44: "gu_log", 208: "gu_route", 0x36C0: "gu_hit"}
# Index in setups, start, length, code size, descriptor relative to start,
# local relocation count and segment digest from the 2.0.0 build audit.
SEGMENTS = {
    "dual_blades_extreme": (
        1, 223104, 217088, 139264, 206032, 120, "5ff781c4e42adf1f77dbf0acb38f9b6c066b6c442e61bd1e902cb0b946812b83",
    ),
    "great_sword_extreme": (
        2, 440192, 192512, 126976, 184384, 108, "214c6c24b5194f7e1491b3eb4043e36a07315d0a6fe9aaa2262def8348baa8ed",
    ),
    "gunlance_extreme": (
        3, 632704, 253952, 176128, 244356, 155, "43a7d7daec5ea51fb5e0d264554f50935aaa29c01f32d1d8fb3f4f6fca0381d5",
    ),
    "long_sword_extreme": (
        11, 1824640, 253952, 180224, 242304, 144, "62bf60b3c97f4ec7792323c9a5f1860cde5baf621eee48c924edb55f311002cf",
    ),
    "magnet_spike": (
        12, 2078592, 794624, 364544, 780656, 233, "f98ee77b36cdf138ce5dead91e1fd486c6dca2c9b6dfc0e91701e8b6f5898ea1",
    ),
    "switch_axe_extreme": (
        13, 2873216, 389120, 172032, 382584, 128, "65a43fa254277b6f8e0d3b1b2d4ff776a249b85cc2262c9dbd0a7c609e8085cc",
    ),
    "sword_shield_extreme": (
        14, 3262336, 163840, 106496, 155824, 110, "70223db30a0cbd1d490a18c93041b9b0309713175a2a1c78cd37daecdecd12fd",
    ),
    "tonfa": (
        15, 3426176, 602112, 208896, 588672, 176, "2ea7c6e9631fdcdb19f3f7cfc2e6c380b8b02743493151614cce7ed67fd37760",
    ),
}


def stage(path, mod):
    raw = path.read_bytes()
    require(sha256(raw).hexdigest() == ZIP_SHA, "Expected the pinned 2.0.0 player ZIP")
    with ZipFile(BytesIO(raw)) as archive:
        wasm = archive.read(PREFIX + "mod.wasm")
        require(sha256(wasm).hexdigest() == WASM_SHA, "Unexpected 2.0.0 WASM")
        for rel, size, digest in manifest()["newtype"].values():
            if rel.startswith("plugins/"):
                continue
            data = archive.read(PREFIX + NX.as_posix() + "/" + rel)
            require(len(data) == size and sha256(data).hexdigest() == digest, rel)
            dest = mod / NX / rel
            dest.parent.mkdir(parents=True, exist_ok=True)
            with dest.open("xb") as f:
                f.write(data)
    return {name: Segment(wasm, name) for name in sorted(STYLES)}


class Segment:
    def __init__(self, wasm, name):
        index, start, length, code, descriptor, local, digest = SEGMENTS[name]
        self.name, self.start, self.code, self.descriptor = name, start, code, descriptor
        self.raw = wasm[IMAGE + start : IMAGE + start + length]
        require(sha256(self.raw).hexdigest() == digest, (name, "2.0.0 segment"))
        self.bind = word(wasm, 0x9557 + 4 * index) - start
        require(128 <= self.bind < code and not self.bind % 4, (name, "initializer"))
        require(unpack_from("<II", self.raw, descriptor) == STYLES[name], (name, "style/weapon"))
        require(self.raw[descriptor + 17] == 3, (name, "slots"))

        def positions(at, count):
            result = [p - start for p in unpack_from(f"<{count}I", wasm, at) if start <= p < start + length]
            require(all(code <= p <= length - 4 and p % 4 == 0 for p in result), (name, "relocation"))
            return result

        internal = positions(0x6FC7, 2353)
        self.game = positions(0x9497, 48)
        require(len(set(internal + self.game)) == len(internal + self.game), (name, "overlap"))
        require(sorted(word(self.raw, p) for p in self.game) == sorted(GAME.values()), (name, "GU calls"))
        self.local, self.services = [], {}
        for p in internal:
            value = word(self.raw, p)
            if start <= value < start + length:
                self.local.append(p)
            else:
                require(value in SERVICES, (name, "unknown bridge entry"))
                self.services[p] = SERVICES[value]
        expected = set(SERVICES.values())
        if STYLES[name][0] in (16, 17):
            expected.remove("gu_none")
        require(len(self.local) == local and sorted(self.services.values()) == sorted(expected),
                (name, "reference counts"))

    def link(self, offset, symbols, fixups, game):
        data = bytearray(self.raw)
        for p in self.local:
            store(data, p, word(data, p) - self.start + offset)
        for p, symbol in self.services.items():
            store(data, p, symbols[symbol])
        fixups.extend(offset + p for p in self.local)
        fixups.extend(offset + p for p in self.services)
        game.extend(offset + p for p in self.game)
        return data, self.bind, self.descriptor, self.code

    def verify(self, actual, offset, symbols):
        # Undo exactly the allowed changes in the final WASM. This checks all
        # code, sound tracks, GU offsets and every remaining byte as well.
        data = bytearray(actual)
        for p in self.local:
            value = word(data, p)
            require(offset <= value < offset + len(data), (self.name, "local pointer"))
            store(data, p, value - offset + self.start)
        for p, symbol in self.services.items():
            require(word(data, p) == symbols[symbol], (self.name, symbol))
            store(data, p, word(self.raw, p))
        require(data == self.raw, (self.name, "segment changed"))
        sid = STYLES[self.name][0]
        sounds = sum(1 for _ in timeline(actual, sid))
        return (sid, self.name, len(data), len(self.local), len(self.services), len(self.game),
                sounds, sha256(self.raw).hexdigest(), sha256(actual).hexdigest())


def check(segments, work, wasm, symbols):
    image = (work / "guest.bin").read_bytes()
    raw = wasm.read_bytes()
    require(raw.count(image) == 1, "Expected exactly one final guest image")
    origin = raw.index(image)
    entries = json.loads((work / "controllers.json").read_bytes())
    require([r["controller"] for r in entries] == sorted(STYLES), "controller order")
    pos = entries[0]["offset"]
    report = []
    for entry in entries:
        segment = segments[entry["controller"]]
        require(entry["offset"] == pos and entry["length"] == len(segment.raw), segment.name)
        part = raw[origin + pos : origin + pos + entry["length"]]
        report.append(segment.verify(part, pos, symbols))
        pos += entry["length"]
    require(pos == len(image), "Unexpected data after retained controllers")
    return sorted(report)


def write_reports(segments, report, directory):
    with (directory / "控制器重链接核验.csv").open("x", newline="", encoding="utf-8-sig") as f:
        out = csv.writer(f)
        out.writerow("风格ID 控制器 段字节数 内部重定位 服务桥及缓存重定位 GU重定位 声音事件数 2.0.0段SHA256 新段SHA256".split())
        out.writerows(report)
    write_tracks(report, directory, lambda name: segments[name].raw)

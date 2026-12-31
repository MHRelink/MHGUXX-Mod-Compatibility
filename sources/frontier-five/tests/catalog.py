"""Build a read-only in-quest check using the exact local equipment manifests."""

from pathlib import Path
import json, subprocess, tempfile
from build import toolchain
from tools.controllers import tool, require

HERE = Path(__file__).resolve().parent
LUA = r"""
do
    local verified=false
    assert(rm.event('host.frame',8,function()
        if verified or hero==0 then return end
        verified=true
        local body="%s"
        local ptr=assert(rm.guest_alloc(#body))
        assert(rm.guest_write_bytes(ptr,body))
        local status=assert(rm.guest_exec(ptr,base,%d,%d,%d))
        assert(rm.guest_free(ptr))
        log('catalog result=%%08x style=%d levels=%d equipment=%d upgrade=%d',status)
    end))
end
"""


def fixture(mod, w, sid, llvm=None, equipment=0, upgrade=0):
    toolchain(llvm)
    rows = []
    total = 0

    def values(x):
        return "{" + ",".join(map(str, x)) + "}"

    for f in sorted((mod / "romfs/nativeNX/table/equipment/weapon").glob("*/*.json")):
        manifest = json.loads(f.read_bytes())
        for item in manifest["equipments"]:
            levels = []
            for lv in item["levels"]:
                levels.append(
                    values(
                        [
                            lv["attack"],
                            0,
                            0,
                            lv.get("defense", 0),
                            lv.get("affinity", 0),
                            lv["slots"],
                            lv["sharpness_type"],
                            lv["sharpness_level"],
                        ]
                    )
                )
            require(len(manifest["archive"]) < 48 and len(item["model"]) < 64, "Long model name")
            if equipment == item["id"]:
                require(0 <= upgrade < len(levels), "Invalid upgrade index")
            rows.append(
                values(
                    [
                        item["id"],
                        manifest["weapon"],
                        item["rarity"],
                        item["price"],
                        len(levels),
                        values(levels),
                        json.dumps(manifest["archive"]),
                        json.dumps(item["model"]),
                    ]
                )
            )
            total += len(levels)
    require((len(rows), total) == (10, 42), "Equipment count / level count")
    with tempfile.TemporaryDirectory() as temp:
        d = Path(temp)
        (d / "expected.h").write_text("static const Item items[]=" + values(rows) + ";\n", encoding="ascii")
        (d / "probe.ld").write_text(
            """ENTRY(check)
SECTIONS {
    . = 0;
    .text : { *(.text.check) *(.text*) *(.rodata*) }
    /DISCARD/ : { *(.ARM.exidx* .comment* .note*) }
}
""",
            encoding="ascii",
        )
        subprocess.run(
            [
                tool("clang"),
                "--target=arm-none-eabi",
                "-march=armv7-a",
                "-marm",
                "-mfpu=vfpv3",
                "-mfloat-abi=softfp",
                "-std=c17",
                "-Os",
                "-fpie",
                "-ffreestanding",
                "-fno-stack-protector",
                "-Wall",
                "-Wextra",
                "-Werror",
                "-I.",
                "-c",
                HERE / "catalog.c",
                "-o",
                "probe.o",
            ],
            cwd=d,
            check=True,
        )
        subprocess.run(
            [tool("ld"), "-T", "probe.ld", "-static", "--no-undefined", "probe.o", "-o", "probe.elf"],
            cwd=d,
            check=True,
        )
        subprocess.run([tool("objcopy"), "-O", "binary", "probe.elf", "probe.bin"], cwd=d, check=True)
        body = (d / "probe.bin").read_bytes()
    require(0 < len(body) < 8192, "Unexpected catalog helper size")
    return (
        LUA
        % (
            "".join("\\x%02x" % x for x in body),
            w | (0x10000 if w >= 16 else 0),
            sid,
            equipment | (upgrade << 16),
            sid,
            total,
            equipment,
            upgrade,
        )
    ).encode()

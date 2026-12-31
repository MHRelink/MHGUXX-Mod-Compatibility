"""Rebuild the local GU 1.4.0 Runtime Mod and verify both package formats."""

import argparse, json, os, shutil, subprocess, sys, tempfile
from datetime import datetime
from pathlib import Path
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

if not __debug__:
    sys.exit("请关闭 Python 的 -O 或 PYTHONOPTIMIZE，所有复编校验都必须运行。")
sys.dont_write_bytecode = True
from tools import audit, controllers, inputs, linked, retained, source_check
from tools.controllers import ROOT, require, tool

VERSION = "2.0.1"
NAME = "frontier-five"
TITLE = "边境极之型（11 风格）"
PLAYER = f"{TITLE}_单WASM_{VERSION}"
SOURCE = f"{TITLE}_源码_{VERSION}"
SDK = ROOT / "tools/relink"
DIST = TITLE + "_" + VERSION


def files(root):
    return {p.relative_to(root).as_posix(): p for p in sorted(root.rglob("*")) if p.is_file()}


def fixed_zip(out, table):
    with ZipFile(out, "x") as z:
        for name, p in sorted(table.items()):
            require(not p.is_symlink() and p.is_file(), p)
            zi = ZipInfo(name, (2026, 12, 30, 0, 0, 0))
            zi.create_system = 3
            zi.external_attr = 0o644 << 16
            zi.compress_type = ZIP_DEFLATED
            z.writestr(zi, p.read_bytes())
    check_zip(out, table)


def check_zip(path, table, extras=()):
    with ZipFile(path) as z:
        require(
            len(z.namelist()) == len(table) + len(extras) and set(z.namelist()) == set(table) | set(extras),
            path,
        )
        for name, p in table.items():
            require(z.read(name) == p.read_bytes(), name)


def source_files():
    items = {
        k: ROOT / k
        for k in ["mod.ini", "main.c", "build.py", "source.json", "sources.json", "footprint.json",
                  "hooks.csv", "README.md", "REBUILD.md", "验证记录.md"]
    }
    for directory in ["trio", "guest", "tools", "tests", "docs"]:
        for name, p in files(ROOT / directory).items():
            if "__pycache__" in p.parts:
                continue
            require(
                p.suffix
                in {".py", ".c", ".s", ".ld", ".h", ".json", ".txt", ".md", ".lua", ".csv", ".js"}
                or p.name == "LICENSE",
                p,
            )
            items[directory + "/" + name] = p
    return {"frontier-five/" + k: v for k, v in items.items()}


def toolchain(folder):
    controllers.TOOLS["wasm"] = "wasm-ld"
    if folder is None and os.name == "nt" and not shutil.which("wasm-ld"):
        candidates = [
            Path(os.environ[key]) for key in ("ANDROID_NDK_HOME", "ANDROID_NDK_ROOT") if os.environ.get(key)
        ]
        for ndk in candidates:
            probe = ndk / "toolchains/llvm/prebuilt/windows-x86_64/bin"
            if probe.is_dir():
                folder = probe
                break
    for key, program in controllers.TOOLS.items():
        if folder:
            path = folder.resolve() / (program + (".exe" if os.name == "nt" else ""))
            require(path.is_file(), path)
            os.environ["RM_" + key.upper()] = str(path)
        require(shutil.which(tool(key)), f"找不到 {program}，请指定 --llvm-bin")
    print(subprocess.check_output([tool("clang"), "--version"], text=True).splitlines()[0], flush=True)


def compile_mod(work, mod, segments=None):
    bridge = controllers.build(work / "plugins", work, segments=segments)
    retained.emit(work, mod)
    shutil.copyfile(ROOT / "mod.ini", mod / "mod.ini")
    objects = []

    def clang(name, *flags):
        obj = Path(name).stem + "-" + Path(name).parent.name + ".o"
        subprocess.run(
            [tool("clang"), "--target=wasm32", *flags, "-c", ROOT / name, "-o", obj], cwd=work, check=True
        )
        objects.append(obj)

    for name in ["main.c", "trio/main.c", "trio/fx.c"]:
        clang(
            name,
            "-Os",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-nostdlib",
            "-ffreestanding",
            "-I" + str(SDK / "wasm"),
            "-I.",
        )
    clang("guest/image.s")
    subprocess.run(
        [
            tool("wasm"),
            "--no-entry",
            "--strip-all",
            "--allow-undefined",
            "--export-memory",
            *objects,
            "-o",
            mod / "mod.wasm",
        ],
        cwd=work,
        check=True,
    )
    if segments is None:
        comparison = source_check.check(work / "plugins", work / "controllers.json", mod / "mod.wasm", bridge)
    else:
        comparison = linked.check(segments, work, mod / "mod.wasm", bridge)
    return audit.inventory(mod), comparison


def official(name, *args):
    subprocess.run([sys.executable, "-B", "-X", "utf8", SDK / ("rmod_" + name + ".py"), *args], check=True)


def build(packs, out, llvm=None, package=True, *, from_release=None):
    require((packs is None) != (from_release is None), "Choose one source of controllers")
    toolchain(llvm)
    require(__debug__, "请关闭 Python 优化选项")
    out = out.resolve()
    for source in ("assets", "guest", "trio", "tests", "docs", "tools"):
        require(not out.is_relative_to(ROOT / source), f"输出目录不能写入源码输入 {source}")
    require(not out.exists(), f"输出目录已存在，请使用新目录 {out}")
    out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=out.parent, prefix="fz19_") as tmp:
        work = Path(tmp)
        result = work / "result"
        mod = result / "runtime_mods" / NAME
        release = result / DIST
        guides = release / "原包说明"
        segments = None
        if from_release is None:
            inputs.stage(packs.resolve(strict=True), work, mod, guides)
        else:
            segments = linked.stage(from_release, mod)
        report, comparison = compile_mod(work, mod, segments)
        official("check", mod)
        audit_dir = result / "audit"
        audit_dir.mkdir()
        if segments is None:
            source_check.write_reports(work / "plugins", comparison, audit_dir)
        else:
            linked.write_reports(segments, comparison, audit_dir)
        (audit_dir / "inventory.json").write_bytes(
            (json.dumps(report, ensure_ascii=False, indent=2) + "\n").encode()
        )
        for name in ("controllers.json", "content.json"):
            shutil.copyfile(work / name, audit_dir / name)
        print("WASM SHA256", report["files"]["mod.wasm"], flush=True)
        if package:
            release.mkdir(parents=True, exist_ok=True)
            player = release / (PLAYER + ".zip")
            rmod = release / (PLAYER + ".rmod")
            table = files(mod)
            fixed_zip(player, {"runtime_mods/" + NAME + "/" + k: p for k, p in table.items()})
            official("pack", "pack", mod, "-o", rmod)
            official("pack", "verify", rmod)
            check_zip(rmod, table, ("rmod.pack.json",))
            for doc in ("README.md", "REBUILD.md", "验证记录.md"):
                shutil.copyfile(ROOT / doc, release / doc)
            guides.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(ROOT / "docs/LICENSE", guides / "LICENSE-MIT.txt")
            shutil.copyfile(SDK / "LICENSE", guides / "LICENSE-Relink.txt")
            sheets = release / "核对表"
            sheets.mkdir()
            for path in sorted(audit_dir.glob("*.csv")):
                shutil.copyfile(path, sheets / path.name)
            for path in sorted((ROOT / "docs").glob("*.csv")):
                require(not (sheets / path.name).exists(), f"Duplicate release table {path.name}")
                shutil.copyfile(path, sheets / path.name)
            fixed_zip(release / (SOURCE + ".zip"), source_files())
            hashes = "".join(
                inputs.digest(p) + "  " + name + "\n" for name, p in sorted(files(release).items())
            )
            (release / "SHA256SUMS.txt").write_bytes(hashes.encode())
        result.rename(out)
    print("已验证", out, flush=True)
    return out


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--packs", type=Path, help="含指定 Newtype 原包的目录")
    source.add_argument("--from-release", type=Path, help="指定的 2.0.0 单 WASM 玩家 ZIP")
    parser.add_argument(
        "--out", type=Path, default=ROOT / "output" / datetime.now().strftime("%Y%m%d-%H%M%S-%f")
    )
    parser.add_argument("--llvm-bin", type=Path)
    parser.add_argument("--check-only", action="store_true", help="编译并校验展开目录，跳过打包")
    args = parser.parse_args()
    build(args.packs, args.out, args.llvm_bin, not args.check_only, from_release=args.from_release)

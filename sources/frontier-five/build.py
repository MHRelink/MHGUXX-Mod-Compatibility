"""Compile the linked weapon, style and ZX code into one WASM image."""
import json, os, shutil, subprocess, sys
from pathlib import Path

if not __debug__:
    sys.exit("请关闭 Python 优化模式。")
sys.dont_write_bytecode = True
from tools import audit, controllers, inputs, linked, retained, source_check
from tools.controllers import ROOT, require, tool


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


def compile_mod(work, mod, sdk, segments=None, assets=ROOT / "assets"):
    bridge = controllers.build(work / "plugins", work, segments=segments)
    retained.emit(work, mod, assets)
    shutil.copyfile(ROOT / "mod.ini", mod / "mod.ini")
    objects = []

    def clang(name, *flags):
        obj = Path(name).stem + "-" + Path(name).parent.name + ".o"
        subprocess.run(
            [tool("clang"), "--target=wasm32", *flags, "-c", ROOT / name, "-o", obj], cwd=work, check=True
        )
        objects.append(obj)

    for name in ["main.c", "trio/main.c", "trio/fx.c", "辿异司银龙防具/runtime/zx.c"]:
        clang(
            name,
            "-Os",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-nostdlib",
            "-ffreestanding",
            "-I" + str(sdk / "wasm"),
            "-I" + str(sdk.parents[1] / "runtime"),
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
    return audit.inventory(mod, assets), comparison



def compile_package(args, work, result, mod):
    toolchain(args.llvm_bin)
    audit_dir = result / "audit"
    audit_dir.mkdir(parents=True,exist_ok=True)
    if args.packs:
        inputs.stage(args.packs, work, mod, audit_dir / "原包说明")
        segments = None
    else:
        segments = linked.stage(args.player, mod)
    report, comparison = compile_mod(work, mod, args.api/"sdk/runtime-mod", segments, args.assets)
    if segments is None:
        source_check.write_reports(work / "plugins", comparison, audit_dir)
    else:
        linked.write_reports(segments, comparison, audit_dir)
    (audit_dir/"inventory.json").write_text(json.dumps(report,ensure_ascii=False,indent=2)+"\n",encoding="utf8")
    for name in ("controllers.json","content.json","armor.json","armor-owned.json"):
        shutil.copyfile(work/name, audit_dir/name)
    print("WASM SHA256",report["files"]["mod.wasm"],flush=True)
    return report


if __name__ == "__main__":
    from 整合发布 import main
    main()

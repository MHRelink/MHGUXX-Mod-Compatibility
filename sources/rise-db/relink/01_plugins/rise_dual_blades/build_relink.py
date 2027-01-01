"""Build a Linux-hosted Relink Dual Blades stage from a matching private asset set.

Run in the full workspace or in sources/rise-db/relink. Supply a fresh output
directory, Relink SDK 17 or 18, arm-none-eabi-gcc, MHGU_WINDOWS_CC, MHGU_ANDROID_CLANG,
pyelftools and pefile. This entry point rebuilds gameplay only. Use port.py
to regenerate the private inputs when motion, audio, HUD or FX content changes.
"""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
TEAM = ROOT / "06_tools/MHGUXX-Mod-Compatibility/sources/rise-db/relink"
TABLES = (
    "motion.h", "moves.h", "grips.h", "reaction.h", "db_pivots.h", "hm_ray.inc",
    "db_anchor.h", "db_aim.h", "db_fx_keys.h", "db_effects.h", "db_aiki.h",
    "db_silk.h", "db_lens.h", "db_waves.h", "db_sound.h", "hm_scroll_tiles.h",
)


def compile_native(run, opts, android):
    """Both native targets embed the exact same Relink guest image."""
    if not android:
        raise ValueError("Linux builds require --android for a universal stage")
    out = run / "Windows/runtime_mods/rise-db"
    out.mkdir(parents=True, exist_ok=True)
    # MinGW's thread-local hook chain needs winpthreads. Keep it in the DLL.
    subprocess.run([os.environ["MHGU_WINDOWS_CC"], *opts, "-static", "-static-libgcc",
                    "-o", out / "dual.dll"], check=True)
    subprocess.run([os.environ["MHGU_ANDROID_CLANG"], *opts,
                    "--target=aarch64-linux-android29", "-fPIC", "-fvisibility=hidden",
                    "-Wl,-z,defs,-z,relro,-z,now,-z,max-page-size=16384,-soname,librise_db.so",
                    "-ldl", "-lm", "-o", out / "librise_db.so"], check=True)
    shutil.copyfile(HERE / "mod.ini", out / "mod.ini")
    shutil.copyfile(run / "db_effects.rgba", out / "effects.rgba")


def stage(output, inputs, resources, templates, sdk, trace):
    if output.exists() or output.is_symlink():
        raise FileExistsError(output)
    if not re.search(r"(?m)^#define RM_NATIVE_API_VERSION\s+1[78]\s*$",
                     (sdk / "runtime/mod_native.h").read_text("utf-8-sig")):
        raise ValueError("Relink SDK v17 or v18 required")
    # Pin the dependency sources to Dual Blades' own release snapshot.
    # Never overlay unrelated development versions of the Hammer runtime.
    work = Path(tempfile.mkdtemp(prefix="db-build-", dir=output.parent))
    tree = work / "src"
    project = tree / "01_plugins/rise_dual_blades"
    for name in ("base_movement", "rise_charge_blade", "rise_common", "rise_hammer",
                 "rise_shared_wire", "rise_switch_axe"):
        src = templates / "01_plugins" / name
        shutil.copytree(src, tree / "01_plugins" / name,
                        ignore=shutil.ignore_patterns("__pycache__", "验证", ".git", "forge.h", "names.h"))
    tools = tree / "06_tools"
    shutil.copytree(templates / "06_tools/re_efx", tools / "re_efx")
    shutil.copyfile(templates / "06_tools/modpack.py", tools / "modpack.py")
    project.mkdir()
    for path in HERE.iterdir():
        if path.is_file() and path.suffix in (".py", ".inc", ".c", ".h", ".ini", ".txt"):
            shutil.copyfile(path, project / path.name)
    sys.path.insert(0, str(project))
    import port
    import release
    for name in TABLES:
        shutil.copyfile(inputs / name, work / name)
    atlas = resources / release.BASE / "effects.rgba"
    if (inputs / "db_effects.rgba").read_bytes() != atlas.read_bytes():
        raise ValueError("Private effect tables and staged atlas have different sources")
    shutil.copyfile(atlas, work / "db_effects.rgba")
    port.build(work, sdk, android=True, trace=trace, prepared=True)
    candidate = work / "stage"
    for rel in release.FILES:
        dest = candidate / rel
        dest.parent.mkdir(exist_ok=True, parents=True)
        if rel == release.GUIDE:
            dest.write_text((project / rel).read_text("utf-8-sig"), encoding="utf-8-sig")
        else:
            src = resources if release.DATA in rel.parents else work / "Windows"
            shutil.copyfile(src / rel, dest)
    release.validate(candidate)
    candidate.rename(output)
    print("Trace stage" if trace else "Universal stage", output)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("output", type=Path, help="New directory inside an isolated build run")
    p.add_argument("--inputs", required=True, type=Path, help="Private generated tables from port.py")
    p.add_argument("--resources", type=Path, default=ROOT / "Windows-MHGUXX-Relink",
                   help="Matching read-only resource root with mods/ and runtime_mods/")
    p.add_argument("--templates", type=Path, default=TEAM if TEAM.is_dir() else ROOT,
                   help="Pinned rise-db/relink source bundle")
    p.add_argument("--sdk", type=Path, default=os.environ.get("MHGU_RELINK_SDK"))
    p.add_argument("--trace", action="store_true", help="Diagnostic stage only")
    args = p.parse_args()
    if not args.sdk:
        p.error("Set MHGU_RELINK_SDK or pass --sdk")
    stage(args.output.absolute(), args.inputs.resolve(), args.resources.resolve(),
          args.templates.resolve(), args.sdk.resolve(), args.trace)

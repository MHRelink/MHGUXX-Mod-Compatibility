"""Read only the 21 retained Newtype controller and asset files in the local source manifest."""

from collections import Counter
from hashlib import sha256
import json, os, shutil, subprocess, tempfile
from pathlib import Path, PurePosixPath
from zipfile import ZipFile
from .controllers import ROOT, STYLES, require

PACKS = {
    "newtype": (
        "mhgu边境-Newtype-202612300024.7z",
        "f84a694a9f430beeaa9f43d76019390f86379bfe0373a001bc3c394dfd26fdb9",
    ),
}

GUIDES = {}
PREFIX = {"newtype": "1-frontier-weapons"}
NX = Path("romfs/nativeNX")


def digest(path):
    d = sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1 << 20), b""):
            d.update(chunk)
    return d.hexdigest()


def manifest():
    config = json.loads((ROOT / "sources.json").read_bytes())
    paths = {k: {} for k in PACKS}
    counts = Counter()
    unique = set()
    for path, size, checksum in config:
        mode, top, romfs, native, group, *rest = PurePosixPath(path).parts
        require(top == PREFIX[mode] and (romfs, native) == ("romfs", "nativeNX"), path)
        require(group in ("GUI", "arc", "plugins", "table") and ".." not in rest and rest, path)
        rel = PurePosixPath(group, *rest).as_posix()
        require("\\" not in rel and ":" not in rel and rel.casefold() not in unique, path)
        require(0 < size <= 8 * 1024 * 1024, path)
        if group == "plugins":
            require(PurePosixPath(rel).suffix == ".nro" and PurePosixPath(rel).stem in STYLES, path)
        unique.add(rel.casefold())
        counts[group] += 1
        paths[mode][path.split("/", 1)[1]] = (rel, size, checksum)
    require(counts == dict(GUI=2, arc=9, plugins=8, table=2), counts)
    return paths


def extract_newtype(archive, folder, members):
    # Only called on the exact 7z release in PACKS. Never extract all of Newtype.
    if os.name == "nt":
        program = Path(os.environ["SystemRoot"]) / "System32/tar.exe"
        command = [program, "-xf", archive, "-C", folder, "--", *members]
    else:
        program = shutil.which("7zz") or shutil.which("7z")
        require(program, "Install 7-Zip (7zz or 7z) for the local Newtype pack.")
        command = [program, "x", "-y", "-spd", "-o" + str(folder), archive, *members]
    subprocess.run(command, stdout=subprocess.DEVNULL, check=True, timeout=240)
    require(
        {p.relative_to(folder).as_posix() for p in folder.rglob("*") if p.is_file()} == set(members),
        "Unexpected Newtype selection",
    )


def stage(packs, work, mod, docs):
    paths = manifest()
    for key, (name, expected) in PACKS.items():
        source = (packs / name).resolve(strict=True)
        require(digest(source) == expected, f"原包版本或内容不符 {name}")
        members = paths[key]

        def store(file, data):
            rel, size, h = members[file]
            require(len(data) == size and sha256(data).hexdigest() == h, file)
            out = (work if rel.startswith("plugins/") else mod / NX) / rel
            out.parent.mkdir(exist_ok=True, parents=True)
            with out.open("xb") as stream:
                stream.write(data)

        if key == "newtype":
            with tempfile.TemporaryDirectory(dir=work) as tmp:
                extracted = Path(tmp)
                extract_newtype(source, extracted, list(members))
                for file in members:
                    path = extracted / file
                    require(not path.is_symlink() and path.resolve().is_relative_to(extracted), file)
                    store(file, path.read_bytes())
        else:
            with ZipFile(source) as z:
                require(len(z.namelist()) == len(set(z.namelist())), name)
                for file in members:
                    store(file, z.read(file))
        print("来源校验通过", name, len(members), flush=True)
    return paths

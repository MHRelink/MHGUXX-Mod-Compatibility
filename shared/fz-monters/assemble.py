"""Assemble the FZ source tree with reviewed local inputs, without modifying either."""
from argparse import ArgumentParser
from contextlib import nullcontext
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
PROJECTS = {"hypnoc-forest": "hypnoc", "mhfz-em140": "shiginryu", "mhfz-em150": "toa"}
SOURCE_TYPES = {".py", ".c", ".h", ".rs", ".js", ".cs", ".in", ".sh", ".def", ".toml", ".ini", ".md", ".json"}


def source_name(path):
    if path.name.endswith(".html.in"):
        return path.with_suffix("")
    if path.suffix == ".js":
        return path.with_suffix(".mjs" if path.name == "wasm.js" else ".cjs")
    return path


def sources():
    """Keep the original inter-module include paths and separate each runtime's claims."""
    yield HERE / "build.py", Path("build.py")
    for sub in ("src", "tools", "tests", "docs"):
        for path in sorted((HERE / sub).rglob("*")):
            if path.is_file() and path.suffix in SOURCE_TYPES:
                yield path, source_name(path.relative_to(HERE))
    for module, name in PROJECTS.items():
        folder = REPO / "sources" / module
        for path in sorted(folder.rglob("*")):
            rel = path.relative_to(folder)
            if (not path.is_file() or path.suffix not in SOURCE_TYPES
                    or rel.name in {"source.json", "README.md"} or rel.parts[0] == "windows"):
                continue
            if rel.parts[0] == "ports":
                yield path, Path("vendor/registry") / rel
            else:
                yield path, Path("src") / name / source_name(rel)
    for path in sorted((REPO / "docs/fz-monters/registration").glob("*.patch")):
        yield path, Path("verification/registration") / path.name


def write(root, rel, raw):
    if rel.is_absolute() or ".." in rel.parts or "\\" in rel.as_posix():
        raise ValueError(f"Invalid relative input {rel}")
    target = root / rel
    target.parent.mkdir(parents=True, exist_ok=True)
    with target.open("xb") as out:
        out.write(raw)
    if target.suffix == ".sh":
        target.chmod(0o755)


def assemble(inputs, target):
    if target.is_symlink() or target.exists():
        raise FileExistsError(f"Choose a new output directory: {target}")
    if REPO in target.resolve().parents:
        raise ValueError("Keep proprietary inputs and build outputs outside the repository.")
    inputs = inputs.resolve(strict=True)
    expected = json.loads((HERE / "inputs.json").read_bytes())
    target.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix=".fz-assemble-", dir=target.parent) as tmp:
        stage = Path(tmp) / "work"
        with (nullcontext(None) if inputs.is_dir() else ZipFile(inputs)) as archive:
            for name, digest in expected.items():
                rel = Path(name)
                if rel.is_absolute() or ".." in rel.parts or "\\" in name:
                    raise ValueError(f"Invalid local input {name}")
                if archive is None:
                    path = inputs / rel
                    if not path.is_file() or path.resolve() != path:
                        raise ValueError(f"Missing or linked local input {name}")
                    raw = path.read_bytes()
                else:
                    raw = archive.read(name)
                if sha256(raw).hexdigest() != digest:
                    raise ValueError(f"Wrong revision of local input {name}")
                write(stage, rel, raw)
        for path, rel in sources():
            if path.is_symlink() or not path.resolve().is_relative_to(REPO):
                raise ValueError(f"Unexpected source link {rel}")
            write(stage, rel, path.read_bytes())
        if target.exists() or target.is_symlink():
            raise FileExistsError(target)
        stage.rename(target)
    print(f"Assembled {len(PROJECTS)} modules with {len(expected)} verified local inputs at {target}")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--inputs", type=Path, required=True,
                        help="Local FZ Monters 1.2.0 workspace or ZIP with the reviewed inputs, including assets/vfx")
    parser.add_argument("--out", type=Path, required=True, help="New directory outside the checkout")
    args = parser.parse_args()
    assemble(args.inputs, args.out)

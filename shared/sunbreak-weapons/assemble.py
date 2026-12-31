"""Assemble the three review trees and direct public build inputs in a new directory."""

import argparse
import json
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from sources import relative
from registry import public_text

IDS = ("rise-ig", "rise-hh", "rise-hammer")


def inputs():
    yield HERE / "trio_owner.h", "01_plugins/rise_common/trio_owner.h"
    for folder, names in json.loads((HERE / "inputs.json").read_text("utf8")).items():
        if not folder.startswith("sources/"):
            raise ValueError(folder)
        for name in names:
            yield ROOT / relative(folder) / relative(name), name
    for key in IDS:
        folder = ROOT / "sources" / key / "relink"
        for source in sorted((folder / "01_plugins").rglob("*")):
            if source.is_file():
                yield source, source.relative_to(folder).as_posix()


def assemble(destination):
    destination = destination.absolute()
    if destination.exists() or destination.is_symlink() or destination.resolve().is_relative_to(ROOT):
        raise ValueError("Choose a new location outside the repository")
    files = {}
    for source, name in inputs():
        if source.resolve(strict=True) != source or not (source.is_relative_to(ROOT / "sources") or source == HERE / "trio_owner.h"):
            raise ValueError(source)
        output = destination / relative(name)
        if output.suffix not in (".c", ".h", ".inc", ".py", ".ps1") and output.name != "mod.ini":
            raise ValueError(name)
        key = name.casefold()
        if key in files:
            raise ValueError(f"Duplicate input: {name}")
        data = source.read_bytes()
        public_text(data.decode("utf-8-sig"))
        files[key] = output, data
    destination.mkdir()
    for path, data in files.values():
        path.parent.mkdir(parents=True, exist_ok=True)
        with path.open("xb") as stream:
            stream.write(data)
    print(f"Prepared {len(files)} source files. Local SDK, generators and game inputs are still required.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("destination", type=Path)
    assemble(parser.parse_args().destination)

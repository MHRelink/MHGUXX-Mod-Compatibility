"""Bind conditional ownership to the exact tested three-module build."""
import hashlib
from pathlib import Path

from assemble import IDS, ROOT
from registry import load, read_manifest

# Each actor edit checks both its local actor vtable and its equipment kind.
# The row edit instead uses the live box + menu + widget and menu weapon.
ACTOR = {"+0x28015c:s0", "+0x2a5ce4:s0", "+0x2f0c9c:r1", "+0x2a2720:r1"}
MENU = "+0x6394b8:r2"


def matches(stage):
    stage = Path(stage).resolve(strict=True)
    tested = load(Path(__file__).with_name("ownership-builds.json"))
    for key in IDS:
        root = stage / "runtime_mods" / key
        ini = read_manifest(root / "mod.ini")["mod"]
        names = {"mod.ini", ini["native_windows_x86_64"], ini["native_android_aarch64"]}
        record = tested[key]
        if len(names) != 3 or names | {"hooks.csv"} != set(record):
            return False
        for name in names:
            path = root / name
            if path.resolve(strict=True) != path or hashlib.sha256(path.read_bytes()).hexdigest() != record[name]:
                return False
        hooks = ROOT / "sources" / key / "relink" / "hooks.csv"
        if hashlib.sha256(hooks.read_text("utf8").encode()).hexdigest() != record["hooks.csv"]:
            return False
    return True


def classify(findings, stage):
    if not matches(stage):
        return
    for issue in findings:
        if issue["rule"] != "write" or issue["level"] != "block":
            continue
        if len(set(issue["mods"])) != 2 or not set(issue["mods"]) <= set(IDS):
            continue
        if not all(f"|{k}@planned|" in issue["key"] for k in issue["mods"]):
            continue
        target = issue["target"]
        if target == MENU:
            scope = "selected Item Box weapon and matching live panel"
        elif target in ACTOR:
            scope = "local actor vtable and matching equipment kind"
        else:
            continue
        issue.update(level="review", reason=f"staged builds gate writes by {scope}; verify gameplay")

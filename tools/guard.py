"""PR guard. Compare registrations and accepted findings with the target branch."""

import json
import re
import subprocess
import sys

from registry import ROOT, load, registry


def changed_existing_pairs(ids, prior, current):
    """A new registration may define its boundaries, never reclassify unrelated pairs."""
    return sorted(tuple(sorted(row["versions"])) for row in current
                  if row["versions"].keys() <= ids and row not in prior)


def guard(base):
    if not re.fullmatch(r"[0-9a-f]{40}", base):
        raise ValueError("expected a GitHub base revision")

    def git(*args):
        return subprocess.check_output(["git", *args], cwd=ROOT, encoding="utf8")

    ids = set(git("ls-tree", "--name-only", base + ":mods").splitlines())
    missing = sorted(ids - registry().keys())
    prior = json.loads(git("show", base + ":conflicts/known.json"))
    new = sorted({x["key"] for x in load(ROOT / "conflicts/known.json")} - {x["key"] for x in prior})
    policy = "conflicts/exclusive.json"
    previous = (json.loads(git("show", base + ":" + policy))
                if git("ls-tree", "--name-only", base, "--", policy).strip() else [])
    changed = changed_existing_pairs(ids, previous, load(ROOT / policy))
    if missing:
        print("Removed registrations. Review ID ownership before retirement:", *missing, sep="\n")
    if new:
        print(
            "New conflict acknowledgements require maintainer review. Resolve or isolate these first:",
            *new,
            sep="\n",
        )
    if changed:
        print("Changed exclusions between existing modules require maintainer review:", *changed, sep="\n")
    return int(bool(missing or new or changed))


if __name__ == "__main__":
    sys.exit(guard(sys.argv[1]))

"""PR guard. Compare registrations and accepted findings with the target branch."""

import json
import os
from pathlib import Path
import re
import subprocess
import sys

from registry import ROOT, ensure, load, public_text, registry


def changed_existing_pairs(ids, prior, current):
    """A new registration may define its boundaries, never reclassify unrelated pairs."""
    return sorted(tuple(sorted(row["versions"])) for row in current
                  if row["versions"].keys() <= ids and row not in prior)


def check_retirement(folder, original, hooks, exclusions, known, event):
    """Only the original owner may request removal. Protected main requires separate approval."""
    request = load(folder / "retirement.json")
    ident = original["id"]
    expected = {key: original[key] for key in ("id", "version", "owner")}
    expected["pr"] = event["number"]
    reason = request.get("reason")
    ensure(isinstance(reason, str) and reason.strip(), f"{ident}: explain retirement")
    public_text(reason)
    ensure(type(request.get("pr")) is int and request == dict(expected, reason=reason),
           f"{ident}: mismatch with base registration or PR number")
    ensure(event["pull_request"]["user"]["login"].casefold() == original["owner"].casefold(),
           f"{ident}: only the registered owner may request retirement")
    ensure(not folder.is_symlink() and {p.name for p in folder.iterdir()} ==
           {"retirement.json", "mod.json", "hooks.csv", "exclusive.json", "known.json"},
           f"{ident}: expected retirement request and four historical records")
    csv = folder / "hooks.csv"
    ensure(load(folder / "mod.json") == original and not csv.is_symlink()
           and csv.read_text("utf8") == hooks, f"{ident}: preserve registration and hooks")
    ensure(load(folder / "exclusive.json") == [r for r in exclusions if ident in r["versions"]],
           f"{ident}: preserve exclusion evidence")
    ensure(load(folder / "known.json") == [r for r in known if any(
        part.startswith(ident + "@") for part in r["key"].split("|"))],
        f"{ident}: preserve acknowledged conflicts")


def review_retirements(git, base, active, missing, exclusions, known):
    archive = ROOT / "retired"
    prior = set(git("ls-tree", "-d", "--name-only", base + ":retired").splitlines()
                if git("ls-tree", "--name-only", base, "--", "retired").strip() else [])
    current = {p.name for p in archive.iterdir()} if archive.exists() else set()
    ensure(not archive.is_symlink() and current == prior | set(missing),
           "Retirement folders must match removed registrations and existing archives")
    ensure(not ({i.casefold() for i in current} & {i.casefold() for i in active}),
           "Retired ID already reserved. Review restoration separately.")
    if prior:
        paths = git("diff", "--no-renames", "--name-only", base, "--", "retired").splitlines()
        ensure(all(path.split("/")[1] in missing for path in paths), "Preserve existing archives")
    if not missing:
        return
    ensure(os.environ.get("GITHUB_EVENT_NAME") == "pull_request", "PR author evidence required")
    event = load(Path(os.environ["GITHUB_EVENT_PATH"]))
    for ident in missing:
        prefix = f"{base}:mods/{ident}/"
        check_retirement(archive / ident, json.loads(git("show", prefix + "mod.json")),
                         git("show", prefix + "hooks.csv"), exclusions, known, event)
        print(f"Owner requested retirement of {ident} in PR #{event['number']}. Maintainer approval required.")


def guard(base):
    if not re.fullmatch(r"[0-9a-f]{40}", base):
        raise ValueError("expected a GitHub base revision")

    def git(*args):
        return subprocess.check_output(["git", *args], cwd=ROOT, encoding="utf8")

    ids = set(git("ls-tree", "--name-only", base + ":mods").splitlines())
    active = set(registry())
    missing = sorted(ids - active)
    prior = json.loads(git("show", base + ":conflicts/known.json"))
    new = sorted({x["key"] for x in load(ROOT / "conflicts/known.json")} - {x["key"] for x in prior})
    policy = "conflicts/exclusive.json"
    previous = (json.loads(git("show", base + ":" + policy))
                if git("ls-tree", "--name-only", base, "--", policy).strip() else [])
    changed = changed_existing_pairs(ids, previous, load(ROOT / policy))
    review_retirements(git, base, active, missing, previous, prior)
    if missing:
        ensure(all(row in load(ROOT / policy) for row in previous
                   if not set(missing).intersection(row["versions"])),
               "Retirement cannot remove unrelated exclusions")
        ensure(all(row in load(ROOT / "conflicts/known.json") for row in prior
                   if not any(part.split("@")[0] in missing for part in row["key"].split("|"))),
               "Retirement cannot remove unrelated acknowledgements")
    if new:
        print(
            "New conflict acknowledgements require maintainer review. Resolve or isolate these first:",
            *new,
            sep="\n",
        )
    if changed:
        print("Changed exclusions between existing modules require maintainer review:", *changed, sep="\n")
    return int(bool(new or changed))


if __name__ == "__main__":
    try:
        sys.exit(guard(sys.argv[1]))
    except (ValueError, KeyError, OSError, TypeError) as error:
        sys.exit(f"Registration review failed: {error}")

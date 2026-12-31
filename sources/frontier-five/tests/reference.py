"""Stage only the pinned, user-supplied source plugins in a disposable test home.

This file is never imported by the build or by the normal WASM test. The
unmodified SDK is required for the old-client side of comparisons only.
"""

from pathlib import Path
from tempfile import TemporaryDirectory
import shutil

from tools import inputs
from tools.controllers import require

SDK = "0-mhgu-sdk/romfs/nativeNX/plugins/mhgu-sdk.nro"
SDK_HASH = "fca183948594b0ef8993387742d5d781fb3e64af1d1eaf34c040ea2e4000db29"
GROUPS = ("0-mhgu-sdk", "1-frontier-weapons")


def stage(packs, mods):
    """Return the old load list, never touching either live mod directory."""
    require(mods.is_dir() and not any(mods.iterdir()), mods)
    packs = packs.resolve(strict=True)
    with TemporaryDirectory(dir=mods.parent) as t:
        work = Path(t).resolve()
        sources = inputs.stage(packs, work, work / "assets", work / "readme")
        for manifest in sources.values():
            for name, (relative, size, sha) in manifest.items():
                parent = work if relative.startswith("plugins/") else work / "assets" / inputs.NX
                group, relative_in_group = name.split("/", 1)
                # Relink reads the legacy load list in the Windows code page.
                # Use a plain ASCII directory name and keep every asset path.
                require(group in GROUPS, group)
                dest = mods / group / relative_in_group
                dest.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(parent / relative, dest)
                require(dest.stat().st_size == size and inputs.digest(dest) == sha, name)
        own = work / "sdk"
        own.mkdir()
        inputs.extract_newtype(packs / inputs.PACKS["newtype"][0], own, [SDK])
        require(inputs.digest(own / SDK) == SDK_HASH, SDK)
        (mods / SDK).parent.mkdir(parents=True)
        shutil.copyfile(own / SDK, mods / SDK)
    require({p.name for p in mods.iterdir()} == set(GROUPS), mods)
    require(len([p for p in mods.rglob("*") if p.is_file()]) == 40, mods)
    return "\n".join(GROUPS) + "\n"

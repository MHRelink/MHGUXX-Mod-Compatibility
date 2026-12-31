"""Generate passive offline peers to exercise both orders at the eight shared entry points.

No third-party module or game code is included in the scripts. Only the local
W02 test overlay reads an archive, from the checked hammer build inputs.
"""

import argparse
from pathlib import Path
import sys
from hashlib import sha256

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tools.retained import ROOT, ARC, BANKS, archive, records
from tools.controllers import require

# Around unless marked as after. the retained registrations are compared by address and phase.
ROWS = [
    [(0x28BBC, 10), (0x28CF8, 10), (0x268818, 10), (0x308B3C, 10)],
    [(0x178B00, 10), (0x268818, 10), (0x308B3C, 10)],
    [(0x178B00, 10), (0x268818, 10), (0x2F0670, 10), (0x308B3C, 10), (0x64571C, 10, "AFTER")],
    [(0x178B00, 0), (0x2F0670, 0), (0x308B3C, 0)],
    [(0xE1FE4, 0, "AFTER"), (0xE1FE4, 2, "AFTER"), (0x178B00, 0), (0x2F0670, 0)],
    [(0x268818, -1000000), (0x308B3C, 0)],
    [(0x178B00, 0), (0x308B3C, 0)],
]
SCRIPT = """local n = 0
local function observe(offset, priority, phase)
  local count, returned = 0, 0
  assert(rm.hook(rm.game_base()+offset,phase,priority,function(c)
    count=count+1
    if phase==rm.AROUND then rm.call_next(c) end
    returned=returned+1
    if count==1 or count%1000==0 then
      rm.log('info',('peer %x %d count=%d returned=%d'):format(offset,priority,count,returned))
    end
  end))
  assert(rm.event('host.frame',7,function()
     if n%180==0 then
        rm.log('info',('peer %x %d count=%d returned=%d'):format(offset,priority,count,returned))
     end
  end))
end
assert(rm.event('host.frame',6,function() n=n+1 end))
"""
MOD = """[mod]
id = {name}
name = Isolated callback test {name}
version = 1.0.0
kind = lua
engine = lua54
api = 1
game = 1.4.0
lua = main.lua
"""


def make(folder):
    folder.mkdir(parents=True, exist_ok=False)
    names = []
    for i, hooks in enumerate(ROWS, 1):
        name = f"peer-test-{i}"
        path = folder / name
        path.mkdir()
        names.append(name)
        (path / "mod.ini").write_text(MOD.format(name=name), encoding="ascii")
        src = SCRIPT
        for off, priority, *rest in hooks:
            phase = rest[0] if rest else "AROUND"
            src += f"observe({off},{priority},rm.{phase})\n"
        (path / "main.lua").write_text(src, encoding="ascii")
    # Use a legitimate additional W02 bank as a stand-in for a second owner.
    raw = (ROOT / "assets/w02.arc").read_bytes()
    require(sha256(raw).hexdigest() == BANKS[2][1], "W02 source")
    lmt = {(n, k): b for n, k, b, _ in records(raw) if n == r"player\mot\w02\w02" and k == 0x76820D81}
    require(len(lmt) == 1, "Expected one public motion bank")
    target = folder / names[0] / ARC
    target.mkdir(parents=True)
    (target / "w02.arc").write_bytes(archive(lmt))
    return ",".join(names)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    print(make(parser.parse_args().folder))

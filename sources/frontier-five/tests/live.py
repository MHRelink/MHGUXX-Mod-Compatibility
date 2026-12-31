"""Windows, GU 1.4.0. Create a disposable offline home and use copies of test saves."""

from pathlib import Path
import argparse, json, os, re, shutil, subprocess, sys, time
from hashlib import sha256

if not __debug__:
    sys.exit("Assertions are required for offline verification")
if os.name != "nt":
    sys.exit("Run with a Windows Python and the Windows build of Relink")

STYLES = {
    10: 0,
    11: 11,
    12: 7,
    13: 8,
    14: 1,
    15: 9,
    16: 16,
    17: 17,
    18: 18,
    50033: 3,
    50034: 4,
    50035: 14,
    50036: 10,
    50037: 13,
    50038: 7,
    50039: 2,
    51002: 2,
    51003: 3,
    51212: 12,
}
EQUIPMENT = {16: (4097, 4098), 17: (4353, 4354), 18: (4609, 4610, 4611, 4865, 4866, 4867)}
HERE = Path(__file__).resolve().parent
arg = argparse.ArgumentParser(description=__doc__)
arg.add_argument("tag", help="new subdirectory under --work")
arg.add_argument("id", type=int, choices=sorted(STYLES))
arg.add_argument("--exe", required=True, type=Path, help="GU 1.4.0 Relink executable")
arg.add_argument(
    "--seed", required=True, type=Path, help="offline test.ini and save/save_0/{system,system_backup}"
)
arg.add_argument("--game", required=True, type=Path, help="read-only extracted game data")
arg.add_argument("--mod", required=True, type=Path, help="expanded frontier-five folder")
arg.add_argument("--work", required=True, type=Path, help="dedicated temporary test area")
arg.add_argument("--cache", type=Path, help="optional starting cache, copied on first run")
arg.add_argument("--catalog", action="store_true", help="read back GU equipment rows and the selected style")
arg.add_argument("--llvm-bin", type=Path)
arg.add_argument("--peers", type=Path, help="optional offline peers.py output directory")
arg.add_argument("--first", action="store_true", help="enable peers before frontier-five")
arg.add_argument("--stock", action="store_true", help="long hammer/lance input and particle check")
arg.add_argument("--horn", choices=["turns", "recital"])
arg.add_argument("--repeat-marks", action="store_true", help="run a two-minute W16 marking test in 11914002")
arg.add_argument("--keep-distance", action="store_true", help="hold test hunter at --distance while marking")
arg.add_argument("--step-back", action="store_true", help="move the isolated W16 hunter clear between shots")
arg.add_argument("--aim", action="store_true", help="magnet spike aim fixture")
arg.add_argument("--no-jit", action="store_true")
arg.add_argument("--hit", action="store_true", help="position test hunter close to target")
arg.add_argument(
    "--flank", action="store_true", help="approach from the rear quarter in the Hagyoku combat fixture"
)
arg.add_argument("--require-hit", action="store_true", help="fail without a matched positive hunter hit")
arg.add_argument("--scene", type=Path, help="pre-checked offline 11914002 runtime fixture")
arg.add_argument("--wait-arena", type=float, default=6.7)
arg.add_argument("--distance", type=int, default=610)
arg.add_argument("--full", action="store_true")
arg.add_argument("--area", type=int)
arg.add_argument("--duration", type=float, default=10)
arg.add_argument(
    "--reference-packs",
    type=Path,
    help="compare the original local plugins in a separate offline home, requires --record-media",
)
arg.add_argument(
    "--record-media",
    action="store_true",
    help="record source PEL selectors, models and hunter sound requests",
)
arg.add_argument("--probe", action="store_true", help="collect observations without positioning")
arg.add_argument("--plan", help="comma-separated Relink test controller commands")
arg.add_argument("--stop-town", action="store_true")
arg.add_argument("--equip", type=int)
arg.add_argument(
    "--upgrade", type=int, default=0, help="equipped instance upgrade index, zero-based, requires --catalog"
)
a = arg.parse_args()
if a.reference_packs and (not a.record_media or a.id >= 51000 or a.peers or a.scene or a.stop_town):
    arg.error("--reference-packs only supports --record-media with one of the 16 supplied styles")
if a.record_media and (a.id >= 51000 or a.stop_town):
    arg.error("--record-media needs a quest and one of the supplied styles")
if a.flank and (not a.hit or a.id not in (50033, 50035, 50036) or a.stop_town):
    arg.error("--flank is for --hit with 50033, 50035, or 50036")
if a.step_back and not a.keep_distance:
    arg.error("--step-back requires --repeat-marks and --keep-distance")
if a.keep_distance and not a.repeat_marks:
    arg.error("--keep-distance requires --repeat-marks")
if a.repeat_marks:
    if not a.scene or a.id != 16 or a.stop_town or a.plan or a.hit:
        arg.error("--repeat-marks uses --scene, W16 and a preset input plan")
    a.aim = a.full = True
    commands = ["STICK_UP 25", "X 6 10"]
    for n in range(6):
        for tick in (187, 342, 500, 675):
            at = 940 * n + tick
            commands.extend([f"ZL 76 {at}", f"A 5 {at + 33}"])
        commands.append(f"X 6 {940 * n + 815}")
    a.plan = ",".join(commands)
    a.duration = 120
w = STYLES[a.id]
if a.stock and a.id not in (51002, 51003):
    arg.error("--stock requires 51002 or 51003")
if a.horn and a.id != 51212:
    arg.error("--horn requires 51212")
if (a.aim or a.scene) and a.id != 16:
    arg.error("--aim and --scene require 16")
if (a.horn or a.stock) and (a.hit or a.require_hit or a.stop_town or a.plan):
    arg.error("incompatible pre-set and custom run")
if a.equip is not None and a.equip not in EQUIPMENT.get(w, ()):
    arg.error("wrong equipment ID")
if a.stop_town and (a.catalog or a.require_hit):
    arg.error("catalog checks and hits require a quest")
if a.upgrade and (w not in EQUIPMENT or not a.catalog):
    arg.error("--upgrade requires --catalog and a custom weapon")
item = a.equip or EQUIPMENT.get(w, (0,))[0]
if a.first and not a.peers:
    arg.error("--first requires --peers")
if not re.fullmatch("[a-zA-Z0-9_-]+", a.tag):
    arg.error("invalid test name")
a.probe = bool(a.record_media or a.catalog or a.probe or a.hit or a.aim or a.horn or a.stock or a.require_hit)
a.area = str(a.area if a.area is not None else (6 if a.hit or a.aim else 1))
root = a.work.resolve()
seed = a.seed.resolve(strict=True)
client = a.exe.resolve(strict=True)
game = a.game.resolve(strict=True)
source = a.mod.resolve(strict=True)
for location in (seed, game, source, client.parent, a.cache, a.peers, a.scene, a.reference_packs):
    if location and root.is_relative_to(location.resolve(strict=True)):
        arg.error("keep --work outside every input directory")
assert (game / "romfs/nativeNX").is_dir() and client.is_file()
sys.path.insert(0, str(HERE.parent))
from tools.audit import inventory

report = inventory(source)
print("comparison target" if a.reference_packs else "mod.wasm", report["files"]["mod.wasm"], flush=True)
print("client", sha256(client.read_bytes()).hexdigest(), flush=True)
root.mkdir(parents=True, exist_ok=True)
d = root / a.tag
d.mkdir()
save = d / "save/save_0"
save.mkdir(parents=True)
for f in ("system", "system_backup"):
    shutil.copyfile(seed / "save/save_0" / f, save / f)
mods = d / "mods"
mods.mkdir()
runtime = d / "runtime_mods"
runtime.mkdir()
order = "\n"
if a.reference_packs:
    from reference import stage

    order = stage(a.reference_packs, mods)
    enabled = []
else:
    shutil.copytree(source, runtime / "frontier-five")
    enabled = ["frontier-five"]
em140_hashes = {
    "rise-mobile-medicine": "ca30e1af44e50cd3a5719b4eef8ef14c81695794efb34c4ca82a28224693190f",
    "gu-levels": "604f7abef75c0d3d18033a6e194495b5d67b758514917cf4c22f43a560d6796f",
    "hypnoc-forest": "4b21f2da0db3acf640050be1b5d195f34665c4be29755e78438a7eb8e5d7adc4",
    "mhfz-em140": "3a22dd700b680a01a28bf71c73112e9a9341c8002249f9b5dc384315b5839141",
}


def em140_fixture(home, runtime, enabled):
    from hashlib import sha256

    for name, digest in em140_hashes.items():
        src = home / name
        dst = runtime / name
        assert src.resolve(strict=True).is_relative_to(home.resolve())
        shutil.copytree(src, dst, symlinks=True)
        d = sha256()
        for f in sorted(dst.rglob("*"), key=lambda f: f.relative_to(dst).as_posix()):
            assert not f.is_symlink() and f.resolve(strict=True).is_relative_to(dst.resolve())
            if f.is_file():
                d.update(f.relative_to(dst).as_posix().encode() + b"\0" + sha256(f.read_bytes()).digest())
        assert d.hexdigest() == digest, name
    assert enabled == ["frontier-five"]
    enabled[:] = ["rise-mobile-medicine", "gu-levels", "frontier-five", "hypnoc-forest", "mhfz-em140"]


def verify_particles(txt, weapon, stock):
    checks = re.findall(r"particle check (.+)", txt)
    assert checks, "no particle callbacks"
    counts = {k: int(v) for k, v in re.findall(r"(\w+)=(\d+)", checks[-1])}
    print("particle check", counts, flush=True)
    assert not counts["bad"] and "particle mismatch" not in txt
    assert all(counts[k] > 0 for k in ("birth", "advance", "draw", "fog")), counts
    if stock:
        assert counts["same"] > 0
        if weapon == 2:
            assert counts["depth"] == counts["draw"] and "volume=150 " in txt
        else:
            # The charge and thrust sequence exercises 4001:0..5 only
            # (PEL 0..43). This ARC's first wide track is PEL 54.
            assert counts["wide"] == counts["depth"] == 0


def verify_stock(txt, d, weapon):
    """Check the camp's real inputs, poses, submitted layers and retirement."""
    samples = re.findall(r"motion (80[0-9a-f]{2}) .*?/(\d+) frame ([0-9.]+)", txt)
    visits = [(int(i, 16) - 32768, int(c), round(float(f))) for i, c, f in samples]
    print("camp visits", visits, flush=True)
    ids = [n for n, _, _ in visits]
    end = [(int(i), float(f)) for i, f in re.findall(r"stock end (\d+) frame=([0-9.]+)", txt)]
    assert ids == [i for i, _ in end], end
    hammer = weapon == 2
    name = "hm" if hammer else "la"
    if hammer:
        assert ids == [
            85,
            86,
            107,
            106,
            87,
            85,
            86,
            107,
            85,
            80,
            100,
            101,
            102,
            105,
            80,
            100,
            103,
            80,
            100,
            101,
            104,
            80,
            81,
            82,
            108,
            96,
            97,
            110,
            80,
            81,
            82,
            108,
            96,
            109,
        ], ids
        slots = {
            80: 25,
            81: 25,
            82: 25,
            85: 41,
            86: 53,
            87: 50,
            96: 57,
            97: 58,
            100: 81,
            101: 81,
            102: 81,
            103: 82,
            104: 82,
            105: 82,
            106: 54,
            107: 41,
            108: 55,
            109: 59,
            110: 56,
        }
        starts = {107: 61, 87: 30, 101: 38, 102: 38}
        # Two fresh presses and holding the first one must not trigger the third.
        assert end[7][1] >= 167 and end[8][1] >= 167
        assert all(f >= ({86: 59, 106: 27, 108: 25}.get(i, 0)) for i, f in end)
        assert all(f >= 60 for i, f in end if i in (101, 102))
        shots = "turn2 turn3 rise slam land"
        models = {38, 290, 66, 84, 59, 433, 340}
    else:
        assert ids == [
            140,
            144,
            146,
            150,
            140,
            165,
            140,
            166,
            140,
            167,
            159,
            140,
            167,
            157,
            140,
            167,
            158,
            140,
            167,
            160,
            140,
            152,
            156,
            157,
        ], ids
        slots = {
            140: 46,
            144: 47,
            146: 46,
            150: 47,
            165: 29,
            166: 30,
            167: 64,
            152: 63,
            156: 64,
            157: 65,
            158: 73,
            159: 88,
            160: 89,
        }
        starts = {144: 10, 146: 10, 150: 10, 167: 14}
        for i, sign in ((165, 1), (166, -1)):
            (value,) = re.findall(rf"stock step {i} X=(-?[.0-9]+)", txt)
            assert sign * float(value) > 150, (i, value)
        # Three early releases were pressed between acceptance and launch.
        assert all(abs(end[i][1] - 46) <= 1 for i in (12, 15, 22)), end
        assert end[9][1] >= 102 and end[18][1] >= 76
        shots = "charge full thrust single step strong"
        models = {175, 177, 178, 179, 282}
    for i, c, f in visits:
        assert c == slots[i] and abs(f - starts.get(i, 0)) <= 1, (i, c, f)
    assert all((d / "shots" / f"{n}.png").stat().st_size for n in shots.split())
    drawn = {int(i) for i in re.findall(r"stock draw " + name + r"\\m(\d+)\b", txt)}
    assert models <= drawn, drawn
    events = re.findall(r"stock fx (\w+) move=(\d+) frame=([0-9.]+) key=(\d+)", txt)
    # Compare the whole ordered stream, accounting for how far a turn
    # actually played before the input selected a finisher.
    want = []
    for i, f in end:

        def emit(at, first, n):
            if f + 0.001 >= at:
                want.extend((name, i, at, k) for k in range(first, first + n))

        if i in (100, 101, 102):
            emit(56, 6, 4)
            if i == 100:
                continue
            emit(60, 6, 4)
            if i == 101:
                emit(60, 60, 14)
            else:
                emit(60, 37, 13)
                emit(60, 55, 5)
            emit(66, 6, 4)
            emit(72, 6, 4)
            if i == 102:
                emit(72, 55, 5)
        elif i in (103, 104, 105):
            if i == 105:
                emit(16, 0, 6)
                emit(20, 6, 4)
                emit(26, 0, 6)
                emit(34, 0, 6)
                emit(78, 27, 10)
                emit(82, 27, 10)
            emit(84, 10, 9)
        elif i in (156, 167):
            base = starts.get(i, 0)
            emit(base, 9, 10)
            for at in range(6, 60, 8):
                emit(base + at, 0, 6)
            emit(base + 60, 25, 10)
            for at in range(62, 104, 8):
                emit(base + at, 19, 6)
        elif 157 <= i <= 160:
            advance = i in (158, 160)
            if advance:
                for at in (6, 14, 22):
                    emit(at, 19 if i == 160 else 0, 6)
            emit(26 if advance else 14, *((35, 9) if i >= 159 else (6, 3)))
    assert len(want) == len(events), (len(want), len(events), end)
    for (a, b, t, k), (tag, num, frame, key) in zip(want, events):
        assert (tag, int(num), int(key)) == (a, b, k) and -0.001 <= float(frame) - t < 1.05, (
            b,
            t,
            k,
            num,
            frame,
            key,
        )
    clears = re.findall(r"stock clear sent=(\d+) freed=(\d+) peak=(\d+)", txt)
    sent, freed, peak = map(int, clears[-1])
    assert sent == freed == len(events) and 0 < peak < sent, (sent, freed, peak)
    assert not any(
        x in txt for x in ("FATAL", "out of command memory", "wasm trap", "hook error", "host.frame error")
    )
    print("camp particles", sent, "freed", freed, "peak", peak, "distinct meshes", len(drawn), flush=True)


if a.scene:
    em140_fixture(Path(a.scene), runtime, enabled)
if a.peers:
    names = ["peer-test-" + str(n) for n in range(1, 8)]
    for name in names:
        shutil.copytree(a.peers / name, runtime / name)
    enabled = names + enabled if a.first else enabled + names
if a.probe:
    p = runtime / "fixture"
    p.mkdir()
    enabled.append(p.name)
    (p / "mod.ini").write_text(
        "[mod]\nid = fixture\nname = Offline fixture\nversion = 1.0.0\nkind = lua\nengine = lua54\napi = 1\ngame = 1.4.0\nlua = main.lua\n"
    )
    probe = (HERE / "probe.lua").read_bytes()
    if a.record_media:
        probe += b"\n" + (HERE / "sourcefx.lua").read_bytes()
    if a.hit or a.aim:
        probe = (
            f"local flank={str(a.flank).lower()}\nlocal step_back={str(a.step_back).lower()}\nlocal keep_distance={str(a.keep_distance).lower()}\nlocal ranged={str(a.id in (50034, 50036)).lower()}\nlocal aim_distance={a.distance}\nlocal use_aim={str(a.aim).lower()}\nlocal scene={str(bool(a.scene)).lower()}\n".encode()
            + probe
            + b"\n"
            + (HERE / "hit.lua").read_bytes()
        )
    if a.stock and a.id in (51002, 51003):
        probe += b"\n" + (HERE / "stock.lua").read_bytes() + b"\n" + (HERE / "particle.lua").read_bytes()
    if a.id == 51212:
        probe = b"local recital_test=true\n" + probe + b"\n" + (HERE / "horn.lua").read_bytes()
    if a.catalog:
        import catalog

        probe += catalog.fixture(source, w, a.id, a.llvm_bin, item, a.upgrade)
    (p / "main.lua").write_bytes(probe)
(mods / "load_order.txt").write_bytes(order.encode("ascii"))
(runtime / "enabled.txt").write_text("\n".join(enabled) + "\n", encoding="ascii")
data = {"weapon_styles": {str(w): {"selected": a.id}}}
if w in EQUIPMENT:
    data = {
        "equipment_box": {
            "next_id": 2,
            "instances": {"1": {"equipment": item, "upgrade": a.upgrade}},
            "equipped": 1,
        }
    }
sidecar = "mhgu-sdk-0.json" if a.reference_packs else "relink-content-0.json"
(save / sidecar).write_text(json.dumps({"version": 2, "slot": 0, "data": data}), encoding="utf8")
ini = (seed / "test.ini").read_text(encoding="utf-8-sig")
for k, v in [
    ("SaveLocation", save.parent.as_posix()),
    ("Volume", "0"),
    ("Server", "Off"),
    ("Backups", "Off"),
    ("RichPresence", "Off"),
]:
    ini, n = re.subn(rf"(?m)^{k} = .*$", lambda m: f"{k} = {v}", ini)
    assert n == 1
if a.full:
    for k, v in [("Resolution", "3168x1440"), ("FXAA", "Off")]:
        ini, n = re.subn(rf"(?m)^{k} = .*$", lambda m: f"{k} = {v}", ini)
        assert n == 1
(d / "test.ini").write_text(ini, encoding="utf8")
ctl = d / "test.ctl"
log = d / "test.log"
ctl.touch()
env = {k: v for k, v in os.environ.items() if not k.startswith("MHGU_")}
env.update(
    MHGU_HOME=str(d),
    MHGU_GAME_DIR=game.as_posix(),
    MHGU_CONFIG=(d / "test.ini").as_posix(),
    MHGU_MODS_DIR=mods.as_posix(),
    MHGU_RUNTIME_MODS_DIR=runtime.as_posix(),
    MHGU_SAVE_DIR=save.parent.as_posix(),
    MHGU_CONTROL=str(ctl),
    MHGU_HIDDEN="1",
    SDL_AUDIO_DRIVER="dummy",
    MHGU_QUICKHUNT="town",
    MHGU_LOG_MOVES="1",
    MHGU_START_AREA=a.area,
    SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT="0xffff/0xffff",
    TMP=str(d),
    TEMP=str(d),
    MHGU_FORGE_LOG="debug",
)
if not a.reference_packs:
    env["MHGU_DISABLE_FORGE"] = "1"
if a.no_jit:
    env["MHGU_JIT"] = "0"
direct = (a.hit or a.aim) and w >= 16 and not a.scene
if direct:
    env["MHGU_QUICKHUNT"] = "1009"
if a.scene:
    env.update(
        MHGU_QUICKHUNT="11914002",
        MHGU_START_AREA="0",
        MHGU_QUICKHUNT_TOWN="7",
        MHGU_QUICKHUNT_MONSTER_MOD="mhfz-em140",
    )


def wait(text, seconds=85):
    end = time.monotonic() + seconds
    while time.monotonic() < end:
        content = log.read_text("utf8", errors="replace")
        if text in content:
            return content
        if p.poll() is not None:
            raise RuntimeError(f"exit {p.returncode}: {content[-370:]}")
        time.sleep(0.2)
    raise TimeoutError(text)


def send(*commands):
    with ctl.open("ab") as f:
        f.write(("\n".join(commands) + "\n").encode("ascii"))


def pause(t):
    try:
        r = p.wait(timeout=t)
    except subprocess.TimeoutExpired:
        return
    raise RuntimeError(f"early exit {r}")


def play():
    recital = bool(a.horn)
    turns = a.horn == "turns"
    if recital:
        assert a.id == 51212 and a.probe and not a.hit
    global p
    with log.open("wb") as out:
        p = subprocess.Popen(
            [str(client)],
            cwd=d,
            env=env,
            stdout=out,
            stderr=subprocess.STDOUT,
            creationflags=subprocess.CREATE_NO_WINDOW,
        )
        print(a.tag, a.id, "pid", p.pid, flush=True)
        try:
            if a.scene:
                txt = wait("[discord] town 6", 125)
                send("X 6 240", "RIGHT 6 305", "A 6 333", "DOWN 6 387", "DOWN 6 415", "A 6 447")
                wait("ordered quest 11914002, departing", 60)
            elif direct:
                txt = wait("[quickhunt] departing:", 125)
            else:
                txt = wait("[quickhunt] in town", 125)
            assert save.as_posix().lower() in txt.replace("\\", "/").lower()
            print(a.tag, "in town", flush=True)
            if not a.stop_town:
                if not a.scene and not direct:
                    pause(2.0)
                if w < 16:
                    send("weapon %d 1" % w)
                    wait(": type %d id 1 (was type|lvl" % w, 7)
                    pause(0.75)
                if not a.scene and not direct:
                    send("depart 1009")
                wait("[quickhunt] departing:", 70)
                pause(7.0)
                send("shot start")
                if a.scene:
                    if a.aim:
                        send("X 6 10", "ZL 76 187", "A 5 220", "Y 6 460")
                        pause(10.5)
                        send("shot camp")
                    send("STICK_UP 280 4", "R 280 8")
                    wait("em140: active", 32)
                    pause(a.wait_arena)
                    send("shot entry")
                plan = ["STICK_UP 22", "X 6 8", "X 5 203", "X 5 270", "A 6 392", "R 6 507"]
                if a.plan:
                    plan = a.plan.split(",")
                if a.stock and w in (2, 3):
                    if w == 2:
                        plan = [
                            "X 5 10",
                            "X 5 205",
                            "X 5 242",
                            "X 5 304",  # buffered three
                            "X 5 540",
                            "X 5 595",  # two
                            "X 90 840",  # held
                            "R 42 1060",
                            "ZR 5 1080",
                            "X 5 1238",  # all rotations
                            "R 42 1450",
                            "ZR 5 1470",
                            "X 5 1538",  # one turn
                            "R 42 1750",
                            "ZR 5 1770",
                            "A 5 1881",  # two turns
                            "R 198 2110",
                            "A 5 2300",
                            "X 5 2361",  # 1414, both flurries
                            "R 198 2590",
                            "A 5 2780",
                        ]  # first flurry only
                    else:
                        plan = [
                            "X 5 10",
                            "X 5 205",
                            "A 5 254",
                            "X 5 295",
                            "A 5 336",
                            "X 5 510",
                            "STICK_LEFT 15 553",
                            "B 5 556",
                            "X 5 696",
                            "STICK_RIGHT 15 737",
                            "B 5 740",
                            "X 5 900",
                            "R 5 944",  # full in place
                            "X 5 1210",
                            "R 5 1254",
                            "X 5 1276",  # early in place
                            "X 5 1460",
                            "R 5 1504",
                            "A 5 1526",  # early advancing
                            "X 5 1730",
                            "R 5 1774",
                            "A 5 1859",  # full advancing
                            "X 5 2030",
                            "ZR 5 2074",
                            "A 5 2197",
                            "X 4 2219",
                        ]  # full advancing
                    send(*plan)
                    snaps = (
                        [
                            (101, 60, "turn2"),
                            (102, 37, "turn3"),
                            (105, 0, "rise"),
                            (105, 27, "slam"),
                            (105, 10, "land"),
                        ]
                        if w == 2
                        else [
                            (167, 9, "charge"),
                            (167, 25, "full"),
                            (159, 35, "thrust"),
                            (157, 6, "single"),
                            (158, 6, "step"),
                            (160, 35, "strong"),
                        ]
                    )
                    end = time.monotonic() + (53 if w == 2 else 42)
                    while time.monotonic() < end:
                        if not snaps:
                            time.sleep(max(0.01, end - time.monotonic()))
                            break
                        text = log.read_text("utf8", errors="replace")
                        for arrow in snaps[:]:
                            move, k, label = arrow
                            if re.search(rf"stock fx \w+ move={move} frame=\S+ key={k}\b", text):
                                send("shot " + label)
                                snaps.remove(arrow)
                        time.sleep(0.015)
                    send("shot end")
                elif turns:
                    # Relative right + A. Each reverse turn rotates the hunter.
                    send(
                        "STICK_UP 25",
                        "X 6 10",
                        "X 5 205",
                        "R 6 274",
                        "STICK_RIGHT 10 320",
                        "A 4 323",
                        "STICK_DOWN 10 493",
                        "A 4 496",
                        "X 5 665",
                        "STICK_LEFT 10 878",
                        "A 4 881",
                        "ZR 5 1052",
                    )
                    # Test all 12 cells, including the normal A routes, and all
                    # three encores. Drive only stock inputs, never force a clip.
                    tail = [
                        (217, "A"),
                        (210, ""),
                        (214, "XA"),
                        (212, ""),
                        (216, "X"),
                        (228, ""),
                        (229, ""),
                        (215, "X"),
                        (222, ""),
                        (223, ""),
                        (215, "ZR"),
                        (218, "A"),
                        (220, ""),
                        (221, ""),
                        (214, "X"),
                        (211, ""),
                        (215, "XA"),
                        (224, ""),
                        (225, ""),
                        (216, "XA"),
                        (230, ""),
                        (231, ""),
                        (216, "ZR"),
                        (219, "A"),
                        (226, ""),
                        (227, ""),
                        (214, ""),
                    ]
                    ptr = 0
                    for step, keys in tail:
                        end = time.monotonic() + (25 if step == 217 else 6)
                        token = f"motion {step + 32768:x} "
                        while time.monotonic() < end:
                            line = log.read_text("utf8", errors="replace")
                            pos = line.find(token, ptr)
                            if pos != -1:
                                ptr = pos + len(token)
                                break
                            time.sleep(0.025)
                        else:
                            raise TimeoutError(token)
                        if keys:
                            when = 122 if step >= 217 else 42
                            send(
                                *(key + " 5 " + str(when) for key in (["X", "A"] if keys == "XA" else [keys]))
                            )
                    time.sleep(0.45)
                    send("shot end")
                elif recital:
                    send("STICK_UP 25", "X 6 10", "X 5 205", "R 6 274")

                    def sample(key, label):
                        deadline = time.monotonic() + 8
                        token = "horn native key=" + str(key) + " result="
                        while time.monotonic() < deadline:
                            if token in log.read_text("utf8", errors="replace"):
                                break
                            time.sleep(0.008)
                        else:
                            raise TimeoutError(token)
                        send("shot " + label + "_start")
                        time.sleep(0.125)
                        send("shot " + label + "_mid")
                        time.sleep(0.15)
                        send("shot " + label + "_late")
                        time.sleep(0.21)
                        send("shot " + label + "_tail")

                    sample(172, "red")
                    send("ZR 6 3")
                    sample(188, "failure")
                    time.sleep(2.1)
                    send("X 5 2", "R 5 70", "ZR 40 75")
                    sample(184, "pink")
                    time.sleep(1.2)
                    send("shot end")
                else:
                    send(*plan)
                    t0 = time.monotonic()
                    for t, key in [
                        (0.78, "draw"),
                        (3.99, "first"),
                        (5.1, "second"),
                        (7.12, "third"),
                        (9.21, "fourth"),
                    ]:
                        if t > a.duration:
                            break
                        pause(max(t - (time.monotonic() - t0), 0.001))
                        send("shot " + key)
                    pause(max(0.4, a.duration - (time.monotonic() - t0)))
                    send("shot end")
                wait("saved shots/end.png", 7)
            send("sdlquit")
            assert p.wait(timeout=35) == 0
        finally:
            if p.poll() is None:
                send("sdlquit")
                try:
                    p.wait(timeout=15)
                except subprocess.TimeoutExpired:
                    p.terminate()
                    p.wait(timeout=12)
    txt = log.read_text("utf8", errors="replace")
    for line in txt.splitlines():
        if any(
            s in line
            for s in [
                "registration failed",
                "[exit]",
                "FATAL",
                "[ERROR]",
                "registered STYLE",
                "could not register",
                "rejected",
                "error in",
                "settled:",
                "0 failed",
                "[gu] SDK",
                "registered (rc=",
                "hook error",
                "frame error",
            ]
        ):
            print(line[:280])
    assert "[exit] code 0 (closed normally)" in txt
    assert not any(
        e in txt for e in ("FATAL", "out of command memory", "wasm trap", "hook error", "host.frame error")
    )
    if a.stock and w in (2, 3):
        verify_stock(txt, d, w)
        verify_particles(txt, w, True)
    if a.reference_packs:
        from tools.controllers import STYLES as ORIGINAL

        plugins = re.findall(r"loaded ([\w-]+)\.nro at ", txt)
        assert len(plugins) == 17 and set(plugins) == {"mhgu-sdk", *ORIGINAL}
        assert "source controllers bound" not in txt and "[rm:frontier-five]" not in txt
    else:
        assert "16 source controllers bound, 71 requests at 53 sites" in txt
        assert "frontier-five stopped" not in txt and not re.search(r"loaded .*?\.nro at ", txt)
        assert "MHGU_DISABLE_FORGE=1" in txt
        assert "register_content frontier-five: registered (rc=0)" in txt
    assert re.search(r"Runtime Mods: %d loaded, 0 failed" % len(enabled), txt)
    assert not any(
        e in txt for e in ("error: [string", "frame error", "registration failed", "could not register")
    )
    if a.catalog:
        assert (
            f"catalog result=0000002a style={a.id} levels=42 equipment={item} upgrade={a.upgrade}" in txt
        ), "Check GU catalog result in test.log"
    if a.record_media:
        from check_media import read

        samples = read(log)
        print("media records", len(samples.events), "submitted meshes", len(samples.meshes))
    if a.repeat_marks:
        from check_marks import check

        shots, marks, *_ = check(txt, require_arena=True)
        assert shots > 4 and marks >= 2, "Check the shot and mark counts in the log"
    if a.require_hit:
        hits = re.findall(
            r"(?:settled: move=\w+ local=true|projectile: move=\w+) hp=([1-9]\d*) status=matched\b", txt
        )
        assert hits, "No positive damage attributed to the test hunter"
        print("matched hunter hits", len(hits), "hp", sum(map(int, hits)), flush=True)
    if recital:
        for clip in (75, 76, 77) if turns else (77,):
            assert f"horn encore clip={clip} active" in txt, clip
        if turns:
            visits = [
                (int(i, 16) - 32768, int(c), round(float(f)))
                for i, c, f in re.findall(r"motion (80[0-9a-f]{2}) .*?/(\d+) frame ([0-9.]+)", txt)
            ]
            print("w08 full table", visits, flush=True)
            for mid, slot, start in [
                (211, 43, 0),
                (210, 44, 0),
                (236, 45, 0),
                (212, 46, 0),
                (223, 43, 20),
                (221, 44, 14),
                (238, 45, 12),
                (225, 46, 28),
                (229, 43, 24),
                (227, 44, 26),
                (240, 45, 16),
                (231, 46, 24),
            ]:
                assert any(n == mid and c == slot and abs(f - start) <= 1 for n, c, f in visits), (
                    mid,
                    visits,
                )
            return
        for name in ("38", "88", "330", "331", "332"):
            assert "horn draw m" + name + " " in txt, name
        for key, n in ((172, 4), (188, 5), (184, 4)):
            for i in range(n):
                assert re.search(rf"horn native key={key + i} result=[1-9a-f]", txt)
        return


# A failed test retains its log. Only recycle a cache made by this runner.
cache = root / ".fz19-replay-cache"
lock = root / ".fz19-running"
with lock.open("x") as stream:
    stream.write(a.tag)
try:
    if cache.is_dir():
        assert not cache.is_symlink() and cache.resolve().parent == root
        cache.rename(d / "cache")
    elif a.cache:
        shutil.copytree(
            a.cache, d / "cache", ignore=shutil.ignore_patterns("arcmerge", "arctables.bin", "arccheck.bin")
        )
    try:
        play()
    finally:
        if (d / "cache").is_dir() and not cache.exists():
            (d / "cache").rename(cache)
finally:
    lock.unlink()

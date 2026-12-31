"""Weapon state sprites and switch tracks from the local Hammer quest HUD."""
from io import BytesIO
import struct

from PIL import Image

GUI = "gui/04_quest/hud/ham.gui.430033"
UV = "gui/70_uvsequence/ham.uvs.7"
TEX = "gui/80_texture/hud1_iam.tex.28"
NAMES = ("texS_Yellowicon", "texS_Yellowicon_flash", "texS_Blueicon", "texS_Blueicon_flash")


def hammer_sheet(hud, assets):
    from rise_sharpness_fx import u64, wide_string

    raw = assets[GUI]
    gui = hud.RiseGui(raw)
    children = gui.children("pnl_Ham")
    table = u64(raw, gui.panels["pnl_Ham"] + 32)
    if tuple(children) != NAMES or u64(raw, table) != len(NAMES):
        raise ValueError("Hammer state layers changed")
    uv = hud.UvsFile()
    uv.read(assets[UV], 7)
    if uv.textures[0].path.lower() + ".28" != TEX:
        raise ValueError("Unexpected weapon HUD atlas")
    atlas = hud.decode_rise_texture(assets[TEX])
    # Same private image slot as the other weapon gauges. write_tiles checks
    # the destination area before appending it to Hammer's scroll atlas.
    sheet = Image.new("RGBA", (544, 112))
    panel = gui.children("Root")["pnl_Ham"]
    x0, _ = struct.unpack_from("<ff", raw, panel["Position"])
    sx, sy = struct.unpack_from("<ff", raw, panel["Scale"])
    header = ["/* Hammer states, destination pixels at 1080p and scroll atlas UVs. */",
              f"static const float hm_icon_left = {x0:.3f}f, hm_icon_sx = {sx:.5f}f, hm_icon_sy = {sy:.5f}f;",
              "static const float hm_icons[4][6] = {"]
    for i, key in enumerate(NAMES):
        offset = u64(raw, table + 8 + 8*i)
        attrs = children[key]
        if wide_string(raw, attrs["UVSequence"]).lower() + ".7" != UV:
            raise ValueError("Unexpected Hammer UV sequence")
        # TexS stores a pair of quads at child + 96. Each is one
        # half of the icon. The blue flash is packed sideways.
        data = u64(raw, offset + 96)
        count, = struct.unpack_from("<I", raw, data)
        parts = [struct.unpack_from("<IIffff", raw, data+4+n*24) for n in range(count)]
        rot, = struct.unpack_from("<f", raw, attrs["Rotation"]+8)
        x, y = struct.unpack_from("<ff", raw, attrs["Position"])
        if count != 2 or rot not in (0, -90) or any(p[0] != 0x80000000 for p in parts):
            raise ValueError(f"Unexpected state quads {key}")
        a, b = (uv.sequences[0].patterns[p[1]] for p in parts)
        rect = lambda p: (p.left*atlas.width, p.top*atlas.height,
                          p.right*atlas.width, p.bottom*atlas.height)
        if (a.flags != 0 or b.flags != (4 if rot else 6) or rect(a) != rect(b)
                or a.texture_index or b.texture_index):
            raise ValueError(f"Unexpected symmetry {key}")
        if rot:
            if [p[2:] for p in parts] != [(0., 0., 32.25, 118.5), (-31., 0., 1.25, 118.5)]:
                raise ValueError("Unexpected blue flash offset")
            y -= 32.25
        elif [p[2:] for p in parts] != [(0., 0., 118.5, 32.25), (0., 32.25, 118.5, 64.5)]:
            raise ValueError("Unexpected hammer gauge size")
        half = atlas.crop(tuple(round(v + .0001) for v in rect(a)))
        if rot:
            half = half.transpose(Image.Transpose.ROTATE_90)
        if half.size != (79, 22):
            raise ValueError("Unexpected Hammer sprite")
        # Native UV height 21.5 texels. Sample the centre texel only once.
        u, v = 4 + 88*i, 4
        sheet.paste(half, (u, v))
        sheet.paste(half.crop((0, 0, 79, 21)).transpose(Image.Transpose.FLIP_TOP_BOTTOM), (u, v+22))
        pos = (x, y, (8+u)/560, (150+v)/384, (8+u+79)/560, (150+v+43)/384)
        header.append("    {" + ", ".join(f"{c:.9f}f" for c in pos) + "},")
    header.extend(["};", "static const unsigned char hm_icon_alpha[2][16][4] = {"])
    for target, source in (("Yellow", "Blue"), ("Blue", "Yellow")):
        switch = gui.clip("pnl_Ham", f"{source}_to_{target}", 15)
        def values(clip, frame):
            return [round(hud.sample(clip[name], "Color.a", frame, 255))
                    if hud.sample(clip[name], "Visible", frame, True) else 0 for name in NAMES]
        keys = [values(switch, frame) for frame in range(16)]
        if (keys[0] != values(gui.clip("pnl_Ham", source, 0), 0)
                or keys[15] != values(gui.clip("pnl_Ham", target, 0), 0)):
            raise ValueError("Hammer HUD state and transition disagree")
        header.append("    {")
        header.extend("        {" + ", ".join(map(str, key)) + "}," for key in keys)
        header.append("    },")
    header.append("};")
    buffer = BytesIO()
    sheet.save(buffer, format="PNG")
    buffer.seek(0)
    return buffer, "\n".join(header) + "\n"

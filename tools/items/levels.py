"""Read the 0.9.21 FRM2 item catalog supplied by the player."""
import json
import struct


def encode(rows):
    return json.dumps({"items": rows}, ensure_ascii=False, separators=(",", ":")).encode()


def read_tables(mod):
    raw = (mod/"levels.bin").read_bytes()
    if raw[:8] != struct.pack("<4sI", b"FRM2", 713) or len(raw) != 115452:
        raise ValueError("expected gu-levels 0.9.21 point edition")
    public = json.loads((mod/"gu_levels_rm.json").read_bytes())["items"]
    stored = json.loads((mod/"romfs/nativeNX/table/item/gu_levels_rm.json").read_bytes())["items"]
    existing = {row["id"] for row in stored}
    if len(stored) != 514 or len(existing) != 514 or len(public) != 684:
        raise ValueError("unexpected shared item counts")
    secret, extra = [], []
    pos = 8

    def token():
        nonlocal pos
        end = raw.index(0, pos)
        text = raw[pos:end].decode()
        pos = end+1
        return text

    for i in range(713):
        # The fixed metadata is followed by the two localized text pairs.
        row = raw[pos:pos+50]
        pos += 50
        name_s, desc_s, name_t, desc_t = token(), token(), token(), token()
        if i != 712:
            if raw[pos:pos+2] != b"\0\0":
                raise ValueError("unsupported localization")
            pos += 2
        num = struct.unpack_from("<I", row, 2)[0]
        if i < 684 and num != public[i]["item_id"]:
            raise ValueError("catalog mismatch")
        if num in existing:
            continue
        item = dict(
            id=num, name=dict(chT=name_t, chS=name_s), description=dict(chT=desc_t, chS=desc_s),
            rarity=row[7], max_carry=row[8], sort_id=struct.unpack_from("<H", row, 10)[0],
            sell_price=struct.unpack_from("<I", row, 22)[0],
            buy_price=struct.unpack_from("<I", row, 26)[0],
            icon_type=row[18], icon_color=row[19], item_type=row[6], se_type=row[20],
            category_value=row[30], category_types=list(struct.unpack_from("<8H", row, 32)),
        )
        for j, field in enumerate(("account", "supply", "eatable", "show_window", "appraise", "infinity")):
            if row[12+j]:
                item[field] = True
        (secret if i < 684 else extra).append(item)
    if pos != len(raw)-4 or [x["id"] for x in secret] != list(range(3331, 3501)) or len(extra) != 29:
        raise ValueError("incomplete or unexpected catalog")
    return stored, secret, extra
